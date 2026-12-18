# Sıcak silikon rehberi (Pip)

## 0. Önce kontrol
- Pip tam çalışıyor mu (gözler, dokunma, eğme)? Silikondan sonra kablo değiştirmek zor.
- Sonra **switch kapalı, USB çıkarılmış** olsun. Silikonu Pip kapalıyken sür.

## 1. Hazırlık
- Masaya kağıt/karton ser.
- Çubuğu tak, fişe tak, 3–5 dk ısınsın.
- Tabancayı hep ayağına dik koy.
- ⚠️ Uç ve akan silikon çok sıcak. Yakında bir bardak su olsun, damlarsa hemen soğuk suya tut.
- Önce kağıda 2–3 deneme damlası yap.

## 2. Teknik
- Az sür: her seferinde mercimek/bezelye kadar.
- Ucu yüzeye değdirmeden, 1–2 mm yukarıdan bırak.
- Çekerken ince iplikler olur: ucu küçük daire çizerek çek. Kalanları soğuyunca elle al.
- 30 sn kıpırdatma, 2–3 dk'da sertleşir.

## 3. Nereye
1. **Breadboard'daki erkek uçlar:** siyah plastik kılıfların breadboard'a girdiği dibe, sıra boyunca ince şerit. Bir seferde 3–4 kablo. ESP32'nin pinlerine/gövdesine değme.
2. **Modüllerdeki dişi uçlar** (OLED, MPU, dokunmatik): plastik kılıfın modül kartıyla birleştiği yere bir damla.
3. **Switch lehimleri:** iki lehimli bacağın üstüne birer damla (yalıtım + kopmasın). Kayan tırnağa değme.
4. **TP4056 lehimleri:** OUT+ ve OUT− lehimlerinin üstüne birer damla.
5. **Kablo demetleri:** fişlerden 2–3 cm geride, breadboard'un yan duvarına bir damla (gerilim kesici).
6. **MPU → OLED arkası:** araya karton veya 2–3 kat bant, silikonu köşelerden sür. Kenarlar ekranla aynı hizada.

## 4. ❌ Asla
- İki USB-C girişi (ESP32 ve TP4056)
- ESP32 düğmeleri (BOOT, RST)
- Switch'in kayan tırnağı
- Pilin kendisi (bant/lastikle tut)
- OLED ekran yüzü, dokunmatiğin dokunma yüzeyi

## 5. Hata olursa sökme
- Soğuk silikon kenarından tırnak/penseyle soyulur.
- Zorsa kenarına alkol/kolonya damlat, 1 dk bekle, soy.
- Ya da saç kurutma makinesiyle 20–30 sn ısıt, yumuşayınca çek.
- Elektroniğin yanında bıçak kullanma.

## 6. Son
5 dk soğusun, switch'i aç, test et. Sorun olursa USB'ye tak (switch kapalı).
