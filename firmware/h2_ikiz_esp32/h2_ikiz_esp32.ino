/*
  H₂ dijital ikiz – ESP32 ölçüm düğümü
  ------------------------------------
  Ölçer:  INA219 yakıt hücresi (şu an 0x40, A0 lehimsiz): Vin+ yakıt hücresi +, Vin− yük +, yük − → yakıt hücresi −
          INA219 PV hattı (ileride, 0x41, A0 lehimli)     : Vin+ panel +, Vin− elektrolizör +
          Adresler aşağıdaki INA_FC_ADDR / INA_PV_ADDR ayarlarından seçilir (0 = takılı değil).
          ÖNEMLİ: yakıt hücresinin (ve ileride panelin) − ucu ESP32 GND'sine bağlı olmalı; yoksa gerilim yanlış okunur.
          2 × DS18B20 (tek 1-Wire hattı, 4,7 kΩ pull-up): yakıt hücresi ve elektrolizör sıcaklığı
  Gösterir: SSD1306 0,96" OLED (0x3C) – üst 16 piksel sarı (durum), alt kısım mavi (ölçümler)
  Sürer:  D4184 MOSFET modülüyle fan (PWM en çok %55: setin fanı 3 V, besleme 5 V)
  Gönderir: her 5 s'de bir JSON telemetri iki yere: Adafruit IO (MQTT, TLS, şifreli; bulutta saklanır) ve
          herkese açık HiveMQ (PUB_TOPIC, şifresiz, retained): ikiz sayfasını açan herkes canlı görür.
  Fan:    yalnızca yerel: sıcaklığa göre otomatik, ya da Seri Monitör'den "auto" | "on" | "off" | 0–100.
          İkiz/buluttan fan komutu ALINMAZ (kullanıcı istemedi).

  Pinler: GPIO21 SDA, GPIO22 SCL, GPIO4 DS18B20, GPIO27 MOSFET PWM. Modüller 3V3'ten, bütün GND'ler ortak.

  Gerekli kütüphaneler (Arduino IDE → Kütüphane Yöneticisi):
    Adafruit INA219, Adafruit SSD1306, Adafruit GFX Library, OneWire, DallasTemperature,
    PubSubClient (Nick O'Leary), ArduinoJson (Benoit Blanchon, sürüm 7)
  Kart: "ESP32 Dev Module" (esp32 by Espressif, 2.x veya 3.x)

  ŞİFRELER: secrets.example.h dosyasını secrets.h adıyla kopyalayıp doldurun.
  secrets.h .gitignore'dadır; GitHub'a gönderilmez. Bu dosyaya hiçbir şifre yazmayın.
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"

// ---------------- pinler ----------------
#define PIN_SDA     21
#define PIN_SCL     22
#define PIN_ONEWIRE 4
#define PIN_FAN     27

// ---------------- ayarlar (şifre değil, kodda kalabilir) ----------------
// INA219 adresleri (0 = takılı değil). Tek INA219 (A0 lehimsiz → 0x40) hangi hatta takılıysa onun adresine 0x40 yazın:
//   PV hattı (panel + → Vin+, Vin− → elektrolizör +)  → INA_PV_ADDR 0x40, INA_FC_ADDR 0x00   ← şu an (15.12.2026)
//   yakıt hücresi (YH + → Vin+, Vin− → yük +)          → INA_FC_ADDR 0x40, INA_PV_ADDR 0x00
// İkinci INA219 (A0 lehimli → 0x41) eklenince ikisi birden kullanılabilir.
#define INA_FC_ADDR 0x00
#define INA_PV_ADDR 0x40
const uint8_t  INA_SAMPLES   = 10;      // her ölçümde 10 okumanın ortalaması
const float    I_ZERO_A      = 0.001;   // 1 mA'in altı 0 sayılır (gürültü)
const uint8_t  FAN_MAX_PCT   = 55;      // 5 V × %55 ≈ 2,75 V ortalama: setin fanı en çok 3 V
const float    FAN_ON_C      = 40.0;    // otomatik mod: bu sıcaklıkta fan açılır
const float    FAN_OFF_C     = 35.0;    // ... bu sıcaklığın altına inince kapanır (histerezis)
const float    T_WARN_C      = 55.0;    // bu sıcaklığın üstü uyarı
const float    I_WARN_A      = 1.90;    // INA219 en çok 2 A ölçer; bunun üstü uyarı
const uint32_t SENSOR_MS     = 1000;    // ölçüm aralığı
const uint32_t PUBLISH_MS    = 5000;    // yayın aralığı (Adafruit IO ücretsiz: dakikada en çok 30 mesaj)
// Herkese açık MQTT sunucusu: ölçümler buraya da gönderilir; ikiz sayfayı açan herkes şifresiz görür (22.12.2026).
// Şifre gerekmez, bu yüzden kodda durabilir. Konu adındaki rastgele kısım başkalarının konusuyla karışmasın diyedir;
// ikizdeki LIVE_PUB.topic ile AYNI olmalı. Sunucu herkese açıktır: konu adını bilen herkes okuyabilir ve yazabilir.
#define PUB_HOST  "broker.hivemq.com"
#define PUB_PORT  1883
#define PUB_TOPIC "h2-dijital-ikiz/070f8aa6/olcum"
const uint8_t  TEMP_FC_INDEX = 0;       // 1-Wire hattındaki hangi sensör yakıt hücresinde? (açılışta Seri Monitör'e yazılır)
const uint32_t FAN_PWM_HZ    = 20000;
const uint8_t  FAN_PWM_BITS  = 8;

// ESP32 Arduino çekirdeği 3.x ile 2.x arasında PWM işlevleri değişti
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define FAN_PWM_INIT()  Serial.printf("Fan PWM (GPIO%d, %lu Hz): %s\n", PIN_FAN, (unsigned long)FAN_PWM_HZ, ledcAttach(PIN_FAN, FAN_PWM_HZ, FAN_PWM_BITS) ? "hazir" : "BASARISIZ")
  #define FAN_PWM_WRITE(d) ledcWrite(PIN_FAN, (d))
#else
  #define FAN_PWM_INIT()  do { ledcSetup(0, FAN_PWM_HZ, FAN_PWM_BITS); ledcAttachPin(PIN_FAN, 0); } while (0)
  #define FAN_PWM_WRITE(d) ledcWrite(0, (d))
#endif

// ---------------- nesneler ----------------
Adafruit_INA219  inaFC(INA_FC_ADDR ? INA_FC_ADDR : 0x40), inaPV(INA_PV_ADDR ? INA_PV_ADDR : 0x41);
OneWire          oneWire(PIN_ONEWIRE);
DallasTemperature ds(&oneWire);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
WiFiClientSecure net;
PubSubClient     mqtt(net);
WiFiClient       netPub;              // herkese açık sunucu (şifresiz, TLS'siz)
PubSubClient     mqttPub(netPub);
uint32_t         tPubTry = 0;
bool             timeSet = false;

struct Line { float v = NAN, vl = NAN, i = NAN, p = NAN; };   // v: kaynak ucu (Vin+), vl: yük ucu (Vin−)
Line pv, fc;
float tFC = NAN, tEL = NAN;
bool  okPV = false, okFC = false, okOled = false;
DeviceAddress addrT[2]; uint8_t nTemp = 0;

enum FanMode { FAN_AUTO, FAN_ON, FAN_OFF, FAN_PCT };
FanMode fanMode = FAN_AUTO;
uint8_t fanCmdPct = FAN_MAX_PCT, fanPct = 0;
bool    fanAutoOn = false;

String   warn[8]; uint8_t nWarn = 0;
uint32_t tSensor = 0, tPublish = 0, tWifiTry = 0, tMqttTry = 0;

// ---------------- yardımcılar ----------------
static const char* fanModeName() {
  switch (fanMode) { case FAN_ON: return "on"; case FAN_OFF: return "off"; case FAN_PCT: return "pct"; default: return "auto"; }
}
static void addWarn(const char* code) { if (nWarn < 8) warn[nWarn++] = code; }

bool i2cHas(uint8_t addr) { Wire.beginTransmission(addr); return Wire.endTransmission() == 0; }

// INA_SAMPLES okumanın ortalaması. v = kaynak ucu (Vin+ = bus + şönt): yakıt hücresinin / panelin kendi gerilimi.
void readIna(Adafruit_INA219& ina, bool ok, Line& L) {
  if (!ok) { L = Line(); return; }
  float bus = 0, shunt = 0, ma = 0;
  for (uint8_t k = 0; k < INA_SAMPLES; k++) { bus += ina.getBusVoltage_V(); shunt += ina.getShuntVoltage_mV(); ma += ina.getCurrent_mA(); delay(5); }
  bus /= INA_SAMPLES; shunt /= INA_SAMPLES;
  float i = ma / INA_SAMPLES / 1000.0f;
  if (fabsf(i) < I_ZERO_A) i = 0;
  L.vl = bus; L.v = bus + shunt / 1000.0f; L.i = i; L.p = L.v * i;
}

float readTemp(uint8_t idx) {
  if (idx >= nTemp) return NAN;
  float t = ds.getTempC(addrT[idx]);
  return (t == DEVICE_DISCONNECTED_C || t < -55) ? NAN : t;
}

void applyFan() {
  float tmax = NAN;
  if (!isnan(tFC)) tmax = tFC;
  if (!isnan(tEL)) tmax = isnan(tmax) ? tEL : max(tmax, tEL);
  if (isnan(tmax)) fanAutoOn = true;                    // sıcaklık okunamıyorsa güvenli taraf: aç
  else if (tmax >= FAN_ON_C) fanAutoOn = true;
  else if (tmax <= FAN_OFF_C) fanAutoOn = false;
  switch (fanMode) {
    case FAN_ON:  fanPct = FAN_MAX_PCT; break;
    case FAN_OFF: fanPct = 0; break;
    case FAN_PCT: fanPct = min(fanCmdPct, FAN_MAX_PCT); break;
    default:      fanPct = fanAutoOn ? FAN_MAX_PCT : 0;
  }
  FAN_PWM_WRITE((uint32_t)fanPct * ((1u << FAN_PWM_BITS) - 1) / 100);
}

// Teşhis: DS18B20'lerin hangi pine bağlı olduğunu bulur (Seri Monitör'e "tara" yazın).
// I²C (21, 22), UART (1, 3) ve flaş (6–11) pinleri taranmaz.
void scanOneWirePins() {
  const uint8_t pins[] = { 4, 5, 13, 14, 15, 16, 17, 18, 19, 23, 25, 26, 27, 32, 33 };
  Serial.println("[tara] DS18B20 araniyor...");
  bool any = false;
  for (uint8_t p : pins) {
    OneWire ow(p); uint8_t a[8]; uint8_t n = 0;
    ow.reset_search();
    while (n < 4 && ow.search(a)) { if (OneWire::crc8(a, 7) == a[7] && (a[0] == 0x28 || a[0] == 0x10 || a[0] == 0x22)) n++; }
    if (n) { Serial.printf("[tara] GPIO%u: %u sensor\n", p, n); any = true; }
  }
  if (!any) Serial.println("[tara] hicbir pinde sensor bulunamadi: kablo, 4,7 kOhm pull-up ve 3V3/GND baglantisini kontrol edin");
  Serial.printf("[tara] bitti. Su an kullanilan pin: GPIO%d\n", PIN_ONEWIRE);
  FAN_PWM_INIT(); applyFan();                // tarama fan pinini de yokladı: PWM'i yeniden kur
  oneWire.begin(PIN_ONEWIRE);                // asıl 1-Wire hattını geri al
}

void handleFanCmd(String s) {
  s.trim(); s.toLowerCase();
  if (s == "tara" || s == "scan") { scanOneWirePins(); return; }
  if (s == "auto" || s == "oto") fanMode = FAN_AUTO;
  else if (s == "on" || s == "ac" || s == "1") fanMode = FAN_ON;
  else if (s == "off" || s == "kapat" || s == "0") fanMode = FAN_OFF;
  else if (s.length() && isDigit(s[0])) { fanMode = FAN_PCT; fanCmdPct = (uint8_t)constrain(s.toInt(), 0, 100); }
  else { Serial.printf("[fan] bilinmeyen komut: %s\n", s.c_str()); return; }
  Serial.printf("[fan] komut: %s -> mod %s\n", s.c_str(), fanModeName());
  applyFan();
  tPublish = 0;                                          // yeni durumu hemen yayınla
}

// ---------------- bağlantı (bloklamadan yeniden dener) ----------------
void ensureWifi() {
  static bool wasUp = false;
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    if (!wasUp) { wasUp = true; Serial.printf("[wifi] baglandi: %s, IP %s, sinyal %d dBm\n", WIFI_SSID, WiFi.localIP().toString().c_str(), WiFi.RSSI()); }
    return;
  }
  wasUp = false;
  if (millis() - tWifiTry < 15000 && tWifiTry) return;
  if (tWifiTry) {   // önceki denemenin neden başarısız olduğunu söyle
    const char* why = st == WL_NO_SSID_AVAIL ? "ag bulunamadi: ad yanlis, ag 5 GHz ya da menzil disinda"
                    : st == WL_CONNECT_FAILED ? "baglanti reddedildi: sifre yanlis olabilir"
                    : st == WL_CONNECTION_LOST ? "baglanti koptu"
                    : st == WL_DISCONNECTED ? "cevap yok: sifre yanlis ya da ag kurumsal giris istiyor (eduroam vb.)"
                    : "bilinmeyen durum";
    Serial.printf("[wifi] '%s' agina baglanamadi (durum %d): %s\n", WIFI_SSID, (int)st, why);
  }
  tWifiTry = millis();
  Serial.printf("[wifi] '%s' agina baglaniliyor...\n", WIFI_SSID);
  WiFi.disconnect(); WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (millis() - tMqttTry < 5000 && tMqttTry) return;
  tMqttTry = millis();
  String id = "h2ikiz-esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[mqtt] %s:%d baglaniliyor...\n", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(id.c_str(), MQTT_USER, MQTT_PASS)) {
    Serial.println("[mqtt] baglandi");
  } else {
    Serial.printf("[mqtt] basarisiz, durum %d\n", mqtt.state());
  }
}

// herkese açık sunucu: kullanıcı adı / şifre yok; bağlanamazsa 10 s'de bir yeniden dener
void ensurePub() {
  if (WiFi.status() != WL_CONNECTED || mqttPub.connected()) return;
  if (millis() - tPubTry < 10000 && tPubTry) return;
  tPubTry = millis();
  if (!timeSet) { configTime(0, 0, "pool.ntp.org", "time.google.com"); timeSet = true; }   // ölçüme zaman damgası için
  String id = "h2ikiz-pub-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[acik] %s:%d baglaniliyor...\n", PUB_HOST, PUB_PORT);
  if (mqttPub.connect(id.c_str())) Serial.println("[acik] baglandi");
  else Serial.printf("[acik] basarisiz, durum %d\n", mqttPub.state());
}

// ---------------- yayın ----------------
static void putNum(JsonDocument& d, const char* k, float x, uint8_t dec) {
  if (isnan(x)) d[k] = nullptr; else d[k] = serialized(String(x, (unsigned int)dec));
}

void publish() {
  JsonDocument d;
  putNum(d, "pv_v", pv.v, 3); putNum(d, "pv_vl", pv.vl, 3); putNum(d, "pv_i", pv.i, 4); putNum(d, "pv_p", pv.p, 3);
  putNum(d, "fc_v", fc.v, 3); putNum(d, "fc_i", fc.i, 4); putNum(d, "fc_p", fc.p, 4);
  putNum(d, "t_fc", tFC, 1);  putNum(d, "t_el", tEL, 1);
  d["fan"] = fanPct > 0 ? 1 : 0; d["fan_pct"] = fanPct; d["fan_mode"] = fanModeName();
  JsonArray w = d["warn"].to<JsonArray>(); for (uint8_t k = 0; k < nWarn; k++) w.add(warn[k]);
  d["up"] = millis() / 1000; d["rssi"] = WiFi.RSSI();
  time_t now = time(nullptr); if (now > 1700000000) d["ts"] = (uint32_t)now;   // gerçek zaman (NTP); ikiz ölçümün yaşını bundan bulur
  char buf[480]; size_t n = serializeJson(d, buf, sizeof(buf));
  // (const uint8_t*) dönüşümü şart: yoksa PubSubClient n'yi "retained" bayrağı sanan başka bir işlevi seçer
  bool ok = mqtt.connected() && mqtt.publish(TOPIC_TELE, (const uint8_t*)buf, (unsigned int)n, false);
  // herkese açık sunucuya "retained" (son mesaj saklanır): sayfayı yeni açan beklemeden son ölçümü görür
  bool okPub = mqttPub.connected() && mqttPub.publish(PUB_TOPIC, (const uint8_t*)buf, (unsigned int)n, true);
  Serial.printf("[yayin] adafruit %s · acik %s %s\n", ok ? "ok" : "YOK", okPub ? "ok" : "YOK", buf);
}

// ---------------- ekran ----------------
// 128×64, iki renkli: üst 16 satır sarı (başlık, bağlantı, varsa uyarı), altı mavi (ölçümler).
// İki DS18B20 de panelin arkasında (16.12.2026): ekrandaki sıcaklık ikisinin ortalamasıdır.
static void printRight(const char* s, int16_t y, uint8_t size) {
  oled.setTextSize(size); oled.setCursor(128 - (int16_t)strlen(s) * 6 * size, y); oled.print(s);
}
static void fmtV(char* b, size_t n, float v) { if (isnan(v)) snprintf(b, n, "--V"); else snprintf(b, n, "%.2fV", v); }
static void fmtI(char* b, size_t n, float i) {
  if (isnan(i)) snprintf(b, n, "--mA"); else if (i < 1.0f) snprintf(b, n, "%.0fmA", i * 1000); else snprintf(b, n, "%.2fA", i);
}
static void fmtP(char* b, size_t n, float p) {
  if (isnan(p)) snprintf(b, n, "--mW"); else if (p < 1.0f) snprintf(b, n, "%.0fmW", p * 1000); else snprintf(b, n, "%.2fW", p);
}
// büyük sıcaklık, sağa yaslı: "36.5" + derece halkası + "C"
static void bigTemp(float t, int16_t y) {
  char b[10];
  if (isnan(t)) { printRight("--C", y, 2); return; }
  snprintf(b, sizeof(b), "%.1f", t);
  int16_t w = strlen(b) * 12, x = 128 - w - 6 - 12;
  oled.setTextSize(2); oled.setCursor(x, y); oled.print(b);
  oled.drawCircle(x + w + 2, y + 2, 2, SSD1306_WHITE);
  oled.setCursor(x + w + 6, y); oled.print("C");
}
static float panelTemp() {
  if (!isnan(tFC) && !isnan(tEL)) return (tFC + tEL) / 2;
  return isnan(tFC) ? tEL : tFC;
}
void drawOled() {
  if (!okOled) return;
  char a[16], b[16], l[24];
  const bool pvMode = INA_PV_ADDR != 0;
  const Line& m = pvMode ? pv : fc;          // büyük gösterilen hat
  const bool okM = pvMode ? okPV : okFC;
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE);
  // --- sarı bölge: başlık, bağlantı durumu, uyarı (yalnızca varsa) ---
  oled.setTextSize(1); oled.setCursor(0, 0); oled.print(pvMode ? "PV PANEL" : "YAKIT HUCRESI");
  const bool wifi = WiFi.status() == WL_CONNECTED, mq = mqtt.connected(), pb = mqttPub.connected();
  // CANLI: herkese açık sunucuya bağlı (sayfayı açan herkes görüyor); "+A" Adafruit IO da bağlıysa
  printRight(!wifi ? "WiFi --" : pb ? (mq ? "CANLI+A" : "CANLI") : mq ? "yalniz A" : "MQTT --", 0, 1);
  if (nWarn) {
    snprintf(l, sizeof(l), "! %s", warn[0].c_str()); l[nWarn > 1 ? 17 : 21] = 0;
    oled.setTextSize(1); oled.setCursor(0, 8); oled.print(l);
    if (nWarn > 1) { snprintf(a, sizeof(a), "+%u", (unsigned)(nWarn - 1)); printRight(a, 8, 1); }
  }
  // --- mavi bölge ---
  if (!okM) {
    oled.setTextSize(1); oled.setCursor(0, 28); oled.print("INA219 bulunamadi");
    oled.setCursor(0, 40); oled.print("adres / SDA-SCL?"); oled.display(); return;
  }
  // büyük: gerilim + akım, güç (V × I) + panel sıcaklığı
  fmtV(a, sizeof(a), m.v); oled.setTextSize(2); oled.setCursor(0, 16); oled.print(a);
  fmtI(b, sizeof(b), m.i); printRight(b, 16, 2);
  fmtP(a, sizeof(a), (isnan(m.v) || isnan(m.i)) ? NAN : m.v * m.i); oled.setTextSize(2); oled.setCursor(0, 33); oled.print(a);
  bigTemp(panelTemp(), 33);
  // küçük: elektrolizör (PV hattının yük ucu, aynı akım) ve yakıt hücresi
  oled.setTextSize(1);
  if (pvMode) {
    fmtV(a, sizeof(a), pv.vl); fmtP(b, sizeof(b), (isnan(pv.vl) || isnan(pv.i)) ? NAN : pv.vl * pv.i);
    snprintf(l, sizeof(l), "EL %-7s %s", a, b); oled.setCursor(0, 49); oled.print(l);
    if (okFC) { fmtV(a, sizeof(a), fc.v); fmtI(b, sizeof(b), fc.i); snprintf(l, sizeof(l), "YH %-7s %s", a, b); }
    else snprintf(l, sizeof(l), "YH olculmuyor");
    oled.setCursor(0, 57); oled.print(l);
  } else {
    snprintf(l, sizeof(l), "EL olculmuyor"); oled.setCursor(0, 49); oled.print(l);
    snprintf(l, sizeof(l), "(sicaklik: panel)"); oled.setCursor(0, 57); oled.print(l);
  }
  oled.display();
}

// DS18B20'leri arar; bulamazsa döngüde 10 s'de bir yeniden denenir
uint32_t tTempScan = 0;
void scanTemps() {
  tTempScan = millis();
  ds.begin(); ds.setWaitForConversion(false); ds.setResolution(11);
  nTemp = min<uint8_t>(ds.getDeviceCount(), 2);
  Serial.printf("DS18B20 (GPIO%d): %u sensor bulundu\n", PIN_ONEWIRE, nTemp);
  for (uint8_t k = 0; k < nTemp; k++) {
    ds.getAddress(addrT[k], k);
    Serial.printf("DS18B20 #%u adres: ", k);
    for (uint8_t b = 0; b < 8; b++) Serial.printf("%02X", addrT[k][b]);
    Serial.println(k == TEMP_FC_INDEX ? "  (yakit hucresi)" : "  (elektrolizor)");
  }
  ds.requestTemperatures();
}

// ---------------- kurulum ----------------
void setup() {
  Serial.begin(115200); delay(200);
  Serial.println("\nH2 dijital ikiz - ESP32 olcum dugumu");
  Serial.printf("Pinler: SDA %d, SCL %d, DS18B20 %d, fan %d\n", PIN_SDA, PIN_SCL, PIN_ONEWIRE, PIN_FAN);
  Wire.begin(PIN_SDA, PIN_SCL);
  FAN_PWM_INIT(); FAN_PWM_WRITE(0);

  // kalibrasyon 32 V, 2 A (0,1 Ω şönt)
  okFC = INA_FC_ADDR && i2cHas(INA_FC_ADDR) && inaFC.begin(); if (okFC) inaFC.setCalibration_32V_2A();
  okPV = INA_PV_ADDR && i2cHas(INA_PV_ADDR) && inaPV.begin(); if (okPV) inaPV.setCalibration_32V_2A();
  if (INA_FC_ADDR) Serial.printf("INA219 yakit hucresi (0x%02X): %s\n", INA_FC_ADDR, okFC ? "var" : "YOK");
  if (INA_PV_ADDR) Serial.printf("INA219 PV (0x%02X): %s\n", INA_PV_ADDR, okPV ? "var" : "YOK");
  else Serial.println("INA219 PV: ayarda kapali (PV ikizde simulasyonda kalir)");

  scanTemps();

  okOled = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Serial.printf("OLED: %s\n", okOled ? "var" : "YOK");

  WiFi.mode(WIFI_STA);
  // TLS: bağlantı şifrelenir; sunucu sertifikası doğrulanmaz (basitlik için). Daha sıkı güvenlik için
  // net.setCACert(...) ile sunucunun kök sertifikası verilebilir.
  net.setInsecure();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqttPub.setServer(PUB_HOST, PUB_PORT);
  mqttPub.setBufferSize(512);
  mqttPub.setKeepAlive(30);
  mqttPub.setSocketTimeout(5);
  Serial.println("Seri komutlar: auto | on | off | 0-100 (fan) | tara (DS18B20 pinini bul)");
}

// ---------------- döngü ----------------
void loop() {
  ensureWifi(); ensureMqtt(); mqtt.loop(); ensurePub(); mqttPub.loop();

  // yerel fan kontrolü: Seri Monitör'den komut
  if (Serial.available()) handleFanCmd(Serial.readStringUntil('\n'));

  if (nTemp < 2 && millis() - tTempScan >= 10000) scanTemps();   // eksik sensör varsa yeniden ara

  if (millis() - tSensor >= SENSOR_MS) {
    tSensor = millis();
    readIna(inaPV, okPV, pv); readIna(inaFC, okFC, fc);
    float t0 = readTemp(TEMP_FC_INDEX), t1 = readTemp(TEMP_FC_INDEX == 0 ? 1 : 0);
    tFC = t0; tEL = t1;
    ds.requestTemperatures();                            // bir sonraki okuma için (bloklamaz)

    nWarn = 0;
    if (INA_PV_ADDR && !okPV) addWarn("INA_PV_MISSING");
    if (INA_FC_ADDR && !okFC) addWarn("INA_FC_MISSING");
    if (!isnan(fc.i) && fc.i < -I_ZERO_A) addWarn("FC_I_NEG");        // Vin+ / Vin− ters bağlı
    if (!isnan(pv.i) && pv.i < -I_ZERO_A) addWarn("PV_I_NEG");
    if (isnan(tFC)) addWarn("T_FC_MISSING");
    if (isnan(tEL)) addWarn("T_EL_MISSING");
    if (!isnan(tFC) && tFC > T_WARN_C) addWarn("T_FC_HIGH");
    if (!isnan(tEL) && tEL > T_WARN_C) addWarn("T_EL_HIGH");
    if (!isnan(pv.i) && pv.i > I_WARN_A) addWarn("PV_I_HIGH");
    if (!isnan(fc.i) && fc.i > I_WARN_A) addWarn("FC_I_HIGH");

    applyFan(); drawOled();
  }

  if (millis() - tPublish >= PUBLISH_MS || tPublish == 0) {
    tPublish = millis();
    publish();
  }
}
