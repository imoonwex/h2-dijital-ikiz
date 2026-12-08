// PV PANEL + SPOT TESTI - akim, gerilim ve 5 noktada sicaklik
// Kart: ESP32 Dev Module (esp32 paketi 3.3.x! 4.0.0 ile DS18B20 calismiyor)
// Seri Monitor: 115200 baud, "New Line"
// Kutuphaneler: Adafruit INA219, Adafruit SSD1306, Adafruit GFX, OneWire, DallasTemperature
//
// Baglanti (PV hatti):
//   PV panel +      -> INA219 Vin+
//   INA219 Vin-     -> yuk +  (elektrolizor / direnc / kisa devre teli)
//   yuk -           -> PV panel -
//   PV panel -      -> ESP32 GND   (BU OLMAZSA GERILIM YANLIS OKUNUR)
//   DS18B20'ler     -> veri GPIO4 (4,7 kOhm pull-up 3V3'e), kirmizi 3V3, siyah GND
//                      hepsi ayni hatta; panelin ARKASINA yapistirin
//
// Seri komutlar:
//   s -> I2C ve sicaklik sensoru taramasi (adresleri yazar)
//   k -> KAYIT satiri yaz (her kademede bas, satiri kopyalayip Claude'a gonder)
//   z -> sureyi sifirla (yeni kademe / yeni deney basinda)
//
// Isc (kisa devre akimi) olcmek icin: yuk yerine Vin- ile panel - arasina kalin bir tel bagla.
// INA219 bu kalibrasyonla en cok ~3,2 A olcer.

#include <Wire.h>
#include <Adafruit_INA219.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ---------- AYARLAR ----------
#define INA_ADRES   0x40        // A0 lehimsiz modul -> 0x40, A0 lehimli -> 0x41
#define PIN_SDA     21
#define PIN_SCL     22
#define PIN_ONEWIRE 4
const int   ORNEK_SAYISI = 10;  // her olcumde 10 okumanin ortalamasi
const float AKIM_SIFIR_mA = 1.0;
const float AKIM_UYARI_mA = 3000; // INA219 siniri ~3,2 A
const float SICAK_UYARI_C = 80.0; // panel bunun ustune cikmasin

// Sensorlerin panel uzerindeki yeri. Taramada sensorler #0..#4 diye bulunur.
// Hangisinin nerede oldugunu bulmak icin: bir sensoru parmaginla isit, hangi #'in arttigina bak,
// sonra SIRA dizisini duzenle: SIRA[konum] = sensor numarasi.
const char* KONUM[5] = { "Sol ust", "Sag ust", "Orta", "Sol alt", "Sag alt" };
int SIRA[5] = { 0, 1, 2, 3, 4 };
// -----------------------------

Adafruit_INA219 ina(INA_ADRES);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
OneWire ow(PIN_ONEWIRE);
DallasTemperature ds(&ow);
DeviceAddress adr[5];

bool okINA = false, okOLED = false;
int nDS = 0, kayitNo = 0;
unsigned long t0 = 0;

float V = 0, mA = 0, mW = 0;
float T[5] = { NAN, NAN, NAN, NAN, NAN };   // KONUM sirasina gore

bool i2cVarMi(byte a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }

void tara() {
  Serial.println("\n------ TARAMA ------");
  okINA  = i2cVarMi(INA_ADRES);
  okOLED = i2cVarMi(0x3C);
  if (okINA) { ina.begin(); ina.setCalibration_32V_2A(); }
  if (okOLED) oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Serial.printf("INA219 0x%02X : %s\n", INA_ADRES, okINA ? "BAGLI" : "YOK (adres / SDA-SCL?)");
  Serial.printf("OLED   0x3C : %s\n", okOLED ? "BAGLI" : "YOK");

  pinMode(PIN_ONEWIRE, INPUT); delay(5);
  bool hatHigh = digitalRead(PIN_ONEWIRE) == HIGH;
  ds.begin();
  nDS = min((int)ds.getDeviceCount(), 5);
  ds.setResolution(10);                       // 0,25 C, ~190 ms
  ds.setWaitForConversion(true);
  Serial.printf("1-Wire hatti : %s\n", hatHigh ? "HIGH (direnc OK)" : "LOW! (4.7k yok / kisa devre)");
  Serial.printf("DS18B20      : %d sensor\n", nDS);
  for (int i = 0; i < nDS; i++) {
    ds.getAddress(adr[i], i);
    Serial.printf("  #%d adres: ", i);
    for (int b = 0; b < 8; b++) Serial.printf("%02X", adr[i][b]);
    int k = -1; for (int j = 0; j < 5; j++) if (SIRA[j] == i) k = j;
    Serial.printf("  -> %s\n", k >= 0 ? KONUM[k] : "(SIRA'da yok)");
  }
  Serial.println("--------------------\n");
}

String sure() {
  unsigned long s = (millis() - t0) / 1000;
  char b[12]; snprintf(b, sizeof(b), "%02lu:%02lu", s / 60, s % 60); return String(b);
}

void olc() {
  // INA219: 10 okumanin ortalamasi. Gerilim = panelin kendi ucu (Vin+ = bus + shunt)
  if (okINA) {
    float bus = 0, shunt = 0, akim = 0;
    for (int i = 0; i < ORNEK_SAYISI; i++) {
      bus += ina.getBusVoltage_V(); shunt += ina.getShuntVoltage_mV(); akim += ina.getCurrent_mA(); delay(5);
    }
    bus /= ORNEK_SAYISI; shunt /= ORNEK_SAYISI; akim /= ORNEK_SAYISI;
    if (fabs(akim) < AKIM_SIFIR_mA) akim = 0;
    V = bus + shunt / 1000.0; mA = akim; mW = V * mA;
  }
  // DS18B20: hepsi ayni anda olcer
  for (int j = 0; j < 5; j++) T[j] = NAN;
  if (nDS > 0) {
    ds.requestTemperatures();
    for (int j = 0; j < 5; j++) {
      int i = SIRA[j];
      if (i >= 0 && i < nDS) { float t = ds.getTempC(adr[i]); if (t != DEVICE_DISCONNECTED_C && t > -55) T[j] = t; }
    }
  }
}

void ozet(float& tOrt, float& tMax, float& tMin, int& n) {
  tOrt = 0; tMax = -999; tMin = 999; n = 0;
  for (int j = 0; j < 5; j++) if (!isnan(T[j])) { tOrt += T[j]; tMax = max(tMax, T[j]); tMin = min(tMin, T[j]); n++; }
  if (n) tOrt /= n;
}

void satirYaz(bool kayit) {
  float tOrt, tMax, tMin; int n; ozet(tOrt, tMax, tMin, n);
  if (kayit) Serial.printf(">>> KAYIT %d | ", ++kayitNo);
  Serial.printf("t=%s | PV: %6.3f V  %7.1f mA  %7.1f mW | T:", sure().c_str(), V, mA, mW);
  for (int j = 0; j < 5; j++) { if (isnan(T[j])) Serial.print("   -- "); else Serial.printf(" %5.1f", T[j]); }
  if (n) Serial.printf(" | ort %.1f  fark %.1f C", tOrt, tMax - tMin);
  if (mA < 0) Serial.print("  <- EKSI: Vin+ / Vin- ters bagli");
  if (mA > AKIM_UYARI_mA) Serial.print("  <- AKIM INA219 SINIRINA YAKIN");
  if (n && tMax > SICAK_UYARI_C) Serial.print("  <- PANEL COK SICAK!");
  Serial.println();
  if (kayit) Serial.println("    (T sirasi: T1 T2 T3 T4 T5 = sensor #0 #1 #2 #3 #4)");
}

// Tek ekran: gerilim (buyuk), akim, guc ve sicakliklar birlikte
void ekran() {
  if (!okOLED) return;
  float tOrt, tMax, tMin; int n; ozet(tOrt, tMax, tMin, n);
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  // sari bolge (0-15): baslik + sure, sicaklik ozeti
  oled.setCursor(0, 0); oled.print("PV PANEL   "); oled.print(sure());
  if (n && tMax > SICAK_UYARI_C) { oled.setCursor(98, 0); oled.print("SICAK"); }
  oled.setCursor(0, 8);
  if (n) oled.printf("T ort %.1f max %.1f", tOrt, tMax); else oled.print("Sicaklik sensoru yok");
  // mavi bolge (16-63)
  if (okINA) {
    oled.setTextSize(2); oled.setCursor(0, 17); oled.printf("%.3f V", V);
    oled.setTextSize(1);
    oled.setCursor(0, 35); oled.printf("Akim: %.1f mA", mA);
    oled.setCursor(0, 45); oled.printf("Guc : %.1f mW", mW);
  } else {
    oled.setCursor(0, 30); oled.print("INA219 YOK -> 's'");
  }
  // son satir: her sensorun sicakligi (T1 T2 ...)
  oled.setCursor(0, 55); oled.print("T:");
  for (int j = 0; j < 5; j++) if (!isnan(T[j])) { if (n <= 3) oled.printf(" %.1f", T[j]); else oled.printf(" %.0f", T[j]); }
  if (!n) oled.print(" --");
  oled.display();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== PV PANEL + SPOT: AKIM / GERILIM / SICAKLIK ===");
  Wire.begin(PIN_SDA, PIN_SCL);
  tara();
  t0 = millis();
  Serial.println("Komutlar: s = tarama, k = KAYIT satiri, z = sureyi sifirla\n");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's') tara();
    if (c == 'z') { t0 = millis(); Serial.println(">>> Sure sifirlandi"); }
    if (c == 'k') { olc(); satirYaz(true); }
  }

  olc();
  satirYaz(false);
  ekran();

  delay(1000);
}
