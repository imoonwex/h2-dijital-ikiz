# Güneş–Hidrojen Dijital İkizi (H₂ Üreteç Uzak Deney Seti)

Heliocentris **Dr FuelCell® Professional** deney setinin web tabanlı dijital ikizi.
Zincir: **Işık → PV panel → PEM elektrolizör (H₂/O₂) → gaz depoları → yakıt hücresi → motor + pervane**

🔗 **Canlı uygulama:** https://akyuz11.github.io/h2-dijital-ikiz/

## Hızlı başlangıç
- Tarayıcıda açmak için: yukarıdaki link, ya da `index.html` dosyasına çift tıklayın.
- Kurulum gerekmez. Tek dosyalık HTML/CSS/JS uygulaması (Chart.js CDN üzerinden yüklenir).
- Yerel sunucuyla çalıştırmak isterseniz: `python -m http.server 8000` → http://localhost:8000

## Dosyalar
| Dosya | Açıklama |
|---|---|
| `index.html` | Uygulamanın tamamı (SVG sahne, model, grafikler, TR/EN, açık/koyu tema) |
| `data/deney_verileri.json` | Laboratuvar Excel ölçümleri ve üretici teknik değerleri |
| `H2_Dijital_Ikiz_Kisa_30sn_TR.mp4` | 30 sn tanıtım, Türkçe altyazılı (18.12.2026, yeşil tema) |
| `H2_Digital_Twin_Short_30s_EN.mp4` | 30 s demo, English captions (18 Dec 2026, green theme) |
| `videolar/` | İki animasyonlu ders videosu (Konu anlatımı sekmesinde) |
| `tools/tanitim-videosu/` | Tanıtım videolarını üreten betikler |
| `docs/Gelistirme_Notlari.md` | Tasarım planı, model açıklaması, geliştirme yazışmaları |

## Model özeti
- **Işık:** 0–16 kademe; kademe 1–16 laboratuvar deney gruplarına (0,5…2,0 A) karşılık gelir. Kademe sayısı `data/deney_verileri.json` içindeki `ozet_20dk` listesinden otomatik çıkar.
- **PV:** Tek diyot modeli; elektrolizör I–V eğrisiyle kesişimi ölçülen akımı verecek şekilde kalibre.
- **Üretici paneli modu:** Sağ sütundaki Panel bölümünden setin gerçek 4 hücreli paneline geçilir (15.12.2026'da spot altında ölçüldü; 1000 W/m², 25 °C'de Voc ≈ 2,35 V, Isc ≈ 1,87 A, ≈ 1,36 W); I–V grafiğinde iki panel üst üste, ⚡ Verim sekmesinde (Panel ve sıcaklık) kademe kademe karşılaştırma tablosu.
- **Elektrolizör:** Gerilim 15.12.2026 küçük akım ölçümünden (6–213 mA), üstü aynı denklemin uzatılması (model tahmini; 1 A ≈ 2,2 V), soğukken daha yüksek; H₂ debisi ölçüm tablosundan interpolasyon, Faraday teorik değeriyle karşılaştırma.
- **Yakıt hücresi:** Çift hücre, seri veya paralel bağlanabilir; iç direnç 0,175 Ω ile üretici değerlerine (seri 0,8–1,8 V, en fazla 1,7 W) kalibre.
- **Yük:** Motor + pervane, 0,3–100 Ω direnç veya açık devre. "Otomatik tarama" 10 direnci sırayla bağlayıp I–V ve güç eğrisini çıkarır.
- **Motor/pervane:** ≤3 V, ≤130 mA; birinci dereceden atalet.
- Ayrıntılar: uygulamadaki **Model notları** sekmesi ve `docs/Gelistirme_Notlari.md`.

## Bilinen notlar
- Güncel veri: 16 grup, 0,5–2,0 A, 20 dk'da 72–280 mL H₂ (Devre_Tasarimi_Veriler_guncel, 13.11.2026; 6 grup 26.11.2026'da yeniden ölçüldü).
- İlk ölçümde Faraday sınırını aşan 0,5 / 0,6 / 0,8 / 0,9 / 1,8 / 2,0 A grupları yeniden ölçüldü (yeni: 72, 90, 118, 135, 260, 276 mL; 1,8 ve 2,0 A'de 10 dk × 2). Artık 16 grubun Faraday verimi %89–99 arasında.
- Depo ölçeği 0–400 mL.
- Adres sonuna `?record` eklenirse video kaydı için kare kare kayıt modu açılır.

## Öğrenciler için: nasıl katkı yaparım?
1. Sağ üstten **Fork** edin (kendi hesabınıza kopya).
2. Kendi kopyanızda değişiklik yapın (`index.html` içinde fizik modeli `model`, metinler `i18n` sözlüğünde).
3. Fork'unuzda **Settings → Pages → Branch: main** ile kendi canlı sürümünüzü yayınlayın.
4. Ana projeye eklenmesini istediğiniz değişiklik için **Pull Request** açın.

### Geliştirme fikirleri
- [x] İngilizce altyazılı / 30 sn kısa tanıtım videosu (`H2_Dijital_Ikiz_Kisa_30sn_TR.mp4`, `H2_Digital_Twin_Short_30s_EN.mp4`)
- [x] Yük direnci seçimi (0,3–100 Ω) ve yakıt hücresi I–V / güç eğrisi deneyi
- [x] Paralel/seri yakıt hücresi bağlantı seçeneği
- [x] Gerçek PV paneli (4 hücre, Voc 2,3 V) ile karşılaştırma modu
- [x] Ölçüm verisinin `data/deney_verileri.json` dosyasından dinamik yüklenmesi (yerel sunucu/Live Server veya GitHub Pages gerekir; dosyaya çift tıklanınca gömülü yedek veri kullanılır)
- [x] Öğrenci deney föyü / quiz modu ("Deney föyü ve quiz" sekmesi: 3 rehberli deney, otomatik kontrol, 13 soruluk, verim ağırlıklı quiz, yazdır/PDF)
- [x] Konu anlatımı ("📘 Konu anlatımı" sekmesi, sayfa açılınca ilk görünen): 8 ders — enerji zinciri, güneş pili ve I–V eğrisi, elektroliz ve Faraday yasası, hidrojen depolama, yakıt hücresi, seri/paralel bağlantı, yük direnci ve en yüksek güç, verim. Her derste çizim, bu düzenekten sayısal örnek ve "Simülasyonda dene" düğmesi var.
- [x] Başlangıç rehberi (Konu anlatımının ilk sayfası; üstteki "❓ Nasıl kullanılır?" düğmesi): sayfa krokisi, 8 adımlık ilk deney, her adımda ilgili bölümü parlatan "Göster" düğmesi ve "Hızlı başlat"
- [x] Tanıtım videosu düğmesi (üst menü "▶ Tanıtım videosu"; seçili dile göre TR/EN video açılır pencerede oynar)
- [x] Canlı enerji akışı (Sankey) diyagramı (⚡ Verim sekmesi, Genel bakış) ; diyagramın altında açılır "Sankey diyagramı nasıl okunur?" açıklaması
- [x] Panel açısı (θ, 0–90°): sağ sütundaki Panel bölümünden hazır açılarla (0/15/…/90°), kaydırıcıyla ya da sayıyla girilir; panel hedef açıya yumuşakça döner; panele düşen ışık cos θ ve camdan yansıma (IAM) ile azalır, akım, H₂ üretimi, verim ve tablolar buna göre hesaplanır. Sahnede panel döner, hüzme daralır ve "Üstten görünüş" şeması açıyı gösterir. 0°'de laboratuvar verisi birebir korunur.
- [x] ⚡ Verim sekmesi (eski "Faraday verimi" ve "Verim hesabı" sekmeleri birleşti; alt sekmeler: Genel bakış · Faraday · Panel ve sıcaklık · Yakıt hücresi): (1) PV verimi adım adım (panel boyutu girilir: en × boy → alan; G·cos θ·A; U·I), en yüksek güç noktası, dolum faktörü, uyum oranı ve "fotovoltaik sistemin verimi nasıl hesaplanır" açıklaması; (2) panel sıcaklığı (−5/+5 °C, 25–100 °C hazır değerler): "25 °C'de 100 → T'de X" karşılaştırması, verim–sıcaklık grafiği, sıcaklık katsayısı β, NOCT tahmini; (3) elektrolizör Faraday ve enerji verimi hesap makinesi (kendi ölçümünüz girilebilir); (4) yakıt hücresi verimi; (5) toplam verim. Sıcaklık bütün simülasyona uygulanır (25 °C'de laboratuvar verisi birebir korunur); ölçüm tablosu ve CSV'de sıcaklık sütunu var.
- [x] Otomatik ısınma: "Lamba paneli ısıtsın" açılınca panel sıcaklığı ışığa göre (NOCT 45 °C, ortam 25 °C) ≈ 7 dk zaman sabitiyle yükselir, lamba kapanınca soğur
- [x] Deney föyü uyarısı: panel açısı 0° / sıcaklık 25 °C değilse föyün başında uyarı ve "Laboratuvar koşuluna dön" düğmesi
- [x] Ölçüm tablosu ve yakıt hücresi I–V noktaları tarayıcıda saklanır (sayfa yenilense de kaybolmaz)
- [x] Yakıt hücresi laboratuvar ölçümü (Hücre 1; 01.12.2026'da gerilim ve akım ölçü aletleriyle, 100 → 0,3 Ω): ölçüme uydurulan model (U = min(0,833; 0,838 − 0,01506·ln(I/1 mA) − 0,2755·I), RMSE 2,9 mV) varsayılan oldu; 26.11.2026 serisi (akım I = U/R hesaplanmış) JSON'da saklı; üreticinin veri sayfası "Hücre modeli" seçimiyle hâlâ kullanılabilir. Ölçülen hücre veri sayfasının ≈ %57'si kadar güç veriyor (seride en fazla ≈ 0,97 W, model tahmini). ⚡ Verim › Yakıt hücresi'nde ölçüm tablosu, model–ölçüm farkı ve doğrulama grafiği; yakıt kullanım verimi η_F kaydırıcısı (henüz ölçülmedi, 1,0). Derslerdeki yakıt hücresi sayıları artık seçili modelden hesaplanıyor.
- [x] 📡 Canlı ölçüm: ESP32 (INA219 — şu an yalnızca yakıt hücresinde 0x40, ileride PV 0x41 —, 2× DS18B20, OLED, fan) ölçümleri MQTT ile (Adafruit IO, 30 gün saklama) ikize gelir; ikiz ölçülen PV ve yakıt hücresi değerlerini kullanır, H₂ üretimini ölçülen akımdan modelle hesaplar. PV ölçülmüyorsa PV simülasyonda kalır; panel ölçülen akımda modelin beklediği gerilimi ve farkı (mV) gösterir; ölçülen düzen (tek hücre / seri / paralel) seçilebilir. Şifreler koda yazılmaz (ESP32: `secrets.h` .gitignore'da; ikiz: tarayıcıda girilir). Kurulum: `firmware/README.md`
- [x] PV paneli laboratuvar ölçümü (15.12.2026; LP3-2 halojen spot en yüksek kademede, lüksmetre 5 nokta başta ve sonda, ortalama ≈ 525 W/m²): I–V eğrisi INA219 ile (açık → 0,3 Ω), kısa devre akımı multimetreyle (1,002 A); en yüksek güç 0,899 W (0,5 Ω), dolum faktörü 0,42, verim ≈ %6,5 (hücreli yüzey 15,5 × 17 cm). "Üretici (4 hücre)" paneli bu ölçüme uydurulmuş modeli kullanır (tek diyot + seri/paralel direnç, sıcaklıkla birlikte, RMSE 3,5 mA); panel ile elektrolizör arasındaki kablolar (≈ 1,1 Ω) da hesaba katılır. ⚡ Verim › Panel ve sıcaklık'ta ölçüm tablosu, ışık haritası ve doğrulama grafiği. Ölçüm kodu: `firmware/pv_spot_test/`
- [x] Elektrolizör küçük akım ölçümü (15.12.2026): panel + seri direnç (0,3 → 100 Ω), gerilim multimetreyle elektrolizörün uçlarından; 6 mA'de 1,43 V … 213 mA'de 1,62 V (≈ 180 mA'de enerji verimi ≈ %92). Panel elektrolizörü araya 0,3 Ω konmuşken bile ≈ 213 mA ile sürüyor (20 dakikada ≈ 31 mL H₂), aradaki kablolar ≈ 1,1 Ω. İkizin elektrolizör modeli bu ölçümün denklemini kullanır; 213 mA üstü ölçülmedi, denklem uzatıldı (model tahmini). Laboratuvar gruplarında güç kaynağının ekranında okunan ≈ 2,4 V güvenilir bulunmadı. ⚡ Verim › Faraday'da ölçüm tablosu ve grafik.
- [x] Sekme simgesi (`favicon.svg`, `apple-touch-icon.png`) ve paylaşım önizlemesi (`og-image.png`, Open Graph etiketleri)
- [x] Video dersler (`videolar/`): sistemin nasıl çalıştığını anlatan iki animasyonlu video (Bölüm 1: güneş enerjisini hidrojenle depolamak, Bölüm 2: hidrojenden yeniden elektriğe; Türkçe anlatım ve altyazı). 📘 Konu anlatımı sekmesinde sol listenin altında "🎬 Video dersler" ve ilgili derslerde "Bu konunun videosu" düğmesi.
- [x] Yakıt hücresi 15.12.2026'da INA219 ile yeniden ölçüldü (Hücre 1, açık → 0,3 Ω, H₂ panelle çalışan elektrolizörden); model bu ölçüme geçirildi, hücre veri sayfasının çok altında (≈ 0,036 W/hücre).
