# ESP32 ölçüm düğümü → dijital ikiz (MQTT)

ESP32, INA219'lardan gerilim, akım ve gücü (10 okumanın ortalaması), iki DS18B20'den sıcaklığı okur. **Tek INA219 (0x40) var; hangi hatta takılıysa programın başındaki ayardan seçilir** (15.12.2026: PV hattında). Ölçülmeyen taraf ikizde simülasyonda kalır. OLED'de gösterir, fanı sürer ve her 5 saniyede bir ölçümleri **MQTT** ile buluta gönderir. Dijital ikiz (üst menüde **📡 Canlı**) aynı yere bağlanır, ölçümleri canlı gösterir. Fan yalnızca ESP32'de yerel çalışır (sıcaklığa göre otomatik ya da Seri Monitör'den); ikiz fana komut göndermez.

```
ESP32 ──MQTT (1883, şifresiz, retained)──▶ broker.hivemq.com ◀──WebSocket (8884)── İkizi açan HERKES (şifresiz, kendiliğinden)
  │        konu: h2-dijital-ikiz/070f8aa6/olcum
  └──MQTT (TLS 8883, şifreli)──▶ Adafruit IO ◀──WebSocket (443)── İkiz, "Adafruit IO" kaynağı seçilirse (anahtarla)
           h2-olcum  └─ ölçümler 30 gün saklanır (ücretsiz plan)
```

**Herkese açık sunucu (22.12.2026'dan beri):** ESP32 her ölçümü HiveMQ'nun ücretsiz, herkese açık sunucusuna da gönderir. İkiz sayfası açılınca bu sunucuya kendiliğinden ve şifresiz bağlanır; ESP32 açıksa sayfayı açan herkes canlı ölçümü görür. Mesaj "retained" gönderildiği için sayfayı yeni açan son ölçümü hemen alır; ESP32 gerçek zamanı (`ts`, NTP) da gönderdiğinden 10 dakikadan eski bir ölçüm gösterilmez. Konu adı (`PUB_TOPIC`) firmware'de ve `index.html`'deki `LIVE_PUB`'da **aynı** olmalı. Sunucu herkese açıktır: konu adını bilen biri bu konuya mesaj gönderebilir. İkiz gelen mesajdan yalnızca sayıları ve bilinen uyarı kodlarını alır (sayfaya kod sokulamaz), ama sahte sayılar gösterilebilir; ölçümler gösterim içindir.

> 🔒 **Şifreler hiçbir zaman koda yazılmaz.** ESP32'nin şifreleri `secrets.h` dosyasındadır ve bu dosya `.gitignore`'da olduğu için GitHub'a gitmez. İkizde Adafruit IO kullanıcı adı ve anahtarı yalnızca bağlanan kişinin tarayıcısında girilir. Herkese açık sunucunun şifresi yoktur.

## 0. INA219 bağlantısı ve adres ayarı

```
Yakıt hücresi +  → INA219 Vin+
INA219 Vin−      → yük + (direnç / motor)
yük −            → yakıt hücresi −
yakıt hücresi −  → ESP32 GND   (bu olmazsa gerilim yanlış okunur)
```

Programın başındaki ayarlar:

```cpp
// INA219 PV hattındaysa (panel + → Vin+, Vin− → elektrolizör +):
#define INA_FC_ADDR 0x00
#define INA_PV_ADDR 0x40
// INA219 yakıt hücresindeyse: INA_FC_ADDR 0x40, INA_PV_ADDR 0x00. İkinci INA219 (A0 lehimli, 0x41) eklenince ikisi birden.
```

PV INA219'u eklerken: panel + → Vin+, Vin− → elektrolizör +, panelin − ucu → ESP32 GND. Akım eksi görünürse (`FC_I_NEG` / `PV_I_NEG` uyarısı) Vin+ ve Vin− ters bağlıdır.

İkizdeki **📡 Canlı** panelinde "Ölçülen" kutusundan neyi ölçtüğünüzü seçin (tek hücre / seri / paralel). Panel, ölçülen akımda modelin beklediği gerilimi ve farkı gösterir.

## 1. Adafruit IO hesabı (bulut)

1. <https://io.adafruit.com> adresinde ücretsiz hesap açın.
2. **Feeds → New Feed** ile bir feed oluşturun: `h2-olcum`. ESP32 ilk mesajı gönderdiğinde feed kendiliğinden de oluşabilir.
3. Sağ üstteki **🔑 (Key)** simgesine basın. **Username** ve **Active Key** değerlerini not edin. Bu anahtar şifre gibidir; kimseyle paylaşmayın, hiçbir dosyaya yazıp GitHub'a göndermeyin.

Ücretsiz plan: dakikada en çok 30 mesaj (ESP32 5 s'de bir = dakikada 12), 10 feed, veriler 30 gün saklanır. Feed sayfasından grafik görülebilir ve CSV indirilebilir.

## 2. Arduino IDE

1. **Dosya → Tercihler → Ek kart yöneticisi adresleri**: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Araçlar → Kart → Kart Yöneticisi**: "esp32" (Espressif) kurun. Kart olarak **ESP32 Dev Module** seçin.
   > ⚠️ **Sürüm 3.3.x kullanın, 4.0.0 kullanmayın.** 4.0.0 ile OneWire kütüphanesi çalışmıyor: DS18B20'ler bulunamıyor ("0 sensor bulundu"), 1-Wire hattı HIGH olsa bile. 26.11.2026'da denendi; 3.3'e düşünce iki sensör de okundu. Arduino IDE güncelleme önerirse esp32 paketini güncellemeyin.
3. **Araçlar → Kütüphaneleri Yönet** ile şunları kurun:
   - Adafruit INA219
   - Adafruit SSD1306 ve Adafruit GFX Library
   - OneWire ve DallasTemperature
   - PubSubClient (Nick O'Leary)
   - ArduinoJson (Benoit Blanchon, **sürüm 7**)

## 3. Şifre dosyası

1. `firmware/h2_ikiz_esp32/secrets.example.h` dosyasını aynı klasöre **`secrets.h`** adıyla kopyalayın.
2. `secrets.h` içine Wi-Fi adını ve şifresini, Adafruit IO kullanıcı adını ve anahtarını yazın. ESP32 yalnızca **2,4 GHz** ağlara bağlanır.
3. Kontrol: VS Code'da **Source Control** listesinde `secrets.h` **görünmemeli**. Görünürse commit etmeyin ve bana haber verin.

## 4. Yükleme ve ilk kontrol

1. `h2_ikiz_esp32.ino` dosyasını Arduino IDE'de açın, ESP32'yi USB ile bağlayın, **Yükle**'ye basın.
2. **Seri Monitör**'ü açın (115200 baud). Şunları görmelisiniz:
   - `INA219 PV (0x40): var` (ya da INA219 yakıt hücresindeyse `INA219 yakit hucresi (0x40): var`)
   - İki `DS18B20 #… adres` satırı ve hangisinin yakıt hücresi sayıldığı
   - `[wifi] …`, ardından `[mqtt] baglandi`
   - 5 saniyede bir `[yayin] ok {…}`
3. **Sıcaklık sensörlerinin yeri:** Yakıt hücresindeki sensörü elinizle ısıtın. Seri Monitör'de `t_fc` değeri artmalı. `t_el` artıyorsa programın başındaki `TEMP_FC_INDEX` değerini `0`'dan `1`'e çevirip yeniden yükleyin.
4. **Fan:** Seri Monitör'e `on`, `off`, `auto` ya da `40` (yüzde) yazarak deneyin. Program PWM'i en çok %55'te tutar.

## 5. İkize bağlanma

**Herkese açık sunucu (varsayılan):** Hiçbir şey yapmanız gerekmez. Sayfa açılınca ikiz kendiliğinden bağlanır; ESP32 açıksa birkaç saniye içinde sağ konsolda **📡 Canlı ölçüm** paneli belirir. Bu modda "Simülasyon yerine ölçümleri kullan" başta kapalıdır: ölçümler panelde görünür, simülasyonu ölçüme bağlamak için kutucuğu işaretleyin. Ziyaretçi **📡 Canlı** penceresinde "Bağlantıyı kes" derse o tarayıcıda bir daha kendiliğinden bağlanmaz ("Bağlan" ile geri açılır).

**Adafruit IO (anahtarla):**
1. Üst menüdeki **📡 Canlı** düğmesine basın, **Kaynak**'ta "🔑 Adafruit IO"yu seçin.
2. **Kullanıcı adı** ve **Anahtar** alanlarına Adafruit IO bilgilerinizi girin. Sunucu ve konular varsayılan olarak doğrudur.
3. **Bağlan**'a basın. Birkaç saniye içinde başlıktaki nokta yeşile döner ve sağ konsolda **📡 Canlı ölçüm** paneli belirir.
4. "Simülasyon yerine ölçümleri kullan" açıkken PV ve yakıt hücresinin gerilim ve akımı ölçümden gelir, H₂ üretimi ölçülen akımdan modelle hesaplanır. Sahnede "📡 Gerçek ölçüm kullanılıyor" yazar. 20 s ölçüm gelmezse ikiz kendiliğinden simülasyona döner.

## Gönderilen veri (JSON)

| Alan | Anlamı |
|---|---|
| `pv_v`, `pv_vl` | PV gerilimi: panel ucu (Vin+) ve elektrolizör ucu (Vin−), V |
| `pv_i`, `pv_p` | PV akımı (A) ve gücü (W) |
| `fc_v`, `fc_i`, `fc_p` | Yakıt hücresi gerilimi (V), akımı (A), gücü (W) |
| `t_fc`, `t_el` | Yakıt hücresi ve elektrolizör sıcaklığı (°C; okunamazsa `null`) |
| `fan`, `fan_pct`, `fan_mode` | Fan açık mı (0/1), PWM yüzdesi, mod (`auto` / `on` / `off` / `pct`) |
| `warn` | Uyarı kodları: `T_FC_HIGH`, `T_EL_HIGH` (> 55 °C), `PV_I_HIGH`, `FC_I_HIGH` (> 1,9 A), `INA_PV_MISSING`, `INA_FC_MISSING`, `T_FC_MISSING`, `T_EL_MISSING` |
| `up`, `rssi` | Açılıştan beri geçen süre (s), Wi-Fi sinyali (dBm) |
| `ts` | Ölçümün gerçek zamanı (Unix saniyesi, NTP'den; saat henüz alınmadıysa yok). İkiz ölçümün yaşını bundan bulur. |

## Sorun giderme

- **`[mqtt] basarisiz, durum 5`**: kullanıcı adı ya da anahtar yanlış.
- **`durum -2`**: internet yok ya da sunucu adı yanlış.
- **Mesajlar bir süre gelip sonra kesiliyor**: Adafruit IO dakikada 30 mesaj sınırı aşılmış olabilir. `PUBLISH_MS` değerini büyütün.
- **İkiz "Bağlı, ölçüm bekleniyor" diyor ama veri gelmiyor**: ikizdeki ölçüm konusu ile `secrets.h`'teki `TOPIC_TELE` aynı olmalı (`kullanici/feeds/h2-olcum`).
- **Değerler ters işaretli**: INA219'un Vin+ ve Vin− uçları ters bağlanmış.
- **TLS notu**: Bağlantı şifrelidir, ama basitlik için sunucu sertifikası doğrulanmaz (`net.setInsecure()`). Daha sıkı güvenlik için `net.setCACert(...)` ile sunucunun kök sertifikası verilebilir.
