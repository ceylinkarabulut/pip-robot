# Parça Listesi

Tüm parçalar satın alındı. Toplam: **2.096,59 TL**

## Elektronik bileşenler

| # | Parça | Görevi | Nereden | Not |
|---|-------|--------|---------|-----|
| 1 | ESP32-C3 SuperMini | Beyin (mikrodenetleyici). WiFi + BLE, RISC-V çekirdek | Robotistan | USB-C ile programlanır, dahili mavi LED GPIO8'de |
| 2 | 0.96" OLED ekran (SSD1306, I2C) | Gözlerin çizildiği ekran, 128x64 piksel | Robotistan | I2C adresi genelde `0x3C` |
| 3 | MPU6050 (GY-521 modülü) | İvmeölçer + jiroskop: sallanma, eğilme, hareket algılama | Trendyol | I2C adresi `0x68` (AD0 = GND iken) |
| 4 | TTP223 dokunmatik sensör | Dokunulduğunu algılar, tek dijital çıkış verir | Robotistan | Varsayılan: dokununca çıkış HIGH |
| 5 | Mini / coin titreşim motoru | Haptik geri bildirim (titreme) | Robotistan | ~60–90 mA çeker, pinden direkt sürülemez |
| 6 | 2N2222 NPN transistör | Motoru açıp kapatan elektronik anahtar | Robotistan | |
| 7 | 1N4148 diyot | Flyback (geri tepme) koruması, motor kapanınca oluşan gerilim sıçramasını yutar | Robotistan | Yönü önemli, çizgili uç = katot |
| 8 | Direnç paketi | Transistör baz direnci (1 kΩ), pil ölçümü bölücüsü (2× 100 kΩ) | Robotistan | |
| 9 | TP4056 Type-C şarj/koruma modülü | LiPo pili güvenli şarj eder, aşırı deşarja karşı korur | Robotistan | Korumalı versiyonda B+/B- ve OUT+/OUT- ayrı |
| 10 | 3.7V LiPo pil | Güç kaynağı | Robotistan | Kısa devreye karşı çok dikkatli ol |
| 11 | Slide switch | Ana güç anahtarı | Robotistan | |

## Prototip ve montaj malzemeleri

| # | Parça | Görevi | Nereden |
|---|-------|--------|---------|
| 12 | Breadboard | Lehimsiz ilk prototip | Robotistan |
| 13 | Jumper kablolar | Breadboard bağlantıları | Robotistan |
| 14 | 6×13 cm delikli bakır pertinaks (tek yüzlü) | Kalıcı lehimli montaj | Robotistan |
| 15 | Lehim seti (SolinpaTech) | Havya + aksesuarlar | Trendyol |
| 16 | Kurtel Sn60/Pb40 tel lehim | Yedek lehim | Robotistan |

## Siparişler

| Mağaza | Sipariş no | Tutar |
|--------|-----------|-------|
| Trendyol | #11771445029 | 595,22 TL |
| Robotistan | #TS01111355126 | 1.501,37 TL |
| **Toplam** | | **2.096,59 TL** |

## İleride gerekebilecekler (henüz alınmadı)

- Pil gerilimini ölçmek istersen: 2 adet 100 kΩ direnç (paketten çıkabilir)
- Kasa: 3D baskı veya küçük bir plastik kutu
- İnce, esnek silikon kablo (kalıcı montajda jumper yerine)
