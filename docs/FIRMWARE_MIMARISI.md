# Firmware Mimarisi Planı

Bu doküman kodun **nasıl düzenleneceğini** anlatır, kodun kendisini değil. Kodu sen yazacaksın, bu plan sana bir harita olsun.

## Temel fikir: her parçanın kendi modülü

Tek bir dev dosyaya her şeyi yazmak yerine, her donanım parçası ve her görev için ayrı bir modül (bir `.h` + bir `.cpp` dosyası çifti) olacak. Faydası:

- Bir şey bozulduğunda nereye bakacağını bilirsin
- Her modülü tek başına test edebilirsin
- BLE gibi yeni bir özellik eklerken diğerlerini bozmazsın

## Modüller

| Modül | Görevi | Neyi bilir | Neyi bilmez |
|-------|--------|-----------|-------------|
| **config** | Tüm pin numaraları, I2C adresleri, zamanlama sabitleri (ör. kaç saniye hareketsizlikte uyusun) tek yerde | Sadece sabitler | Hiçbir mantık içermez |
| **display** | OLED'i başlatır, ekranı temizler, çizimi ekrana gönderir | SSD1306 kütüphanesi | Gözlerin neye benzediğini bilmez |
| **eyes** | Göz animasyonları: göz kırpma, sağa-sola bakma, şaşırma, mutlu, uykulu. Her ifadenin şekli ve kareleri | Göz çizimi, animasyon zamanlaması | Sensörleri bilmez. Sadece "şu ifadeyi yap" komutunu alır |
| **motion** (MPU6050) | Sensörü okur ve ham veriyi anlamlı olaylara çevirir: *sallandı*, *eğildi (sol/sağ)*, *ters çevrildi*, *hareketsiz*. Uykuya girmeden önce sensörü "hareket algılanınca INT pinini tetikle" moduna alır | İvme/jiro hesapları | Ekranı veya motoru bilmez |
| **touch** (TTP223) | Dokunmayı okur ve olaya çevirir: *kısa dokunma*, *uzun basma*, *çift dokunma* | Zamanlama ve titreşim önleme (debounce) | Ne anlama geldiğini bilmez |
| **haptic** (motor) | Titreşim desenleri: *kısa tık*, *çift tık*, *uzun titreşim*, *kalp atışı*. Desenleri bekleme yapmadan (non-blocking) oynatır | Motor pini, desen zamanlaması | Neden titrediğini bilmez |
| **power** | Pil gerilimini okur (opsiyonel), uykuya girme kararını uygular, uyanma sebebini söyler | Deep sleep, uyandırma pinleri | Göz veya animasyon bilmez |
| **brain** (durum makinesi) | Robotun "ruh hali". Diğer modüllerden gelen olayları alır, hangi ifadeye geçileceğine, motorun titreyip titremeyeceğine, ne zaman uyunacağına karar verir | Herkesi koordine eder | Donanım detaylarını bilmez |
| **main** | Her şeyi başlatır ve döngüde her modülün güncelleme fonksiyonunu çağırır | Sadece sıralama | Neredeyse hiç mantık içermez |
| **ble_notify** *(ileri aşama)* | Telefona bağlanır, bildirim gelince `brain`'e olay gönderir | ChronosESP32 | |

## Veri akışı

Bilgi tek yönde akar: **sensörler → olaylar → beyin → çıktılar**.

```
 ┌──────────┐   ┌──────────┐   ┌──────────────┐
 │  motion  │   │  touch   │   │ ble_notify   │   ← GİRDİLER
 └────┬─────┘   └────┬─────┘   └──────┬───────┘     (olay üretir)
      │ "sallandı"   │ "dokunuldu"    │ "bildirim geldi"
      └──────────────┼────────────────┘
                     ▼
              ┌─────────────┐
              │    brain    │                      ← KARAR
              │ (durum mak.)│
              └──────┬──────┘
         ┌───────────┼───────────┐
         ▼           ▼           ▼
    ┌────────┐  ┌────────┐  ┌────────┐
    │  eyes  │  │ haptic │  │ power  │            ← ÇIKTILAR
    └───┬────┘  └────────┘  └────────┘
        ▼
    ┌─────────┐
    │ display │
    └─────────┘
```

## Durum makinesi (brain)

Robot her an tek bir durumdadır. Olaylar onu bir durumdan diğerine geçirir.

| Durum | Gözler ne yapar | Geçiş |
|-------|-----------------|-------|
| **UYANIYOR** | Gözler yavaşça açılır | Animasyon bitince → BOŞTA |
| **BOŞTA** | Ara sıra kırpar, rastgele sağa-sola bakar | Dokunma → MUTLU. Sallanma → BAŞI DÖNÜYOR. Eğilme → BAKIYOR. Uzun süre hareketsiz → UYKULU |
| **MUTLU** | Gözler hilal şeklinde, kısa titreşim | Birkaç saniye sonra → BOŞTA |
| **BAŞI DÖNÜYOR** | Gözler spiral / X, çift titreşim | Sallanma durunca → BOŞTA |
| **BAKIYOR** | Göz bebekleri eğim yönüne kayar | Düz tutulunca → BOŞTA |
| **UYKULU** | Göz kapakları yarı kapalı, yavaş kırpar | Dokunma/hareket → BOŞTA. Süre dolarsa → UYKU |
| **UYKU** | Ekran kapanır, deep sleep | Sallanma veya dokunma → (kart yeniden başlar) → UYANIYOR |
| **BİLDİRİM** *(ileri aşama)* | Bildirim metnini gösterir, titreşir | Dokunma veya süre dolunca → BOŞTA |

Bu durumlar ve isimler sadece öneri. Robotun kişiliğini sen belirleyeceksin, istediğin kadar ekleyebilir veya değiştirebilirsin.

## Ana döngü nasıl çalışacak

En önemli kural: **döngü asla beklememeli.** `delay()` kullanırsan robot o sürede ne dokunmayı ne sallanmayı fark eder.

Bunun yerine her modül "son ne zaman çalıştım, şimdi sıram geldi mi?" diye zamana bakar (Arduino'da `millis()` ile). Döngü saniyede yüzlerce kez döner ve her turda:

1. **Girdileri oku:** motion ve touch kendi güncelleme fonksiyonlarını çalıştırır, yeni bir olay varsa bildirir.
2. **Karar ver:** brain gelen olaylara bakar, durumunu günceller, hangi ifade/titreşim gerektiğine karar verir.
3. **Çıktıları güncelle:** eyes animasyonun bir sonraki karesine geçme zamanı geldiyse geçer, haptic desenin bir sonraki adımına geçer.
4. **Ekrana çiz:** ekran saniyede ~30 kez yenilenir (her turda değil, yoksa I2C boşa meşgul olur).
5. **Uyku kontrolü:** brain UYKU dediyse power modülü robotu uyutur.

## Uyku ve uyanma akışı

Anahtarlık olduğu için zamanının çoğunu cepte, uyuyarak geçirecek. Pil ömrü bu kısma bağlı.

**Uykuya girerken (sırayla):**
1. Gözler kapanma animasyonu oynar
2. OLED ekranı kapatılır (display-off komutu, çok az akım çeker)
3. MPU6050 düşük güçlü "hareket algılama" moduna alınır, hareket olunca INT pinini tetikleyecek şekilde ayarlanır
4. GPIO3 (MPU INT) ve GPIO4 (TTP223) uyandırma pini olarak tanımlanır
5. ESP32 deep sleep'e girer

**Uyanınca:**
- ESP32-C3 deep sleep'ten çıkınca baştan başlar (sanki reset atılmış gibi). Kod en başta "neden uyandım?" diye sorar: dokunma mı, sallanma mı, ilk açılış mı. Buna göre farklı bir uyanma ifadesi gösterebilirsin.
- Deep sleep'te normal değişkenler silinir. Uykular arası hatırlanması gereken bir şey varsa (ör. kaç kez uyandı, ruh hali) özel bir bellek bölgesinde (RTC memory) saklanmalı.

## Geliştirme sırası (önerilen)

Her aşama bir öncekinin üzerine kurulur ve sonunda çalışan bir şey görürsün:

1. **Merhaba dünya:** dahili LED yanıp sönsün. Ortamın ve USB yüklemenin çalıştığını doğrular.
2. **display:** ekrana yazı yaz.
3. **eyes:** iki sabit göz çiz, sonra göz kırpma ekle.
4. **touch:** dokununca gözler kırpsın.
5. **haptic:** dokununca kısa titreşim.
6. **motion:** sallanınca farklı ifade, eğilince gözler kaysın.
7. **brain:** her şeyi durum makinesine taşı.
8. **power:** hareketsizlikte uyusun, sallanınca uyansın.
9. **Kalıcı montaj:** pertinaksa lehimle, pil ile test et.
10. **ble_notify:** telefon bildirimleri (Türkçe font ile).

## İhtiyaç duyulacak kütüphaneler (öneri)

| Amaç | Kütüphane |
|------|-----------|
| OLED | Adafruit SSD1306 + Adafruit GFX, veya U8g2 (U8g2 Türkçe karakter için daha esnek) |
| MPU6050 | Adafruit MPU6050, veya ElectronicCats MPU6050 (hareket-algılama kesmesi ayarları daha detaylı) |
| TTP223 | Gerek yok, dijital pin okuması yeterli |
| BLE bildirim | ChronosESP32 (ileri aşama) |

Türkçe karakter (ş, ğ, ı, ç, ö, ü) meselesi sadece bildirim gösterme aşamasında önem kazanır. Kütüphane seçimini o noktada U8g2 lehine değiştirmek gerekebilir, bu yüzden ekran çizimini **display** modülünde soyutlamak işini kolaylaştırır.
