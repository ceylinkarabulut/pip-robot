// Pip - a shy & curious keychain robot
// ESP32-C3 SuperMini + SSD1306 128x64 OLED + MPU6050 + TTP223
//
// Wiring:
//   OLED  : VCC->3V3, GND->GND, SDA->GPIO6, SCL->GPIO7
//   MPU   : VCC->3V3, GND->GND, SDA->GPIO0, SCL->GPIO1 (separate from the OLED)
//   Touch : VCC->3V3, GND->GND, SIG->GPIO5
//
// Files:
//   main.cpp         sensors, touch, switching between face / menu / games, screen output
//   face.cpp         Pip's face, moods and behaviour
//   menu.cpp         game menu
//   game_*.cpp       one file per game
//
// Controls:
//   Face  : tap = shy, tap again = very shy (> <), 3 quick taps = happy,
//           hold = heart eyes (petting), keep holding 4 s = game menu
//   Menu  : tilt left/right to choose, tap to play, hold 1.5 s = back to Pip
//   Games : hold 1.5 s = back to menu

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <math.h>
#include "pip.h"
#include "games.h"

// ---------- Pins & addresses ----------
constexpr int SDA_PIN = 6;      // screen SDA
constexpr int SCL_PIN = 7;      // screen SCL
constexpr int MPU_SDA_PIN = 0;  // MPU6050 SDA (own wires, not shared with the screen)
constexpr int MPU_SCL_PIN = 1;  // MPU6050 SCL
constexpr int TOUCH_PIN = 5;
constexpr int LED_PIN = 8;  // onboard LED, active LOW
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint8_t MPU_ADDR = 0x68;

// ---------- Upright calibration ----------
// Hold Pip in its normal upright position:
//   face upside down          -> ANGLE_OFFSET_DEG = 180
//   face sideways             -> ANGLE_OFFSET_DEG = 90 or -90
//   face turns the wrong way  -> toggle FLIP_X
// The same settings are used for tilt controls in the games.
// Measured 2026-12-18 with the MPU taped flat on the back of the screen:
//   upright  a = -0.97  0.12  0.22  (gravity on -X)
//   right    a = -0.50 -0.85  0.13  (gravity moves to -Y)
//   flat     a =  0.15  0.15  1.01  (screen up = +Z)
// so screen x = -ay, screen y = -ax.
constexpr bool  ENABLE_UPRIGHT   = true;   // true = face rotates to stay upright
constexpr bool  SWAP_XY          = true;
constexpr bool  FLIP_X           = true;
constexpr bool  FLIP_Y           = true;
constexpr float ANGLE_OFFSET_DEG = 0.0f;

// ---------- Screen bus speed ----------
constexpr uint32_t OLED_I2C_HZ = 400000;

// ---------- Hold times ----------
constexpr uint32_t MENU_HOLD_MS = 4000;   // face -> menu
constexpr uint32_t EXIT_HOLD_MS = 1500;   // game -> menu
constexpr uint32_t HINT_AFTER_MS = 2000;  // show the progress bar on the face after this

// ---------- Globals shared through pip.h ----------
// The Adafruit driver always talks to the screen at 400 kHz, which is too fast
// for long jumper wires. This small subclass lets us pick a slower speed.
class PipDisplay : public Adafruit_SSD1306 {
 public:
  using Adafruit_SSD1306::Adafruit_SSD1306;
  void setI2CSpeed(uint32_t hz) { wireClk = hz; restoreClk = hz; }
};
PipDisplay display(W, H, &Wire, -1);
GFXcanvas1 canvas(W, H);
Preferences prefs;

uint32_t now = 0;
Input in = {};
bool mpuOk = false;
float uprightSpin = 0;

// ---------- Local state ----------
enum AppMode { MODE_FACE, MODE_MENU, MODE_GAME };
static AppMode mode = MODE_FACE;
static int currentGame = 0;

static uint32_t lastFrame = 0;
static bool touchPrev = false;
static bool touchLocked = false;  // ignore the finger until it is lifted
static uint32_t touchStart = 0;

static float ax = 0, ay = 1, az = 0;
static float gxF = 0, gyF = 1;     // filtered gravity on the screen
static float uprightAngle = 0;
static float faceScale = 1;

// =====================================================================
// Helpers (declared in pip.h)
// =====================================================================
float approach(float c, float t, float speed, float dt) {
  return c + (t - c) * (1.0f - expf(-speed * dt));
}

float frand(float a, float b) {
  return a + (b - a) * (random(10001) / 10000.0f);
}

void drawCentered(const char* text, int y, uint8_t size) {
  int16_t x1, y1;
  uint16_t w, h;
  canvas.setTextSize(size);
  canvas.setTextColor(1);
  canvas.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((W - (int)w) / 2, y);
  canvas.print(text);
}

// A tiny Pip used inside the games: white rounded body with black eyes
void drawMiniPip(int cx, int cy, int w, int h, MiniPipExpr expr, float lookX) {
  int r = (w < h ? w : h) / 3;
  canvas.fillRoundRect(cx - w / 2, cy - h / 2, w, h, r, 1);

  int er = w / 12; if (er < 1) er = 1;       // round eye radius
  int s = w / 8; if (s < 2) s = 2;           // size of ^ and > < marks
  int thick = (w >= 24) ? 2 : 1;
  int ey = cy - h / 10;

  for (int side = -1; side <= 1; side += 2) {
    int ex = cx + side * (int)(w * 0.22f) + (int)(lookX * w * 0.08f);
    switch (expr) {
      case MP_OPEN:  // plain round eyes
        canvas.fillCircle(ex, ey, er, 0);
        break;
      case MP_WIDE:
        canvas.fillCircle(ex, ey, er + 1, 0);
        break;
      case MP_BLINK:
        for (int k = 0; k < thick; k++) canvas.drawFastHLine(ex - s, ey + k, s * 2 + 1, 0);
        break;
      case MP_HAPPY:
        for (int k = 0; k < thick; k++) {
          canvas.drawLine(ex - s, ey + s / 2 + k, ex, ey - s / 2 + k, 0);
          canvas.drawLine(ex, ey - s / 2 + k, ex + s, ey + s / 2 + k, 0);
        }
        break;
      case MP_OUCH: {  // > <  (points inward)
        int dir = -side;
        for (int k = 0; k < thick; k++) {
          canvas.drawLine(ex - dir * s + k * dir, ey - s, ex + dir * s / 2 + k * dir, ey, 0);
          canvas.drawLine(ex + dir * s / 2 + k * dir, ey, ex - dir * s + k * dir, ey + s, 0);
        }
        break;
      }
    }
  }

  // :3 mouth on the bigger Pips
  if (h >= 20 && (expr == MP_OPEN || expr == MP_BLINK)) {
    int my = cy + h / 5;
    for (int i = -2; i <= 2; i += 2) canvas.drawPixel(cx + i, my, 0);
    canvas.drawPixel(cx - 1, my + 1, 0);
    canvas.drawPixel(cx + 1, my + 1, 0);
  }
}

void drawSmallHeart(int cx, int cy) {
  canvas.fillCircle(cx - 1, cy - 1, 1, 1);
  canvas.fillCircle(cx + 2, cy - 1, 1, 1);
  canvas.fillTriangle(cx - 2, cy, cx + 3, cy, cx, cy + 3, 1);
}

uint16_t loadBest(const char* key, uint16_t fallback) {
  return prefs.getUShort(key, fallback);
}

void saveBest(const char* key, uint16_t value) {
  prefs.putUShort(key, value);
}

// =====================================================================
// Mode switching
// =====================================================================
static void lockTouch() { touchLocked = touchPrev; }

void goToFace() {
  mode = MODE_FACE;
  lockTouch();
  faceEnter(true);
}

void goToMenu() {
  mode = MODE_MENU;
  lockTouch();
  menuEnter();
}

void startGame(int index) {
  mode = MODE_GAME;
  currentGame = index;
  lockTouch();
  GAMES[index].start();
}

// =====================================================================
// Sensors
// =====================================================================
// The MPU6050 has its own two wires (MPU_SDA_PIN / MPU_SCL_PIN), separate
// from the screen, so it can never block the screen's I2C line.
// The ESP32-C3 has only one hardware I2C, so the MPU uses a small
// software I2C (about 100 kHz) on these two pins.
// Pins and address are found at start-up: SDA/SCL may be swapped and the
// address may be 0x68 or 0x69 (AD0 pin), so all four combinations are tried.
static int mSda = MPU_SDA_PIN;
static int mScl = MPU_SCL_PIN;
static uint8_t mAddr = MPU_ADDR;

namespace mpubus {
inline void dly() { delayMicroseconds(5); }
inline void sdaLow() { pinMode(mSda, OUTPUT); digitalWrite(mSda, LOW); }
inline void sdaHigh() { pinMode(mSda, INPUT_PULLUP); }
inline void sclLow() { pinMode(mScl, OUTPUT); digitalWrite(mScl, LOW); }
inline void sclHigh() { pinMode(mScl, INPUT_PULLUP); }

void start() { sdaHigh(); sclHigh(); dly(); sdaLow(); dly(); sclLow(); dly(); }
void stop() { sdaLow(); dly(); sclHigh(); dly(); sdaHigh(); dly(); }

void begin() {
  sdaHigh();
  sclHigh();
  dly();
  // If the MPU was left halfway through a transfer, clock it free
  for (int i = 0; i < 9 && digitalRead(mSda) == LOW; i++) {
    sclLow(); dly(); sclHigh(); dly();
  }
  stop();
}

bool writeByte(uint8_t b) {
  for (int i = 7; i >= 0; i--) {
    if (b & (1 << i)) sdaHigh(); else sdaLow();
    dly(); sclHigh(); dly(); sclLow();
  }
  sdaHigh(); dly(); sclHigh(); dly();
  bool ack = digitalRead(mSda) == LOW;
  sclLow(); dly();
  return ack;
}

uint8_t readByte(bool more) {
  uint8_t b = 0;
  sdaHigh();
  for (int i = 0; i < 8; i++) {
    dly(); sclHigh(); dly();
    b = (b << 1) | (digitalRead(mSda) == HIGH ? 1 : 0);
    sclLow();
  }
  if (more) sdaLow(); else sdaHigh();  // ACK if more bytes follow
  dly(); sclHigh(); dly(); sclLow(); sdaHigh(); dly();
  return b;
}

bool writeReg(uint8_t reg, uint8_t val) {
  start();
  bool ok = writeByte(mAddr << 1) && writeByte(reg) && writeByte(val);
  stop();
  return ok;
}

bool readRegs(uint8_t reg, uint8_t *buf, int n) {
  start();
  if (!writeByte(mAddr << 1) || !writeByte(reg)) { stop(); return false; }
  start();  // repeated start
  if (!writeByte((mAddr << 1) | 1)) { stop(); return false; }
  for (int i = 0; i < n; i++) buf[i] = readByte(i < n - 1);
  stop();
  return true;
}
}  // namespace mpubus

// The MPU may also sit on the screen's bus (GPIO6/7). Check there first.
static bool mpuOnWire = false;

static bool wireWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(mAddr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool wireReadRegs(uint8_t reg, uint8_t *buf, int n) {
  Wire.beginTransmission(mAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)mAddr, n) != n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

static bool initMPU() {
  const uint8_t addrs[] = {0x68, 0x69};
  for (uint8_t a : addrs) {  // on the shared screen bus?
    mAddr = a;
    if (wireWriteReg(0x6B, 0x00)) {
      mpuOnWire = true;
      wireWriteReg(0x1C, 0x10);
      return true;
    }
  }
  const int pins[2][2] = {{MPU_SDA_PIN, MPU_SCL_PIN}, {MPU_SCL_PIN, MPU_SDA_PIN}};
  for (auto &p : pins) {
    mSda = p[0]; mScl = p[1];
    for (uint8_t a : addrs) {
      mAddr = a;
      mpubus::begin();
      uint8_t who = 0;
      if (mpubus::writeReg(0x6B, 0x00) && mpubus::readRegs(0x75, &who, 1) &&
          who != 0x00 && who != 0xFF) {  // wake up + WHO_AM_I must look real
        mpubus::writeReg(0x1C, 0x10);  // ACCEL_CONFIG: +-8g
        return true;
      }
    }
  }
  mSda = MPU_SDA_PIN; mScl = MPU_SCL_PIN; mAddr = MPU_ADDR;
  return false;
}
static uint8_t mpuFails = 0;
static void readMPU() {
  uint8_t b[6];
  bool ok = mpuOnWire ? wireReadRegs(0x3B, b, 6) : mpubus::readRegs(0x3B, b, 6);
  if (!ok) {  // MPU stopped answering (loose wire): look for it again
    if (++mpuFails > 20) { mpuOk = false; mpuOnWire = false; mpuFails = 0; }
    return;
  }
  mpuFails = 0;
  {
    int16_t rx = (b[0] << 8) | b[1];
    int16_t ry = (b[2] << 8) | b[3];
    int16_t rz = (b[4] << 8) | b[5];
    ax = rx / 4096.0f;  // 4096 per g at +-8g
    ay = ry / 4096.0f;
    az = rz / 4096.0f;
  }
}

static void readInput(float dt) {
  // ----- touch -----
  bool raw = digitalRead(TOUCH_PIN) == HIGH;
  bool tap = raw && !touchPrev;
  bool release = !raw && touchPrev;
  if (tap) touchStart = now;
  touchPrev = raw;

  if (touchLocked) {
    if (!raw) touchLocked = false;
    in.touch = false; in.tap = false; in.release = false; in.holdMs = 0;
  } else {
    in.touch = raw;
    in.tap = tap;
    in.release = release;
    in.holdMs = raw ? now - touchStart : 0;
  }

  // ----- motion -----
  // The MPU used to be searched only once at boot: a bad contact at that
  // moment meant no motion until the next reset. Now it is retried every 2 s.
  static uint32_t lastMpuTry = 0;
  if (!mpuOk && now - lastMpuTry > 2000) {
    lastMpuTry = now;
    mpuOk = initMPU();
  }
  if (!mpuOk) {
    in.tiltX = 0; in.tiltY = 1; in.tiltZ = 0; in.jolt = 0;
    uprightSpin = 0;
    return;
  }
  readMPU();

  float sx = SWAP_XY ? ay : ax;
  float sy = SWAP_XY ? ax : ay;
  if (FLIP_X) sx = -sx;
  if (FLIP_Y) sy = -sy;
  float off = ANGLE_OFFSET_DEG * DEG_TO_RAD;
  float c = cosf(off), s = sinf(off);
  float gx = c * sx - s * sy;
  float gy = s * sx + c * sy;

  in.tiltX = gx;
  in.tiltY = gy;
  in.tiltZ = az;
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  in.jolt = fabsf(mag - 1.0f);

  // ----- upright angle -----
  float inPlane = sqrtf(gx * gx + gy * gy);
  if (inPlane > 0.45f && in.jolt < 0.3f) {  // ignore when lying flat or shaken
    float k = 1.0f - expf(-6.0f * dt);
    gxF += (gx / inPlane - gxF) * k;
    gyF += (gy / inPlane - gyF) * k;
  }
  float newAngle = atan2f(-gxF, gyF);
  float dA = newAngle - uprightAngle;
  if (dA > PI) dA -= 2 * PI;
  if (dA < -PI) dA += 2 * PI;
  uprightSpin = (dt > 0) ? dA / dt : 0;
  uprightAngle = newAngle;

  // shrink the face so it still fits when rotated
  float ca = fabsf(cosf(uprightAngle)), sa = fabsf(sinf(uprightAngle));
  const float hw = 50.0f, hh = 28.0f;  // half size of the face
  float fit = fminf(62.0f / (hw * ca + hh * sa), 31.0f / (hw * sa + hh * ca));
  faceScale = fminf(1.0f, fit);
}

// =====================================================================
// Screen output
// =====================================================================
static bool slowBlit = false;
// Copy the canvas to the display, rotated and scaled around the centre
static void blit(bool rotate) {
  display.clearDisplay();

  if (!rotate || !ENABLE_UPRIGHT || !mpuOk ||
      (fabsf(uprightAngle) < 0.03f && faceScale > 0.995f)) {
    if (slowBlit) {  // old way, kept only to compare speed (serial 'o')
      display.drawBitmap(0, 0, canvas.getBuffer(), W, H, SSD1306_WHITE);
      return;
    }
    // Straight copy: canvas rows (8 pixels per byte, left to right) to the
    // screen's pages (8 pixels per byte, top to bottom). Much faster than
    // drawBitmap, which sets every pixel one by one.
    const uint8_t* src = canvas.getBuffer();
    uint8_t* dst = display.getBuffer();
    for (int page = 0; page < H / 8; page++) {
      const uint8_t* rows = src + page * 8 * (W / 8);
      for (int xb = 0; xb < W / 8; xb++) {
        uint8_t r[8];
        for (int k = 0; k < 8; k++) r[k] = rows[k * (W / 8) + xb];
        uint8_t* d = dst + page * W + xb * 8;
        for (int bit = 0; bit < 8; bit++) {
          uint8_t m = 0x80 >> bit, v = 0;
          for (int k = 0; k < 8; k++) if (r[k] & m) v |= 1 << k;
          d[bit] = v;
        }
      }
    }
    return;
  }

  const uint8_t* src = canvas.getBuffer();
  uint8_t* dst = display.getBuffer();
  float c = cosf(uprightAngle) / faceScale;
  float s = sinf(uprightAngle) / faceScale;

  // Whole-number maths (x65536): the C3 has no float hardware
  const int32_t ci = (int32_t)(c * 65536), si = (int32_t)(s * 65536);
  for (int y = 0; y < H; y++) {
    float dy = y - 31.5f;
    int32_t sx = (int32_t)((-63.5f * c + dy * s + 63.5f) * 65536);
    int32_t sy = (int32_t)(( 63.5f * s + dy * c + 31.5f) * 65536);
    for (int x = 0; x < W; x++) {
      int ix = sx >> 16;  // floor, also for negative values
      int iy = sy >> 16;
      if ((unsigned)ix < (unsigned)W && (unsigned)iy < (unsigned)H &&
          (src[iy * (W / 8) + (ix >> 3)] & (0x80 >> (ix & 7)))) {
        dst[x + (y >> 3) * W] |= (1 << (y & 7));
      }
      sx += ci;
      sy -= si;
    }
  }
}

// Little bar that fills up while the finger is held (so you know something will happen)
static void drawHoldBar(uint32_t elapsed, uint32_t total, int y) {
  int w = (int)(60.0f * elapsed / total);
  if (w > 60) w = 60;
  canvas.drawRoundRect(33, y, 62, 4, 2, 1);
  canvas.fillRect(34, y + 1, w, 2, 1);
}

// =====================================================================
// Setup & loop
// =====================================================================
// If a chip was left halfway through a transfer (holding SDA low),
// clock it free and send a STOP so the bus starts clean.
static void recoverI2CBus() {
  pinMode(SDA_PIN, INPUT_PULLUP);
  pinMode(SCL_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(SCL_PIN, HIGH); delayMicroseconds(10);
  for (int i = 0; i < 9 && digitalRead(SDA_PIN) == LOW; i++) {
    digitalWrite(SCL_PIN, LOW); delayMicroseconds(10);
    digitalWrite(SCL_PIN, HIGH); delayMicroseconds(10);
  }
  pinMode(SDA_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(SDA_PIN, LOW); delayMicroseconds(10);
  digitalWrite(SCL_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(SDA_PIN, HIGH); delayMicroseconds(10);
  pinMode(SDA_PIN, INPUT); pinMode(SCL_PIN, INPUT);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never block when no PC is listening
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // LED off
  // Pull-down: if the touch signal wire is loose, the pin reads "not touched"
  // instead of floating HIGH (which looked like a 4 s hold and opened the menu).
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);

  recoverI2CBus();
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  // Most screens sit at 0x3C, some at 0x3D
  uint8_t oledAddr = OLED_ADDR;
  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() != 0) {
    Wire.beginTransmission(0x3D);
    if (Wire.endTransmission() == 0) {
      oledAddr = 0x3D;
    } else {
      // Screen does not answer at all: check its wires. Fast LED blink.
      while (true) {
        digitalWrite(LED_PIN, LOW);  delay(100);
        digitalWrite(LED_PIN, HIGH); delay(100);
      }
    }
  }

  // The screen now has its own two wires (the MPU is on GPIO0/1), so it can
  // run faster than the old 100 kHz. Set OLED_I2C_HZ back to 100000 if the
  // screen ever shows garbage.
  const uint32_t busHz = OLED_I2C_HZ;
  Wire.setClock(busHz);
  display.setI2CSpeed(busHz);

  if (!display.begin(SSD1306_SWITCHCAPVCC, oledAddr)) {
    while (true) {  // OLED not found: fast LED blink
      digitalWrite(LED_PIN, LOW);  delay(100);
      digitalWrite(LED_PIN, HIGH); delay(100);
    }
  }
  display.clearDisplay();
  display.display();

  canvas.setTextWrap(false);
  canvas.cp437(true);

  mpuOk = initMPU();
  if (!mpuOk) {  // MPU missing: 3 slow blinks, then continue without motion
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, LOW);  delay(300);
      digitalWrite(LED_PIN, HIGH); delay(300);
    }
  }

  prefs.begin("pip", false);
  randomSeed(esp_random());

  now = millis();
  lastFrame = now;
  mode = MODE_FACE;
  faceEnter(false);
}

void loop() {
  now = millis();
  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  lastFrame = now;

  // Test commands over USB serial: 0..5 = start that game, m = menu, f = face
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch >= '0' && ch < '0' + GAME_COUNT) startGame(ch - '0');
    else if (ch == 'm') goToMenu();
    else if (ch == 'f') goToFace();
    else if (ch == 'o') slowBlit = !slowBlit;
    else if (ch == 'k' || ch == 'K') {  // k = 100 kHz, K = 400 kHz (speed test)
      uint32_t hz = ch == 'k' ? 100000 : 400000;
      Wire.setClock(hz);
      display.setI2CSpeed(hz);
      Serial.printf("screen bus %lu Hz\n", hz);
    }
  }

  // Frame timing, printed once a second
  static uint32_t frames = 0, usWork = 0, usBlit = 0, usShow = 0;
  uint32_t t0 = micros();

  readInput(dt);
  canvas.fillScreen(0);

  static uint32_t lastLog = 0;  // debug line once a second on USB serial
  if (now - lastLog >= 1000) {
    float n = frames ? (float)frames : 1.0f;
    Serial.printf("t=%lus mode=%d fps=%.1f work=%.1fms blit=%.1fms show=%.1fms | touch=%d mpu=%d a=%.2f %.2f %.2f tilt=%.2f %.2f\n",
                  now / 1000, (int)mode + (mode == MODE_GAME ? currentGame * 10 : 0),
                  frames * 1000.0f / (now - lastLog), usWork / n / 1000, usBlit / n / 1000, usShow / n / 1000,
                  digitalRead(TOUCH_PIN), mpuOk, ax, ay, az, in.tiltX, in.tiltY);
    lastLog = now;
    frames = usWork = usBlit = usShow = 0;
  }

  switch (mode) {
    case MODE_FACE:
      faceUpdate(dt);
      if (in.holdMs > MENU_HOLD_MS) goToMenu();
      else if (in.holdMs > HINT_AFTER_MS)
        drawHoldBar(in.holdMs - HINT_AFTER_MS, MENU_HOLD_MS - HINT_AFTER_MS, 59);
      break;

    case MODE_MENU:
      menuUpdate(dt);
      break;

    case MODE_GAME:
      GAMES[currentGame].update(dt);
      if (in.holdMs > EXIT_HOLD_MS) goToMenu();
      else if (in.holdMs > 400) drawHoldBar(in.holdMs - 400, EXIT_HOLD_MS - 400, 0);
      break;
  }

  uint32_t t1 = micros();
  blit(mode == MODE_FACE);
  uint32_t t2 = micros();
  display.display();
  uint32_t t3 = micros();
  usWork += t1 - t0; usBlit += t2 - t1; usShow += t3 - t2; frames++;
}
