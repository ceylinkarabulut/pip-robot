# Kesik breadboard bağlantıları (çalışan son hal, 2026-12-17)

12 satırlık kesik breadboard. ESP32-C3 SuperMini: c ve g sütunu, satır 1–8, USB-C yukarı.

| ESP32 pini | Satır/taraf |
|---|---|
| 5V | g1 (sağ 1) |
| GND | g2 (sağ 2) |
| 3V3 | g3 (sağ 3) |
| GPIO4 / 3 / 2 / 1 / 0 | g4 / g5 / g6 / g7 / g8 |
| GPIO5 / 6 / 7 / 8 / 9 / 10 / 20 / 21 | c1 … c8 (sol) |

Aynı satırın a–e (sol) ya da f–j (sağ) delikleri birbirine bağlı.

## Kablolar

| Modül | Pin | Delik | ESP32 |
|---|---|---|---|
| OLED | SDA | a2 (b2) | GPIO6 |
| OLED | SCL | a3 (b3) | GPIO7 |
| OLED | VCC | h3 | 3V3 |
| OLED | GND | h2 | GND |
| MPU6050 | VCC | i3 | 3V3 |
| MPU6050 | GND | i2 | GND |
| MPU6050 | SCL | h7 | GPIO1 |
| MPU6050 | SDA | h8 | GPIO0 |
| MPU6050 | INT | h5 (opsiyonel) | GPIO3 |
| TTP223 | OUT (I/O) | a1 | GPIO5 |
| TTP223 | VCC | j3 | 3V3 |
| TTP223 | GND | g11 | GND (köprü üzerinden) |
| Köprü | — | j2 → f11 | sağ 11. satır = GND |
| TP4056 | OUT+ | switch yan bacağına lehimli | — |
| Switch | orta bacak (lehimli kablo) | h1 | 5V |
| TP4056 | OUT− | h11 | GND |

USB takılıyken switch KAPALI.
