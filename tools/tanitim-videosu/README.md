# Tanıtım videosu üretimi

`H2_Dijital_Ikiz_Kisa_30sn_TR.mp4` ve `H2_Digital_Twin_Short_30s_EN.mp4` bu iki betikle üretilir (18.12.2026).

1. `node rec.js tr <kare_klasörü> 30` — Chrome'u görünmez modda açar, sayfayı `?record` modunda kare kare ilerletir
   (`__twin.tick`), altyazı / başlık kartı / tıklama halkasını sayfanın üstüne çizer ve 900 JPEG kare kaydeder.
   Sahne zamanları ve altyazılar `rec.js` içindeki `SC` ve `TXT`'te. `ROOT` ve Chrome yolu bu bilgisayara göre yazılı.
2. `node audio.js <kare_klasörü>/sfx.json tr.wav 30` — fon müziği, geçiş "vuş"u, tıklama ve çan seslerini üretir (seslendirme yok).
3. `ffmpeg -framerate 30 -i <kare_klasörü>/%04d.jpg -i tr.wav -c:v libx264 -preset slow -crf 20 -pix_fmt yuv420p -c:a aac -b:a 128k -movflags +faststart -shortest tr.mp4`

ffmpeg bilgisayarda kurulu değildir; `npm install ffmpeg-static` ile geçici bir klasöre indirilip kullanıldı.
İngilizce için 1. adımda `tr` yerine `en`.
