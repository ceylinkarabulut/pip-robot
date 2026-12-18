// Pip's face: moods, eyes, mouth and little behaviours
#include "pip.h"
#include <math.h>

// ---------- Moods ----------
enum Mood { IDLE, SHY, EMBARRASSED, HAPPY, LOVE, SURPRISED, DIZZY, SLEEPY, ASLEEP };
enum Mouth { M_CAT, M_SMILE, M_O, M_WAVY, M_OPEN, M_W, M_FLAT, M_TINY_O, M_YAWN };

constexpr uint32_t SLEEPY_AFTER_MS = 40000;
constexpr uint32_t ASLEEP_AFTER_MS = 80000;
constexpr uint32_t PET_MS = 1200;  // hold this long = petting

static Mood mood = IDLE;
static Mood nextMood = IDLE;
static uint32_t moodStart = 0;
static uint32_t moodUntil = 0;  // 0 = no timeout
static uint32_t lastActivity = 0;

// ---------- Face parameters (current values ease toward targets) ----------
struct FaceParams {
  float gazeX, gazeY;          // -1..1
  float eyeW, eyeH;            // base eye size in pixels
  float leftScale, rightScale; // curious head tilt
  float lid;                   // 0 = open, 1 = top lid fully down
  float smile;                 // 0..1, happy ◠ shape
};

static FaceParams cur = {0, 0, 32, 32, 1, 1, 0, 0};
static FaceParams tgt = cur;
static float gazeSpeed = 15.0f;
static float shapeSpeed = 10.0f;
static float faceOffsetX = 0.0f;
static float faceOffsetY = 0.0f;
static float spinLook = 0.0f;  // eyes lag behind when Pip is turned
static Mouth mouth = M_CAT;
static int shyDir = 1;

// ---------- Input reactions ----------
static float shakeEnergy = 0;
static bool petting = false;
static uint32_t lastTapAt = 0;
static uint8_t tapCount = 0;

// ---------- Blink ----------
static uint32_t nextBlinkAt = 2000;
static uint32_t blinkStart = 0;
static uint16_t blinkDur = 0;
static bool doubleBlinkPending = false;

// ---------- Idle look-around ----------
static uint32_t nextLookAt = 0;
static uint32_t lookStart = 0;
static float lookGX = 0, lookGY = 0;
static int curiousTilt = 0;
static bool shyGlancePending = false;
static uint32_t glanceShyUntil = 0;
static uint32_t hopStart = 0;
static bool hopping = false;

// =====================================================================
static void setMood(Mood m, uint32_t durationMs = 0, Mood after = IDLE) {
  mood = m;
  moodStart = now;
  moodUntil = durationMs ? now + durationMs : 0;
  nextMood = after;
  if (m == SHY) shyDir = random(2) ? 1 : -1;
  if (m == IDLE) nextLookAt = now;
}

static uint32_t moodTime() { return now - moodStart; }

void faceEnter(bool happy) {
  lastActivity = now;
  petting = false;
  shakeEnergy = 0;
  if (happy) setMood(HAPPY, 1500, IDLE);
  else setMood(IDLE);
}

// =====================================================================
// Reactions
// =====================================================================
static void handleMotion(float dt) {
  if (!mpuOk) return;
  float jolt = in.jolt;

  if (jolt > 0.35f) {
    lastActivity = now;
    if (mood == ASLEEP) { setMood(SURPRISED, 700, SHY); return; }
    if (mood == SLEEPY) setMood(IDLE);
  }
  if (fabsf(uprightSpin) > 1.0f) lastActivity = now;

  shakeEnergy += (jolt > 0.5f ? jolt : 0.0f) * dt;
  shakeEnergy *= expf(-1.5f * dt);

  if (shakeEnergy > 0.6f && mood != DIZZY) {
    setMood(DIZZY, 2500, IDLE);
  } else if (jolt > 1.3f && mood != DIZZY && mood != SURPRISED) {
    setMood(SURPRISED, 900, IDLE);
  }

  // eyes lag behind a little when Pip is turned
  float s = -uprightSpin * 0.25f;
  if (s > 0.8f) s = 0.8f;
  if (s < -0.8f) s = -0.8f;
  spinLook = approach(spinLook, s, 6, dt);
}

static void onTap() {
  lastActivity = now;
  tapCount = (now - lastTapAt < 700) ? tapCount + 1 : 1;
  lastTapAt = now;

  if (mood == SLEEPY || mood == ASLEEP) { setMood(SURPRISED, 700, SHY); return; }
  if (tapCount >= 3) { setMood(HAPPY, 2500, IDLE); return; }
  if (mood == SHY || mood == EMBARRASSED) { setMood(EMBARRASSED, 1300, SHY); return; }
  if (mood != HAPPY && mood != LOVE) setMood(SHY, 3200, IDLE);
}

static void handleTouch() {
  if (in.tap) onTap();
  if (in.touch) lastActivity = now;

  if (in.touch && in.holdMs > PET_MS && !petting) {  // being petted
    petting = true;
    setMood(LOVE);
  }
  if (!in.touch && petting) {
    petting = false;
    setMood(HAPPY, 1500, IDLE);
  }
}

static void updateMoodTimers() {
  if (moodUntil && now >= moodUntil) {
    Mood n = nextMood;
    if (n == SHY) setMood(SHY, 3200, IDLE);
    else setMood(n);
  }
  uint32_t idleFor = now - lastActivity;
  if (mood == IDLE && idleFor > SLEEPY_AFTER_MS) setMood(SLEEPY);
  if (mood == SLEEPY && idleFor > ASLEEP_AFTER_MS) setMood(ASLEEP);
}

// =====================================================================
// Behaviour per mood
// =====================================================================
static void idleLookAround() {
  if (now >= nextLookAt) {
    lookStart = now;
    curiousTilt = 0;
    shyGlancePending = false;
    int r = random(100);
    if (r < 50) {          // glance somewhere
      lookGX = frand(-1, 1);
      lookGY = frand(-0.7f, 0.7f);
      nextLookAt = now + random(900, 3000);
    } else if (r < 72) {   // look at you...
      lookGX = 0;
      lookGY = 0;
      nextLookAt = now + random(1500, 3500);
      if (random(100) < 35) shyGlancePending = true;  // ...and get shy
    } else if (r < 90) {   // curious head tilt
      lookGX = frand(-0.8f, 0.8f);
      lookGY = frand(-0.5f, 0.2f);
      curiousTilt = random(2) ? 1 : -1;
      nextLookAt = now + random(1800, 3500);
    } else {               // little happy hop
      lookGX = 0;
      lookGY = -0.1f;
      hopping = true;
      hopStart = now;
      nextLookAt = now + 1200;
    }
  }

  if (shyGlancePending && now - lookStart > 900) {
    shyGlancePending = false;
    lookGX = random(2) ? 0.8f : -0.8f;
    lookGY = 0.6f;
    glanceShyUntil = now + 1400;
    nextLookAt = now + 1400;
  }

  tgt.gazeX = lookGX + spinLook;
  tgt.gazeY = lookGY;
  gazeSpeed = curiousTilt ? 8 : 16;
  tgt.leftScale = 1.0f + 0.15f * curiousTilt;
  tgt.rightScale = 1.0f - 0.12f * curiousTilt;
  mouth = curiousTilt ? M_O : M_CAT;  // :3 by default

  if (now < glanceShyUntil) {
    tgt.eyeW = 26; tgt.eyeH = 26;  // bashful: eyes get small and look away
    mouth = M_WAVY;
    gazeSpeed = 20;
  }

  if (hopping) {
    float p = (now - hopStart) / 700.0f;
    if (p >= 1) {
      hopping = false;
    } else {
      faceOffsetY -= fabsf(sinf(p * 2 * PI)) * 5.0f;  // two little hops
      tgt.smile = 1;
      mouth = M_OPEN;
      shapeSpeed = 20;
    }
  }
}

static void updateBehaviour(float t) {
  // defaults
  tgt.eyeW = 32; tgt.eyeH = 32;
  tgt.leftScale = 1; tgt.rightScale = 1;
  tgt.lid = 0; tgt.smile = 0;
  gazeSpeed = 15; shapeSpeed = 10;
  faceOffsetX = 0;
  faceOffsetY = sinf(t * 1.6f) * 0.8f;  // tiny breathing
  if (mood != IDLE) hopping = false;

  switch (mood) {
    case IDLE:
      idleLookAround();
      break;

    case SHY: {
      uint32_t mt = moodTime();
      tgt.eyeW = 24; tgt.eyeH = 24;  // small eyes that hide away
      mouth = M_WAVY;
      if (mt < 1800) {           // hide: look down and away
        tgt.gazeX = shyDir * 0.85f; tgt.gazeY = 0.75f;
        gazeSpeed = 20;
      } else if (mt < 2600) {    // peek
        tgt.gazeX = shyDir * 0.3f; tgt.gazeY = 0.25f;
        gazeSpeed = 6;
      } else {                   // look back at you
        tgt.gazeX = 0; tgt.gazeY = 0;
        tgt.eyeW = 28; tgt.eyeH = 28;
        mouth = M_CAT;
        gazeSpeed = 8;
      }
      break;
    }

    case EMBARRASSED:  // > <
      tgt.gazeX = 0; tgt.gazeY = 0.2f;
      mouth = M_W;
      faceOffsetX = sinf(t * 40.0f) * 0.8f;  // tiny shiver
      break;

    case HAPPY:
      tgt.eyeW = 34; tgt.eyeH = 32;
      tgt.smile = 1;
      tgt.gazeX = 0; tgt.gazeY = -0.1f;
      mouth = M_OPEN;
      faceOffsetY = -fabsf(sinf(t * 7.0f)) * 3.0f;  // bounce
      break;

    case LOVE:  // heart eyes while petted
      tgt.gazeX = sinf(t * 2.0f) * 0.3f; tgt.gazeY = 0;
      gazeSpeed = 6;
      mouth = M_W;
      faceOffsetY = sinf(t * 3.0f) * 1.5f;
      break;

    case SURPRISED:
      tgt.eyeW = 38; tgt.eyeH = 38;
      tgt.gazeX = 0; tgt.gazeY = -0.15f;
      gazeSpeed = 25; shapeSpeed = 25;
      mouth = M_O;
      break;

    case DIZZY:
      tgt.eyeW = 30; tgt.eyeH = 30;
      tgt.gazeX = cosf(t * 4.0f) * 0.3f;  // whole face wobbles
      tgt.gazeY = sinf(t * 4.0f) * 0.25f;
      tgt.leftScale = 1.0f + 0.12f * sinf(t * 5.0f);
      tgt.rightScale = 1.0f - 0.12f * sinf(t * 5.0f);
      gazeSpeed = 30;
      mouth = M_WAVY;
      break;

    case SLEEPY: {
      // heavy, rounded lids that slowly droop, and a big yawn now and then
      bool yawning = fmodf(t, 9.0f) > 6.5f;
      tgt.eyeH = 30;
      tgt.lid = yawning ? 1.0f : 0.45f + 0.12f * sinf(t * 0.8f);
      tgt.gazeX = 0; tgt.gazeY = 0.35f;
      gazeSpeed = 3; shapeSpeed = yawning ? 6 : 3;
      mouth = yawning ? M_YAWN : M_TINY_O;
      faceOffsetY = sinf(t * 1.2f) * 1.5f + (yawning ? -2.0f : 0.0f);
      break;
    }

    case ASLEEP:
      tgt.eyeH = 28;
      tgt.lid = 1.0f;  // closed: drawn as thin ◡ lines
      tgt.gazeX = 0; tgt.gazeY = 0.4f;
      gazeSpeed = 3; shapeSpeed = 3;
      mouth = M_TINY_O;
      faceOffsetY = sinf(t * 1.0f) * 1.5f;
      break;
  }
}

// =====================================================================
// Blink
// =====================================================================
static bool blinkAllowed() {
  return mood == IDLE || mood == SHY || mood == SLEEPY || mood == DIZZY;
}

static void updateBlink() {
  if (blinkDur && now - blinkStart >= blinkDur) {
    blinkDur = 0;
    if (doubleBlinkPending) {
      doubleBlinkPending = false;
      nextBlinkAt = now + 80;
    } else if (mood == SLEEPY) {
      nextBlinkAt = now + random(1500, 3500);
    } else {
      nextBlinkAt = now + random(2000, 5500);
    }
  }
  if (!blinkDur && now >= nextBlinkAt && blinkAllowed()) {
    blinkStart = now;
    blinkDur = (mood == SLEEPY) ? 450 : 150;
    // shy Pip blinks twice more often
    int chance = (mood == SHY) ? 50 : 20;
    if (mood != SLEEPY && random(100) < chance) doubleBlinkPending = true;
  }
}

static float blinkClosure() {
  if (!blinkDur) return 0;
  float p = (now - blinkStart) / (float)blinkDur;
  if (p >= 1) return 0;
  return sinf(PI * p);
}

// =====================================================================
// Animation & drawing
// =====================================================================
static void animate(float dt) {
  cur.gazeX      = approach(cur.gazeX, tgt.gazeX, gazeSpeed, dt);
  cur.gazeY      = approach(cur.gazeY, tgt.gazeY, gazeSpeed, dt);
  cur.eyeW       = approach(cur.eyeW, tgt.eyeW, shapeSpeed, dt);
  cur.eyeH       = approach(cur.eyeH, tgt.eyeH, shapeSpeed, dt);
  cur.leftScale  = approach(cur.leftScale, tgt.leftScale, shapeSpeed, dt);
  cur.rightScale = approach(cur.rightScale, tgt.rightScale, shapeSpeed, dt);
  cur.lid        = approach(cur.lid, tgt.lid, shapeSpeed, dt);
  cur.smile      = approach(cur.smile, tgt.smile, shapeSpeed, dt);
}

// Filled ellipse, row by row (Adafruit GFX has no fillEllipse)
static void fillEllipse(float cx, float cy, float rx, float ry, uint16_t color) {
  if (rx < 0.5f || ry < 0.5f) return;
  int y0 = (int)ceilf(cy - ry + 0.4f), y1 = (int)floorf(cy + ry - 0.4f);
  for (int y = y0; y <= y1; y++) {
    float dy = (y - cy) / ry;
    float dx = rx * sqrtf(fmaxf(0.0f, 1.0f - dy * dy));
    int xa = (int)ceilf(cx - dx + 0.1f), xb = (int)floorf(cx + dx - 0.1f);
    if (xb >= xa) canvas.drawFastHLine(xa, y, xb - xa + 1, color);
  }
}

// Closed eye: a thin, relaxed ◡ line
static void drawClosedEye(float cx, float cy, float w) {
  int half = (int)lroundf(w * 0.40f);
  float sag = w * 0.12f;
  int px = 0, py = 0;
  for (int dx = -half; dx <= half; dx++) {
    float u = dx / (float)half;
    int x = (int)lroundf(cx) + dx;
    int y = (int)lroundf(cy + (1.0f - u * u) * sag);
    if (dx > -half) canvas.drawLine(px, py, x, y, 1);
    canvas.drawPixel(x, y + 1, 1);  // 2 px thick
    px = x; py = y;
  }
}

// Plain round eye: a solid white circle (an oval while blinking)
static void drawEye(float cx, float cy, float w, float h, float closure, int side) {
  // almost shut (blink or sleep) -> just a thin line
  if (closure > 0.65f || cur.lid > 0.85f) {
    drawClosedEye(cx, cy + h * 0.1f, w);
    return;
  }
  float open = 1.0f - closure;
  w *= 1.0f + 0.10f * closure;  // squash & stretch while blinking
  float hh = fmaxf(3.0f, h * open);
  int iw = (int)lroundf(w);
  int ih = (int)lroundf(hh);
  int y0 = (int)lroundf(cy - hh / 2.0f);

  fillEllipse(cx, cy, w / 2.0f, hh / 2.0f, 1);

  // top lid (sleepy): droops toward the outer corner, which reads as tired.
  // (a flat lid, or one low at the inner corner, would look annoyed)
  if (cur.lid > 0.01f) {
    float edge = y0 + ih * cur.lid;
    int xa = (int)lroundf(cx - w / 2.0f) - 1, xb = xa + iw + 2;
    for (int x = xa; x <= xb; x++) {
      int ey = (int)lroundf(edge + 0.22f * (x - cx) * side);
      if (ey >= y0) canvas.drawFastVLine(x, y0 - 1, ey - y0 + 2, 0);
    }
  }

  // happy / bashful: cut the bottom away with a round shape -> ◠
  if (cur.smile > 0.01f) {
    float off = ih * (1.0f - 0.6f * cur.smile);
    fillEllipse(cx, y0 + off + ih * 0.55f, iw * 0.62f, ih * 0.55f, 0);
  }
}

// Dizzy: a little spiral that keeps turning (@)
static void drawSpiralEye(float cx, float cy, float r, float angle) {
  const int steps = 44;
  const float turns = 2.3f;
  int px = 0, py = 0;
  for (int i = 0; i <= steps; i++) {
    float k = i / (float)steps;
    float a = angle + k * turns * 2 * PI;
    float rr = r * k;
    int x = (int)lroundf(cx + cosf(a) * rr);
    int y = (int)lroundf(cy + sinf(a) * rr);
    if (i) {
      canvas.drawLine(px, py, x, y, 1);
      canvas.drawLine(px + 1, py, x + 1, y, 1);  // thicker
    }
    px = x; py = y;
  }
}

static void drawHeartEye(float cx, float cy, float size) {
  float r = size * 0.27f;
  canvas.fillCircle(cx - r, cy - r * 0.5f, r, 1);
  canvas.fillCircle(cx + r, cy - r * 0.5f, r, 1);
  canvas.fillTriangle(cx - 2 * r + 0.5f, cy - r * 0.1f,
                      cx + 2 * r - 0.5f, cy - r * 0.1f,
                      cx, cy + r * 1.9f, 1);
  canvas.fillCircle(cx - r * 1.1f, cy - r * 0.8f, r * 0.3f, 0);  // shine
}

// > for the left eye, < for the right eye (both point to the middle)
static void drawSqueezeEye(float cx, float cy, float size, bool left) {
  float s = size * 0.3f;
  int dir = left ? 1 : -1;
  for (int k = -1; k <= 1; k++) {
    float x = cx + k * dir;
    canvas.drawLine(x - dir * s, cy - s * 0.8f, x + dir * s * 0.6f, cy, 1);
    canvas.drawLine(x + dir * s * 0.6f, cy, x - dir * s, cy + s * 0.8f, 1);
  }
}

static void drawMouth(int x, int y, float t) {
  switch (mouth) {
    case M_CAT:  // :3  (a small sideways 3, like a cat mouth)
      canvas.drawFastVLine(x - 4, y, 2, 1);
      canvas.drawFastVLine(x, y, 2, 1);
      canvas.drawFastVLine(x + 4, y, 2, 1);
      canvas.drawFastHLine(x - 3, y + 2, 3, 1);
      canvas.drawFastHLine(x + 1, y + 2, 3, 1);
      break;
    case M_SMILE:  // small ‿
      canvas.drawPixel(x - 3, y, 1);
      canvas.drawFastHLine(x - 2, y + 1, 5, 1);
      canvas.drawPixel(x + 3, y, 1);
      break;
    case M_O:
      canvas.drawCircle(x, y + 1, 2, 1);
      break;
    case M_WAVY: {  // ~
      static const int8_t wave[] = {1, 0, 0, 1, 1, 0, 0};
      for (int i = 0; i < 7; i++) canvas.drawPixel(x - 3 + i, y + wave[i], 1);
      break;
    }
    case M_OPEN:  // D shaped open smile
      canvas.fillCircle(x, y - 1, 4, 1);
      canvas.fillRect(x - 5, y - 6, 11, 5, 0);
      break;
    case M_W:  // ω
      canvas.drawLine(x - 4, y, x - 2, y + 2, 1);
      canvas.drawLine(x - 2, y + 2, x, y, 1);
      canvas.drawLine(x, y, x + 2, y + 2, 1);
      canvas.drawLine(x + 2, y + 2, x + 4, y, 1);
      break;
    case M_FLAT:
      canvas.drawFastHLine(x - 2, y + 1, 5, 1);
      break;
    case M_YAWN:  // big round yawn
      canvas.fillCircle(x, y + 3, 4, 1);
      canvas.fillCircle(x, y + 3, 2, 0);
      break;
    case M_TINY_O: {
      int r = 1 + (int)(sinf(t * 1.0f) > 0.3f);  // breathing
      canvas.drawCircle(x, y + 1, r, 1);
      break;
    }
  }
}

static void drawZzz(float t) {
  canvas.setTextSize(1);
  canvas.setTextColor(1);
  for (int i = 0; i < 3; i++) {
    float p = fmodf(t * 0.4f + i / 3.0f, 1.0f);
    canvas.setCursor(100 + (int)(p * 14), 24 - (int)(p * 20));
    canvas.print('z');
  }
}

static void drawFace(float t) {
  float gx = cur.gazeX, gy = cur.gazeY;
  float spacing = 50.0f - fabsf(gx) * 6.0f;   // eyes come closer when looking sideways
  float cx = 64.0f + gx * 16.0f + faceOffsetX;
  float cy = 30.0f + gy * 9.0f + faceOffsetY;

  // perspective: the eye on the side Pip looks at gets a little bigger
  float lP = cur.leftScale * (1.0f - gx * 0.08f);
  float rP = cur.rightScale * (1.0f + gx * 0.08f);
  float lx = cx - spacing / 2, rx = cx + spacing / 2;

  if (mood == LOVE) {
    float pulse = 1.0f + 0.08f * sinf(t * 8.0f);
    drawHeartEye(lx, cy, 34 * pulse);
    drawHeartEye(rx, cy, 34 * pulse);
  } else if (mood == EMBARRASSED) {
    drawSqueezeEye(lx, cy, 36, true);
    drawSqueezeEye(rx, cy, 36, false);
  } else if (mood == DIZZY) {
    drawSpiralEye(lx, cy, 14 * lP, t * 9.0f);
    drawSpiralEye(rx, cy, 14 * rP, t * 9.0f + PI);
  } else {
    float closure = blinkClosure();
    drawEye(lx, cy, cur.eyeW * lP, cur.eyeH * lP, closure, -1);
    drawEye(rx, cy, cur.eyeW * rP, cur.eyeH * rP, closure, 1);
  }

  float eyeBottom = cy + cur.eyeH * (lP + rP) * 0.25f;
  if (mood == LOVE || mood == EMBARRASSED) eyeBottom = cy + 14;
  if (cur.smile > 0.5f) eyeBottom = cy + 4;  // ◠ eyes are short
  drawMouth((int)lroundf(cx), (int)lroundf(eyeBottom + 5), t);

  if (mood == ASLEEP) drawZzz(t);
}

void faceUpdate(float dt) {
  float t = now / 1000.0f;
  handleMotion(dt);
  handleTouch();
  updateMoodTimers();
  updateBehaviour(t);
  updateBlink();
  animate(dt);
  drawFace(t);
}
