// Hop Hop: Pip runs, tap to jump over rocks (tap again in the air for a double jump)
#include "games.h"

namespace {

constexpr int GROUND = 56;
constexpr float PIP_X = 22;
constexpr int PIP_W = 12;
constexpr int PIP_H = 11;
constexpr float GRAVITY = 420;

struct Rock { float x; int w, h; };

Rock rocks[3];
float y, vy;      // y = Pip's feet
int jumps;
float dist, speed;
float cloudX[2];
uint16_t score;
GameOver over;

float lastRockX() {
  float m = 0;
  for (auto& r : rocks) if (r.x > m) m = r.x;
  return m;
}

void placeRock(Rock& r, float x) {
  r.x = x;
  r.w = random(5, 10);
  r.h = random(6, 13);
}

void drawScene() {
  // clouds
  for (int i = 0; i < 2; i++) {
    int x = (int)cloudX[i];
    int cy = 12 + i * 10;
    canvas.drawRoundRect(x, cy, 16, 6, 3, 1);
    canvas.drawRoundRect(x + 4, cy - 3, 8, 5, 2, 1);
    canvas.fillRect(x + 5, cy, 6, 2, 0);
  }

  // ground with moving dashes
  canvas.drawFastHLine(0, GROUND + 1, W, 1);
  int off = (int)fmodf(dist, 16.0f);
  for (int x = -off; x < W; x += 16) canvas.drawFastHLine(x, GROUND + 4, 4, 1);
  for (int x = 8 - off; x < W; x += 16) canvas.drawPixel(x, GROUND + 6, 1);

  for (auto& r : rocks) canvas.fillRoundRect((int)r.x, GROUND + 1 - r.h, r.w, r.h, 2, 1);

  MiniPipExpr e = MP_OPEN;
  if (over.active) e = MP_OUCH;
  else if (vy < -20) e = MP_HAPPY;
  else if (vy > 40) e = MP_WIDE;
  int py = (int)y - PIP_H / 2;
  drawMiniPip((int)PIP_X, py, PIP_W, PIP_H, e, 0.6f);

  // little running feet
  if (y >= GROUND && !over.active) {
    int step = (int)(dist / 6) % 2;
    canvas.drawFastHLine((int)PIP_X - 4 + step * 2, GROUND, 2, 1);
    canvas.drawFastHLine((int)PIP_X + 2 - step * 2, GROUND, 2, 1);
  }

  drawScoreTop(score);
}

}  // namespace

void hopStart() {
  y = GROUND;
  vy = 0;
  jumps = 0;
  dist = 0;
  speed = 55;
  score = 0;
  over.active = false;
  cloudX[0] = 30;
  cloudX[1] = 90;
  for (int i = 0; i < 3; i++) placeRock(rocks[i], 140 + i * 70);
}

void hopUpdate(float dt) {
  if (over.active) {
    drawScene();
    if (gameOverUpdate(over)) hopStart();
    return;
  }

  if (in.tap && jumps < 2) {
    vy = (jumps == 0) ? -125 : -105;
    jumps++;
  }

  vy += GRAVITY * dt;
  y += vy * dt;
  if (y >= GROUND) { y = GROUND; vy = 0; jumps = 0; }

  speed = fminf(55 + dist * 0.02f, 110.0f);
  dist += speed * dt;
  score = (uint16_t)(dist / 10);

  for (int i = 0; i < 2; i++) {
    cloudX[i] -= speed * 0.2f * dt;
    if (cloudX[i] < -18) cloudX[i] = W + random(0, 30);
  }

  for (auto& r : rocks) {
    r.x -= speed * dt;
    if (r.x < -r.w) placeRock(r, fmaxf(lastRockX(), (float)W) + random(55, 110));

    bool hitX = PIP_X + PIP_W / 2 - 2 > r.x && PIP_X - PIP_W / 2 + 2 < r.x + r.w;
    bool hitY = y - 1 > GROUND + 1 - r.h;
    if (hitX && hitY) gameOverBegin(over, score, "hop");
  }

  drawScene();
  if (dist < 120) drawCentered("dokun = hop!", 30);
}

void hopIcon(int cx, int cy) {
  drawMiniPip(cx - 4, cy - 5, 12, 11, MP_HAPPY);
  canvas.fillRoundRect(cx + 6, cy + 4, 6, 8, 2, 1);
  canvas.drawFastHLine(cx - 14, cy + 12, 30, 1);
}
