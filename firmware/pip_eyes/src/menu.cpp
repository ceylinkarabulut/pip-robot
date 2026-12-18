// Game menu: tilt to choose, tap to play, hold to go back to Pip
#include "games.h"

constexpr uint32_t MENU_TIMEOUT_MS = 20000;
constexpr uint32_t BACK_HOLD_MS = 1500;

static int selected = 0;
static float slide = 0;          // slide animation when changing game
static float eyeLook = 0;        // Pip's little eyes look where you tilt
static bool tiltReady = true;    // need to come back to centre before next step
static uint32_t lastStep = 0;
static uint32_t lastInput = 0;
static uint32_t pressMs = 0;

void menuEnter() {
  slide = 0;
  tiltReady = true;
  lastInput = now;
  pressMs = 0;
}

static void drawArrow(int x, int y, int dir) {
  canvas.fillTriangle(x, y - 4, x, y + 4, x + dir * 4, y, 1);
}

void menuUpdate(float dt) {
  // ----- tilt to choose -----
  int dir = 0;
  if (in.tiltX > 0.35f) dir = 1;
  else if (in.tiltX < -0.35f) dir = -1;
  if (fabsf(in.tiltX) < 0.2f) tiltReady = true;

  // step once per tilt, or keep stepping slowly while tilted
  if (dir && (tiltReady || now - lastStep > 600)) {
    selected = (selected + dir + GAME_COUNT) % GAME_COUNT;
    slide = dir * 40.0f;
    tiltReady = false;
    lastStep = now;
    lastInput = now;
  }
  slide = approach(slide, 0, 14, dt);
  eyeLook = approach(eyeLook, (float)dir, 8, dt);

  // ----- tap to play, hold to go back -----
  if (in.touch) {
    pressMs = in.holdMs;
    lastInput = now;
    if (pressMs > BACK_HOLD_MS) { goToFace(); return; }
  }
  if (in.release) {
    if (pressMs < 700) { startGame(selected); return; }
    pressMs = 0;
  }
  if (now - lastInput > MENU_TIMEOUT_MS) { goToFace(); return; }

  // ----- draw -----
  // Pip peeking from the top
  for (int side = -1; side <= 1; side += 2) {
    int ex = 64 + side * 9 + (int)(eyeLook * 3);
    canvas.fillCircle(ex, 5, 4, 1);  // plain round eye
  }

  int cx = 64 + (int)slide;
  GAMES[selected].icon(cx, 28);
  drawCentered(GAMES[selected].name, 45);

  drawArrow(6, 28, -1);
  drawArrow(W - 7, 28, 1);

  // page dots
  int startX = 64 - (GAME_COUNT - 1) * 3;
  for (int i = 0; i < GAME_COUNT; i++) {
    if (i == selected) canvas.fillCircle(startX + i * 6, 59, 2, 1);
    else canvas.drawPixel(startX + i * 6, 59, 1);
  }

  // hold progress (back to Pip)
  if (in.touch && pressMs > 400) {
    int w = (int)(60.0f * (pressMs - 400) / (BACK_HOLD_MS - 400));
    if (w > 60) w = 60;
    canvas.fillRect(34, 62, w, 2, 1);
  }
}
