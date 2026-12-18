# Pip

Pip is a shy and curious little keychain robot. It has two OLED eyes, it notices when you tilt or shake it, it gets shy when you touch it, and it hides a handful of tiny games.

## Hardware

| Part | Notes |
|------|-------|
| ESP32-C3 SuperMini | the brain (PlatformIO board: `esp32-c3-devkitm-1`) |
| SSD1306 OLED, 128x64, I2C | Pip's face |
| MPU6050 | accelerometer and gyro, for tilt and shake |
| TTP223 touch sensor | the "pet me" button |
| LiPo battery + TP4056 charger | battery power |

### Wiring

| Part | Pin | ESP32-C3 |
|------|-----|----------|
| OLED | VCC / GND | 3V3 / GND |
| OLED | SDA / SCL | GPIO6 / GPIO7 |
| MPU6050 | VCC / GND | 3V3 / GND |
| MPU6050 | SDA / SCL | GPIO0 / GPIO1 (its own bus, not shared with the OLED) |
| TTP223 | VCC / GND | 3V3 / GND |
| TTP223 | SIG | GPIO5 |

The onboard LED (GPIO8) blinks a code at boot if the screen or the MPU is not found.

## How to play with Pip

**Face**
- tap: shy
- tap again: very shy `> <`
- 3 quick taps: happy
- hold: heart eyes (petting)
- keep holding for 4 s: game menu

The face turns to stay upright however you hold Pip.

**Menu:** tilt left or right to choose, tap to play, hold 1.5 s to go back to Pip.

**Games:** hold 1.5 s to go back to the menu. Best scores are saved in flash and survive power off.

| Game | How it works |
|------|--------------|
| Hop Hop | Pip runs, tap to jump over rocks (tap again in the air for a double jump) |
| Kanat | tap to flap, fly Pip through the gaps |
| Su | a small water simulation: tilt and the water flows, tap to splash |
| Kurabiye | tilt to move Pip, catch cookies, hearts give a life, avoid the spiky balls |
| Duvar | Pip is the paddle: tilt to move, tap to launch, break all the bricks |
| Refleks | wait until Pip opens its eyes wide, then tap as fast as you can |

## Building

The firmware is a [PlatformIO](https://platformio.org/) project in `firmware/pip_eyes`.

```
cd firmware/pip_eyes
pio run -t upload
pio device monitor
```

If the MPU is mounted differently, the upright calibration constants at the top of `src/main.cpp` (`SWAP_XY`, `FLIP_X`, `FLIP_Y`, `ANGLE_OFFSET_DEG`) say how to adjust them.

## Code layout

| File | What it does |
|------|--------------|
| `main.cpp` | sensors, touch, switching between face / menu / games, screen output |
| `face.cpp` | Pip's face, moods and behaviour |
| `menu.cpp` | game menu |
| `game_*.cpp` | one file per game |
| `pip.h`, `games.h` | shared declarations |
