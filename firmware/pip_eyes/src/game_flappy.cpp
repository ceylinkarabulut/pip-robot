// Kanat: tap to flap, fly Pip through the gaps
#include "games.h"

namespace {

constexpr float PIP_X = 26;
constexpr int PIP_W = 12;
constexpr int PIP_H = 10;
constexpr int PIPE_W = 11;
constexpr float PIPE_SPACING = 50;
constexpr float GRAVITY = 270;
constexpr float FLAP = -82;

struct Pipe { float x; int gapY; int gap; bool passed; };

Pipe pipes[3];
float y, vy;
uint16_t score;
bool started;
uint32_t happyUntil;
GameOver over;

void resetPipe(Pipe& p, float x) {
  p.x = x;
  p.gap = 28 - score / 3;
  if (p.gap < 20) p.gap = 20;
  p.gapY = random(6 + p.gap / 2, H - 6 - p.gap / 2);
  p.passed = false;
}

float lastPipeX() {
  float m = 0;
  for (auto& p : pipes) if (p.x > m) m = p.x;
  return m;
}

void drawPipe(const Pipe& p) {
  int x = (int)p.x;
  int top = p.gapY - p.gap / 2;
  int bottom = p.gapY + p.gap / 2;
  canvas.fillRect(x, 0, PIPE_W, top, 1);
  canvas.fillRect(x, bottom, PIPE_W, H - bottom, 1);
  // caps
  canvas.fillRect(x - 1, top - 4, PIPE_W + 2, 4, 1);
  canvas.fillRect(x - 1, bottom, PIPE_W + 2, 4, 1);
  // shading stripe
  canvas.drawFastVLine(x + 3, 0, top - 4, 0);
  canvas.drawFastVLine(x + 3, bottom + 4, H - bottom - 4, 0);
}

void drawScene() {
  for (auto& p : pipes) drawPipe(p);

  MiniPipExpr e = MP_OPEN;
  if (over.active) e = MP_OUCH;
  else if (now < happyUntil) e = MP_HAPPY;
  else if (vy > 70) e = MP_WIDE;
  int py = (int)y;
  drawMiniPip((int)PIP_X, py, PIP_W, PIP_H, e, 0.5f);

  // little wing
  int wy = (vy < 0 || !started) && (now / 120) % 2 ? -3 : 2;
  canvas.drawLine((int)PIP_X - 9, py + wy, (int)PIP_X - 6, py, 1);
  canvas.drawLine((int)PIP_X - 9, py + wy + 1, (int)PIP_X - 6, py + 1, 1);

  if (started) drawScoreTop(score);
}

}  // namespace

void flappyStart() {
  y = 30;
  vy = 0;
  score = 0;
  started = false;
  over.active = false;
  happyUntil = 0;
  for (int i = 0; i < 3; i++) resetPipe(pipes[i], 128 + i * PIPE_SPACING);
}

void flappyUpdate(float dt) {
  if (over.active) {
    drawScene();
    if (gameOverUpdate(over)) flappyStart();
    return;
  }

  if (in.tap) {
    started = true;
    vy = FLAP;
  }

  if (!started) {
    y = 30 + sinf(now / 300.0f) * 3;  // hover until the first tap
    drawScene();
    drawCentered("dokun!", 52);
    return;
  }

  vy += GRAVITY * dt;
  y += vy * dt;
  float speed = fminf(36 + score * 1.2f, 62.0f);

  for (auto& p : pipes) {
    p.x -= speed * dt;
    if (p.x < -PIPE_W - 2) resetPipe(p, lastPipeX() + PIPE_SPACING);

    if (!p.passed && p.x + PIPE_W < PIP_X - PIP_W / 2) {
      p.passed = true;
      score++;
      happyUntil = now + 300;
    }

    // collision (1 px forgiving)
    bool overlapX = PIP_X + PIP_W / 2 - 1 > p.x - 1 && PIP_X - PIP_W / 2 + 1 < p.x + PIPE_W + 1;
    bool inGap = y - PIP_H / 2 + 1 > p.gapY - p.gap / 2 && y + PIP_H / 2 - 1 < p.gapY + p.gap / 2;
    if (overlapX && !inGap) gameOverBegin(over, score, "kanat");
  }

  if (y < PIP_H / 2 || y > H - PIP_H / 2) gameOverBegin(over, score, "kanat");

  drawScene();
}

void flappyIcon(int cx, int cy) {
  drawMiniPip(cx - 8, cy + 1, 12, 10, MP_HAPPY);
  canvas.fillRect(cx + 6, cy - 12, 6, 8, 1);
  canvas.fillRect(cx + 5, cy - 5, 8, 2, 1);
  canvas.fillRect(cx + 5, cy + 6, 8, 2, 1);
  canvas.fillRect(cx + 6, cy + 7, 6, 6, 1);
}
