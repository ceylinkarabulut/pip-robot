// Kurabiye: tilt to move Pip, catch cookies, hearts give a life, avoid the spiky balls
#include "games.h"
#include <stdio.h>

namespace {

enum ItemType : uint8_t { COOKIE, HEART, SPIKE };
struct Item { float x, y; ItemType type; bool alive; };

constexpr int MAX_ITEMS = 6;
constexpr int PIP_Y = 56;
constexpr int PIP_W = 16;
constexpr int PIP_H = 12;

Item items[MAX_ITEMS];
float pipX;
uint16_t score;
int lives;
uint32_t nextSpawn, yumUntil, ouchUntil;
GameOver over;

void spawn() {
  for (auto& it : items) {
    if (it.alive) continue;
    int r = random(100);
    if (r < 8 && lives < 3) it.type = HEART;
    else if (r < 35 && score >= 3) it.type = SPIKE;
    else it.type = COOKIE;
    it.x = random(6, W - 6);
    it.y = -4;
    it.alive = true;
    return;
  }
}

void drawItem(const Item& it) {
  int x = (int)it.x, y = (int)it.y;
  switch (it.type) {
    case COOKIE:
      canvas.fillCircle(x, y, 3, 1);
      canvas.drawPixel(x - 1, y - 1, 0);
      canvas.drawPixel(x + 1, y + 1, 0);
      canvas.drawPixel(x + 1, y - 2, 0);
      break;
    case HEART:
      drawSmallHeart(x, y);
      break;
    case SPIKE:
      canvas.drawCircle(x, y, 2, 1);
      canvas.drawLine(x - 4, y, x + 4, y, 1);
      canvas.drawLine(x, y - 4, x, y + 4, 1);
      canvas.drawLine(x - 3, y - 3, x + 3, y + 3, 1);
      canvas.drawLine(x - 3, y + 3, x + 3, y - 3, 1);
      break;
  }
}

void drawScene() {
  for (auto& it : items) if (it.alive) drawItem(it);

  // is something tasty close? -> open mouth, look at it
  bool near = false;
  float look = 0;
  for (auto& it : items) {
    if (it.alive && it.type != SPIKE && it.y > 30 && fabsf(it.x - pipX) < 20) {
      near = true;
      look = (it.x - pipX) / 20.0f;
    }
  }
  MiniPipExpr e = MP_OPEN;
  if (over.active || now < ouchUntil) e = MP_OUCH;
  else if (now < yumUntil) e = MP_HAPPY;
  else if (near) e = MP_WIDE;
  drawMiniPip((int)pipX, PIP_Y, PIP_W, PIP_H, e, look);
  if (near && e == MP_WIDE) canvas.fillRoundRect((int)pipX - 2, PIP_Y + 2, 4, 3, 1, 0);

  for (int i = 0; i < lives; i++) drawSmallHeart(4 + i * 7, 3);
  char buf[8];
  snprintf(buf, sizeof(buf), "%u", (unsigned)score);
  canvas.setTextSize(1);
  canvas.setCursor(W - 6 * (int)strlen(buf) - 1, 0);
  canvas.print(buf);
}

}  // namespace

void cookieStart() {
  for (auto& it : items) it.alive = false;
  pipX = 64;
  score = 0;
  lives = 3;
  nextSpawn = now + 600;
  yumUntil = ouchUntil = 0;
  over.active = false;
}

void cookieUpdate(float dt) {
  if (over.active) {
    drawScene();
    if (gameOverUpdate(over)) cookieStart();
    return;
  }

  pipX += in.tiltX * 160 * dt;
  if (pipX < PIP_W / 2) pipX = PIP_W / 2;
  if (pipX > W - PIP_W / 2) pipX = W - PIP_W / 2;

  float fall = fminf(20 + score * 0.8f, 55.0f);
  uint32_t interval = 1100 - score * 25;
  if (interval < 450 || score > 40) interval = 450;
  if (now >= nextSpawn) { spawn(); nextSpawn = now + interval; }

  for (auto& it : items) {
    if (!it.alive) continue;
    it.y += fall * dt;
    bool caught = it.y > PIP_Y - PIP_H / 2 - 2 && it.y < PIP_Y + 2 && fabsf(it.x - pipX) < PIP_W / 2 + 2;
    if (caught) {
      it.alive = false;
      if (it.type == COOKIE) { score++; yumUntil = now + 300; }
      else if (it.type == HEART) { if (lives < 3) lives++; yumUntil = now + 500; }
      else { lives--; ouchUntil = now + 600; }
    }
    if (it.y > H + 5) it.alive = false;
  }

  if (lives <= 0) gameOverBegin(over, score, "kurabiye");
  drawScene();
}

void cookieIcon(int cx, int cy) {
  canvas.fillCircle(cx, cy, 11, 1);
  canvas.fillCircle(cx + 9, cy - 8, 5, 0);  // bite
  canvas.fillCircle(cx - 4, cy - 3, 1, 0);
  canvas.fillCircle(cx + 3, cy + 4, 1, 0);
  canvas.fillCircle(cx - 3, cy + 6, 1, 0);
  canvas.fillCircle(cx + 5, cy - 1, 1, 0);
}
