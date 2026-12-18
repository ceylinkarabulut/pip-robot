# Pin Bağlantıları

Bu dosya her kablonun nereden nereye gideceğini gösterir. Şu anki kurulum breadboard + jumper kablo (perfboard denendi, vazgeçildi).

![Bağlantı şeması](docs/baglanti_semasi.png)

## Önce bilmen gerekenler: ESP32-C3 SuperMini pinleri

Kartın üzerinde dışarı çıkan pinler: **5V, GND, 3V3, GPIO0–GPIO10, GPIO20, GPIO21**.

Hepsi eşit değil. Pin seçerken şu kurallara dikkat ettim:

| Pin(ler) | Özellik | Bizim için anlamı |
|----------|---------|-------------------|
| GPIO0–GPIO5 | Derin uykudan (deep sleep) uyandırabilen tek pinler | Sallama (MPU6050 INT) ve dokunma (TTP223) bunlara bağlanmalı, yoksa robot uykudan uyanamaz |
| GPIO0–GPIO4 | Analog okuma (ADC) yapabilir | Pil gerilimi ölçümü buradan |
| GPIO2, GPIO8, GPIO9 | "Strapping" pinleri: kart açılırken bu pinlerin durumuna bakıp nasıl başlayacağına karar verir | Açılışta yanlış seviyede olurlarsa kart hiç başlamayabilir. Bunlara bir şey bağlamaktan kaçındım |
| GPIO8 | Kart üzerindeki mavi LED'e bağlı | Kullanmadım, LED'i durum ışığı olarak serbest bıraktım |
| GPIO9 | Kart üzerindeki BOOT düğmesine bağlı | Kullanmadım |
| GPIO20, GPIO21 | Seri port (RX/TX) | Boş bıraktım, hata ayıklamada işe yarayabilir |

> Not: İnternetteki birçok örnekte I2C için GPIO8/GPIO9 kullanılır (Arduino'nun varsayılanı bu). Çalışır ama LED'in I2C trafiğiyle titremesine ve BOOT düğmesine basınca ekranın donmasına yol açar. Ben GPIO6/GPIO7'yi seçtim. Kodda I2C'yi başlatırken bu iki pini **elle belirtmen** gerekecek, varsayılanı kullanma.

## Özet tablo

| Bileşen | Bileşen pini | ESP32-C3 pini | Not |
|---------|--------------|---------------|-----|
| **OLED (SSD1306)** | VCC | 3V3 | |
| | GND | GND | |
| | SDA | GPIO6 | I2C veri hattı (MPU6050 ile ortak) |
| | SCL | GPIO7 | I2C saat hattı (MPU6050 ile ortak) |
| **MPU6050 (GY-521)** | VCC | 3V3 | |
| | GND | GND | |
| | SDA | GPIO6 | OLED ile aynı hat |
| | SCL | GPIO7 | OLED ile aynı hat |
| | INT | GPIO3 | Hareket algılanınca sinyal verir, uykudan uyandırır |
| | AD0 | GND | Adresi `0x68` yapar (boş bırakırsan da genelde 0x68 olur) |
| | XDA, XCL | boş | Kullanılmıyor |
| **TTP223** | VCC | 3V3 | |
| | GND | GND | |
| | I/O (SIG) | GPIO4 | Dokununca HIGH olur, uykudan uyandırır |
| **Titreşim motoru devresi** | Transistör bazı (1 kΩ, yoksa 330 Ω üzerinden) | GPIO10 | Aşağıdaki şemaya bak |
| **Pil ölçümü (opsiyonel)** | Bölücü orta noktası | GPIO1 | Aşağıdaki şemaya bak |

## I2C hattı: neden iki modül aynı iki kabloyu paylaşıyor?

I2C bir "otobüs" (bus) gibidir: aynı iki kabloya (SDA + SCL) birden fazla cihaz bağlanabilir. Her cihazın kendine ait bir adresi vardır, ESP32 konuşmak istediği cihazı adresiyle çağırır.

- OLED adresi: `0x3C`
- MPU6050 adresi: `0x68`

Adresler farklı olduğu için çakışma yok. Breadboard'da SDA için bir sıra, SCL için bir sıra ayırıp üç bileşeni de o sıralara bağlaman yeterli.

Her iki modülün üzerinde zaten pull-up dirençleri var, ekstra direnç eklemene gerek yok.

## Titreşim motoru devresi

Motor ~60–90 mA çeker, ESP32 pini ise güvenle ~20 mA verebilir. Bu yüzden pin motoru direkt sürmez, **transistörü** açıp kapatır. Transistör de motoru açıp kapatır. Küçük bir akımla büyük bir akımı kontrol etmiş oluyoruz.

```
  3V3 ────────┬──────────────┐
              │              │
           [MOTOR]      ┌────┴────┐
           (+)  (−)     │ 1N4148  │  çizgili uç (katot) 3V3 tarafında
              │         └────┬────┘
              ├──────────────┘
              │
              C  (kollektör)
  GPIO10 ──[1 kΩ]── B  (baz)     2N2222
              E  (emiter)
              │
  GND ────────┘
```

Adım adım:

1. Motorun **(+)** kablosu (genelde kırmızı) → **3V3**
2. Motorun **(−)** kablosu (genelde mavi/siyah) → 2N2222'nin **kollektörü (C)**
3. 2N2222'nin **emiteri (E)** → **GND**
4. **GPIO10** → **1 kΩ direnç** → 2N2222'nin **bazı (B)**. Elinde 1 kΩ yoksa **330 Ω** kullan (10 kΩ fazla büyük, transistör tam açılmaz ve motor zayıf döner)
5. **1N4148 diyot** motorun iki ucuna ters paralel: **çizgili uç (katot) → 3V3**, diğer uç (anot) → motorun (−) ucu

**Diyot neden var?** Motor bir bobindir. Akımı aniden kesince bobin ters yönde bir gerilim sıçraması üretir ve bu transistörü bozabilir. Diyot bu sıçramaya kısa bir kaçış yolu açar.

**2N2222 bacakları:** Düz yüzü sana bakarken, bacaklar aşağıdayken soldan sağa genelde **E – B – C**. Ancak bazı üreticilerde farklı olabiliyor, aldığın parçanın datasheet'ine veya üzerindeki koda bakıp mutlaka kontrol et.

## Güç devresi

```
  LiPo (+) ──── TP4056 B+
  LiPo (−) ──── TP4056 B−

  TP4056 OUT+ ──── [SLIDE SWITCH] ──── ESP32-C3 "5V" pini
  TP4056 OUT− ─────────────────────── ESP32-C3 GND
```

- Pil doğrudan TP4056'nın **B+/B−** uçlarına gider. Asla ESP32'ye direkt bağlanmaz.
- Devrenin geri kalanı **OUT+/OUT−** uçlarından beslenir. TP4056'nın koruma devresi pil çok boşalınca gücü keser.
- OUT+ → slide switch → ESP32'nin **5V** pini. Kartın üzerindeki regülatör bunu 3.3V'a çevirir ve 3V3 pininden diğer bileşenlere dağıtır.
- Şarj için TP4056'nın **kendi Type-C girişi** kullanılır.

> ⚠️ **Önemli güvenlik notu:** Kodu yüklemek için ESP32'yi USB'ye takarken **slide switch'i kapalı tut**. Bazı SuperMini kartlarda USB ile 5V pini arasında koruma diyotu yok. Switch açıkken USB takarsan USB'nin 5V'u pile doğru geri beslenebilir.

**Breadboard aşamasında:** Pili hiç bağlama. Her şeyi sadece USB kablosuyla besle. Pil ve TP4056'yı en son, her şey çalıştıktan sonra ekle.

## Pil gerilimi ölçümü (opsiyonel, sonraya bırakılabilir)

Pilin ne kadar dolu olduğunu bilmek istersen (robot "yorgun" göz yapabilir), iki eşit dirençle bir gerilim bölücü kurulur:

```
  TP4056 OUT+ ──[100 kΩ]──┬──[100 kΩ]── GND
                          │
                        GPIO1
```

LiPo dolu iken 4.2V, boşken ~3.3V olur. Bölücü bunu yarıya indirir (2.1V–1.65V), böylece ESP32'nin ölçebileceği aralığa girer. Yüksek değerli direnç seçtim ki bu devre sürekli pil tüketmesin.

## Kablo renk önerisi (karışıklığı önler)

| Renk | Kullanım |
|------|----------|
| Kırmızı | 3V3 / güç |
| Siyah | GND |
| Mavi | SDA |
| Sarı | SCL |
| Yeşil | Sinyal (INT, touch, motor) |

## İlk breadboard kurulum sırası

Her adımda bir bileşen ekle ve test et. Hepsini birden bağlayıp çalışmazsa hatanın nerede olduğunu bulmak çok zorlaşır.

1. Sadece ESP32 + USB. Dahili LED'i yakıp söndür (kartın çalıştığını ve kod yükleyebildiğini görürsün).
2. OLED ekle. Ekrana yazı yaz.
3. MPU6050 ekle. Bir I2C tarayıcı ile iki adresi de (`0x3C` ve `0x68`) gördüğünü doğrula.
4. TTP223 ekle. Dokunmayı seri monitörde gör.
5. Motor devresini kur. Kısa bir titreşim ver.
6. En son: TP4056 + pil + switch.
