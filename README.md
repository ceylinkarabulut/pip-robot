# Pip: anahtarlık robot

[![build](https://github.com/ceylinkarabulut/pip-robot/actions/workflows/build.yml/badge.svg)](https://github.com/ceylinkarabulut/pip-robot/actions/workflows/build.yml)

Anahtarlık boyutunda, cepte taşınabilen interaktif bir mini robot. Adı **Pip**: utangaç ve meraklı.

![Pip'in yüz ifadeleri](docs/pip_yuzu.png)

- 0.96" OLED ekranında **yuvarlak, animasyonlu gözleri** var. Normal hali `:3`
- Göz kırpar, etrafına bakar, merak edince başını yana eğer
- **Dokununca** utanır, üç kez dokununca sevinir, **basılı tutunca** kalp gözlü olur
- **Sallayınca** şaşırır, sert sallayınca başı döner
- Ekran nasıl tutulursa tutulsun yüzü **hep dik** durur (MPU6050)
- Uzun süre ilgilenilmezse önce uykulu olur, sonra uyur
- İçinde **6 mini oyun** var (aşağıda)
- 3.7V LiPo pille çalışır, USB-C ile şarj olur

**In English:** Pip is a keychain-sized robot built on an ESP32-C3 with a 0.96" OLED, an MPU6050 and a
touch sensor. It has animated eyes and moods, reacts to touch and shaking, keeps its face upright
whichever way it is held, and has 6 tilt/touch mini games with high scores saved in flash. Firmware is
PlatformIO + Arduino, integer-only math (the C3 has no FPU), around 28-30 fps.

## Kontroller

| Hareket | Ne olur |
|---------|---------|
| Dokun | Pip utanır (3 kez hızlı dokun → sevinir) |
| Basılı tut | Seviliyor, kalp gözler |
| 4 sn basılı tut | Oyun menüsü |
| Menüde sağa/sola eğ | Oyun seç |
| Menüde dokun | Oyna |
| 1.5 sn basılı tut | Geri dön |

## Oyunlar

Oyundan menüye dönmek için 1.5 sn basılı tut. Rekorlar kalıcı bellekte saklanır, pil bitse de silinmez.

| Oyun | Nasıl oynanır |
|------|---------------|
| Hop Hop | Pip koşar, kayaların üstünden atlamak için dokun (havadayken tekrar dokun → çift zıplama) |
| Kanat | Dokunarak kanat çırp, boşluklardan geç |
| Su | Küçük bir su simülasyonu: eğince su akar, dokununca sıçrar |
| Kurabiye | Eğerek Pip'i yürüt, kurabiyeleri topla, kalpler can verir, dikenli toplardan kaç |
| Duvar | Pip raket: eğerek hareket et, dokunup topu at, tüm tuğlaları kır |
| Refleks | Pip gözlerini kocaman açınca olabildiğince hızlı dokun |

USB'ye bağlıyken seri monitörden (115200) de kontrol edilebilir: `0`–`5` oyunu başlatır, `m` menüyü, `f` yüzü açar. Pip her saniye durum ve fps satırı yazar.

## Donanım

| Bileşen | Parça |
|---------|-------|
| Mikrodenetleyici | ESP32-C3 SuperMini |
| Ekran | 0.96" SSD1306 I2C OLED (128×64) |
| Hareket sensörü | MPU6050 (GY-521) |
| Dokunma sensörü | TTP223 |
| Güç | 3.7V 1000 mAh LiPo + TP4056 Type-C şarj modülü + slide switch |

| Bileşen | Pin | ESP32-C3 |
|---------|-----|----------|
| OLED | SDA / SCL | GPIO6 / GPIO7 (donanım I2C, 400 kHz) |
| MPU6050 | SDA / SCL | GPIO0 / GPIO1 (ayrı yazılımsal I2C hattı, adres 0x68) |
| MPU6050 | INT | GPIO3 (opsiyonel) |
| TTP223 | OUT | GPIO5 (INPUT_PULLDOWN) |
| Hepsi | VCC / GND | 3V3 / GND |
| TP4056 | OUT+ → switch → 5V, OUT− → GND | |

Pip, 12 satıra kesilmiş bir breadboard üzerinde jumper kablolarla kurulu, kablolar sıcak silikonla sabitlenmiş.

- Kesik breadboard'daki tam bağlantı tablosu: [KESIK_BREADBOARD_BAGLANTILARI.md](KESIK_BREADBOARD_BAGLANTILARI.md)
- Pin seçimlerinin nedenleri: [PIN_BAGLANTILARI.md](PIN_BAGLANTILARI.md) (ilk plan; MPU sonradan ayrı hatta alındı)
- Kabloları sabitleme: [SILIKON_REHBERI.md](SILIKON_REHBERI.md)
- Parça listesi: [PARCALAR.md](PARCALAR.md)

![Bağlantı şeması](docs/baglanti_semasi.png)

> **Dikkat:** USB takılıyken güç switch'i **kapalı** olsun. Pili TP4056'nın kendi USB-C girişinden şarj et.

## Yazılım

PlatformIO + Arduino framework. Kod `firmware/pip_eyes/` klasöründe.

- Yüz ifadeleri ve ruh hali sistemi, ivmeölçerle dik duran yüz (yön ayarı `main.cpp`'deki `SWAP_XY`, `FLIP_X`, `FLIP_Y` sabitleriyle)
- ESP32-C3'te FPU olmadığı için sıvı simülasyonu ve yüz döndürme tam sayı matematiğiyle yazıldı (~28–30 fps)
- MPU bağlantısı koparsa Pip onu birkaç saniyede bir yeniden arar
- Ekran ya da MPU bulunamazsa dahili LED (GPIO8) açılışta hata kodu yanıp söner

İlk yazılım planı: [docs/FIRMWARE_MIMARISI.md](docs/FIRMWARE_MIMARISI.md)

### Derle ve yükle

1. VS Code'a **PlatformIO IDE** eklentisini kur.
2. **File → Open Folder** ile `firmware/pip_eyes` klasörünü aç. Kütüphaneleri (`Adafruit SSD1306`, `Adafruit GFX`) PlatformIO kendisi indirir.
3. Kartı USB-C ile bağla (switch kapalı), alttaki mavi çubukta **→** ile yükle.
4. Yükleme bağlanamazsa: **BOOT**'u basılı tut, **RESET**'e bas ve bırak, BOOT'u bırak, tekrar yükle.

`platformio.ini`'deki `-DARDUINO_USB_MODE=1` ve `-DARDUINO_USB_CDC_ON_BOOT=1` bayrakları SuperMini'nin USB seri portu için gerekli.

## Klasör yapısı

```
.
├── README.md
├── PARCALAR.md                      parça listesi
├── PIN_BAGLANTILARI.md              pin seçimleri
├── KESIK_BREADBOARD_BAGLANTILARI.md son kablolama
├── SILIKON_REHBERI.md               kabloları sabitleme
├── docs/                            şema, yüz görselleri, ilk yazılım planı
└── firmware/pip_eyes/               Pip'in kodu (PlatformIO projesi)
```

## Yol haritası

- [x] Breadboard prototipi (OLED, MPU6050, TTP223)
- [x] Yuvarlak gözler, göz kırpma, ruh hali sistemi
- [x] Dokunma ve sallama tepkileri, hep dik duran yüz
- [x] 6 mini oyun + rekorlar
- [x] TP4056 + pil + switch
- [x] Kesik breadboard ile küçültme
- [ ] Kasa
- [ ] Titreşim motoru
- [ ] Deep sleep + hareketle uyanma
- [ ] BLE ile telefon bildirimleri
