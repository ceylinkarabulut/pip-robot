// Su: a little water simulation. Tilt Pip and the water flows, tap to splash.
// Each water drop is a particle. Drops fall with gravity (from the accelerometer)
// and push each other apart when they get too close, which makes them act like a liquid.
//
// The ESP32-C3 has no floating point hardware, so float maths is slow on it.
// The physics here uses whole numbers instead: positions and speeds are kept
// in 1/256 pixel steps (FX = 256), and the "how hard to push" value is read
// from a small table instead of doing a square root for every pair of drops.
#include "games.h"

namespace {

constexpr int N = 160;          // number of drops
constexpr float D = 2.6f;       // how close two drops can get (pixels)
constexpr float G = 170.0f;     // gravity strength (pixels / s^2)
constexpr float MAX_SPEED = 140.0f;
constexpr int CELL_SHIFT = 2;   // grid cell = 4 pixels, for finding neighbours fast
constexpr int GW = W >> CELL_SHIFT;
constexpr int GH = H >> CELL_SHIFT;

constexpr int FX_SHIFT = 8;     // 1 pixel = 256 steps
constexpr int32_t FX = 1 << FX_SHIFT;
constexpr int32_t DF = (int32_t)(D * FX);           // D in steps
constexpr int32_t D2 = (int32_t)(D * D * FX * FX);  // D squared, in steps^2
constexpr int TAB_SHIFT = 11;                       // table step on squared distance
constexpr int TAB_N = (D2 >> TAB_SHIFT) + 1;
constexpr int PUSH_SHIFT = 10;                      // table values are x1024

constexpr int32_t MIN_X = 1 * FX, MAX_X = (W - 2) * FX;
constexpr int32_t MIN_Y = 1 * FX, MAX_Y = (H - 2) * FX;

int32_t px[N], py[N], vx[N], vy[N];
int32_t ox[N], oy[N];
int16_t head[GW * GH];
int16_t nextIdx[N];
uint16_t pushTab[TAB_N];  // (D - d) / d * 0.5 for each squared distance d^2

inline int cellOf(int32_t x, int32_t y) {
  int cx = x >> (FX_SHIFT + CELL_SHIFT), cy = y >> (FX_SHIFT + CELL_SHIFT);
  if (cx < 0) cx = 0;
  if (cx >= GW) cx = GW - 1;
  if (cy < 0) cy = 0;
  if (cy >= GH) cy = GH - 1;
  return cy * GW + cx;
}

void buildGrid() {
  for (int i = 0; i < GW * GH; i++) head[i] = -1;
  for (int i = 0; i < N; i++) {
    int c = cellOf(px[i], py[i]);
    nextIdx[i] = head[c];
    head[c] = i;
  }
}

void pushApart() {
  for (int i = 0; i < N; i++) {
    int c = cellOf(px[i], py[i]);
    int cx = c % GW, cy = c / GW;
    for (int gy = cy - 1; gy <= cy + 1; gy++) {
      if (gy < 0 || gy >= GH) continue;
      for (int gx = cx - 1; gx <= cx + 1; gx++) {
        if (gx < 0 || gx >= GW) continue;
        for (int j = head[gy * GW + gx]; j >= 0; j = nextIdx[j]) {
          if (j <= i) continue;
          int32_t dx = px[j] - px[i], dy = py[j] - py[i];
          if (dx >= DF || dx <= -DF || dy >= DF || dy <= -DF) continue;
          int32_t d2 = dx * dx + dy * dy;
          if (d2 >= D2) continue;
          if (d2 < 8) {  // exactly on top of each other
            px[j] += (int32_t)random(-FX / 2, FX / 2 + 1);
            continue;
          }
          int32_t k = pushTab[d2 >> TAB_SHIFT];
          int32_t mx = (dx * k) >> PUSH_SHIFT, my = (dy * k) >> PUSH_SHIFT;
          px[i] -= mx; py[i] -= my;
          px[j] += mx; py[j] += my;
        }
      }
    }
  }
}

void keepInside() {
  for (int i = 0; i < N; i++) {
    if (px[i] < MIN_X) px[i] = MIN_X;
    if (px[i] > MAX_X) px[i] = MAX_X;
    if (py[i] < MIN_Y) py[i] = MIN_Y;
    if (py[i] > MAX_Y) py[i] = MAX_Y;
  }
}

// 3x3 dot straight into the canvas memory (faster than fillRect)
void drawDrop(int x, int y) {
  uint8_t* buf = canvas.getBuffer();
  for (int yy = y - 1; yy <= y + 1; yy++) {
    if ((unsigned)yy >= (unsigned)H) continue;
    uint8_t* row = buf + yy * (W / 8);
    for (int xx = x - 1; xx <= x + 1; xx++) {
      if ((unsigned)xx >= (unsigned)W) continue;
      row[xx >> 3] |= 0x80 >> (xx & 7);
    }
  }
}

}  // namespace

void fluidStart() {
  for (int t = 0; t < TAB_N; t++) {  // push table, filled once
    float d2 = ((t + 0.5f) * (1 << TAB_SHIFT)) / (float)(FX * FX);  // pixels^2
    float d = sqrtf(d2);
    float push = (D - d) / d * 0.5f;
    if (push < 0) push = 0;
    pushTab[t] = (uint16_t)fminf(push * (1 << PUSH_SHIFT) + 0.5f, 65535.0f);
  }
  for (int i = 0; i < N; i++) {
    px[i] = (int32_t)((26 + (i % 32) * 2.4f) * FX);
    py[i] = (int32_t)((H - 2 - (i / 32) * 2.4f) * FX);
    vx[i] = vy[i] = 0;
  }
}

void fluidUpdate(float dt) {
  if (dt > 0.033f) dt = 0.033f;
  if (dt < 0.004f) dt = 0.004f;

  // per-frame numbers, worked out once with floats
  int32_t dvx = (int32_t)(in.tiltX * G * dt * FX);  // speed change from gravity
  int32_t dvy = (int32_t)(in.tiltY * G * dt * FX);
  int32_t dtQ = (int32_t)(dt * 65536);               // dt, x65536
  int32_t back = (int32_t)(0.98f / dt * 256);        // moved distance -> speed, x256
  const int64_t maxV = (int64_t)(MAX_SPEED * FX);

  if (in.tap) {  // splash: kick the water against gravity
    for (int i = 0; i < N; i++) {
      vx[i] += (int32_t)((-in.tiltX * 90 + frand(-40, 40)) * FX);
      vy[i] += (int32_t)((-in.tiltY * 90 + frand(-40, 10)) * FX);
    }
  }

  for (int i = 0; i < N; i++) {
    ox[i] = px[i]; oy[i] = py[i];
    vx[i] += dvx;
    vy[i] += dvy;
    px[i] += (vx[i] * dtQ) >> 16;
    py[i] += (vy[i] * dtQ) >> 16;
  }

  keepInside();
  for (int iter = 0; iter < 3; iter++) {
    buildGrid();
    pushApart();
    keepInside();
  }

  for (int i = 0; i < N; i++) {  // new speed = how far the drop actually moved
    vx[i] = ((px[i] - ox[i]) * back) >> 8;
    vy[i] = ((py[i] - oy[i]) * back) >> 8;
    int64_t sp2 = (int64_t)vx[i] * vx[i] + (int64_t)vy[i] * vy[i];
    if (sp2 > maxV * maxV) {  // calm down drops that fly off (rare, float is fine)
      float k = (MAX_SPEED * FX) / sqrtf((float)sp2);
      vx[i] = (int32_t)(vx[i] * k);
      vy[i] = (int32_t)(vy[i] * k);
    }
  }

  for (int i = 0; i < N; i++) drawDrop(px[i] >> FX_SHIFT, py[i] >> FX_SHIFT);
}

void fluidIcon(int cx, int cy) {
  canvas.fillCircle(cx, cy + 4, 8, 1);
  canvas.fillTriangle(cx - 7, cy + 1, cx + 7, cy + 1, cx, cy - 12, 1);
  canvas.fillCircle(cx - 3, cy + 3, 2, 0);  // shine
}
