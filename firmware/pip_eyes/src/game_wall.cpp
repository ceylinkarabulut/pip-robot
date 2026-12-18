// Duvar: Pip is the paddle. Tilt to move, tap to launch the ball, break all the bricks.
#include "games.h"

namespace {

constexpr int COLS = 8;
constexpr int ROWS = 3;
constexpr int BW = 14;
constexpr int BH = 4;
constexpr int GAP = 2;
constexpr int TOP = 10;
constexpr int OFFSET_X = (W - (COLS * BW + (COLS - 1) * GAP)) / 2;
constexpr int PAD_W = 22;
constexpr int PAD_H = 6;
constexpr int PAD_Y = 57;  // top of the paddle

bool bricks[ROWS][COLS];
int bricksLeft;
float padX;
float bx, by, bvx, bvy;
bool stuck;
int lives, level;
uint16_t score;
uint32_t happyUntil;
GameOver over;

float ballSpeed() { return 70.0f + level * 8.0f; }

void fillBricks() {
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) bricks[r][c] = true;
  bricksLeft = ROWS * COLS;
}

void drawScene() {
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      if (bricks[r][c]) canvas.fillRect(OFFSET_X + c * (BW + GAP), TOP + r * (BH + GAP), BW, BH, 1);

  // Pip paddle, eyes follow the ball
  float look = (bx - padX) / 30.0f;
  if (look > 1) look = 1;
  if (look < -1) look = -1;
  MiniPipExpr e = MP_OPEN;
  if (over.active) e = MP_OUCH;
  else if (now < happyUntil) e = MP_HAPPY;
  drawMiniPip((int)padX, PAD_Y + PAD_H / 2, PAD_W, PAD_H, e, look);

  canvas.fillCircle((int)bx, (int)by, 1, 1);

  for (int i = 0; i < lives; i++) drawSmallHeart(4 + i * 7, 3);
  drawScoreTop(score);
  if (stuck && !over.active) drawCentered("dokun", 40);
}

}  // namespace

void wallStart() {
  fillBricks();
  padX = 64;
  stuck = true;
  lives = 3;
  level = 0;
  score = 0;
  happyUntil = 0;
  over.active = false;
}

void wallUpdate(float dt) {
  if (over.active) {
    drawScene();
    if (gameOverUpdate(over)) wallStart();
    return;
  }

  padX += in.tiltX * 170 * dt;
  if (padX < PAD_W / 2) padX = PAD_W / 2;
  if (padX > W - PAD_W / 2) padX = W - PAD_W / 2;

  if (stuck) {
    bx = padX;
    by = PAD_Y - 2;
    if (in.tap) {
      stuck = false;
      bvx = frand(-30, 30);
      bvy = -sqrtf(ballSpeed() * ballSpeed() - bvx * bvx);
    }
    drawScene();
    return;
  }

  bx += bvx * dt;
  by += bvy * dt;

  // walls
  if (bx < 1) { bx = 1; bvx = fabsf(bvx); }
  if (bx > W - 2) { bx = W - 2; bvx = -fabsf(bvx); }
  if (by < 1) { by = 1; bvy = fabsf(bvy); }

  // paddle: where the ball hits changes the angle
  if (bvy > 0 && by >= PAD_Y - 1 && by <= PAD_Y + 2 && fabsf(bx - padX) <= PAD_W / 2 + 1) {
    float sp = ballSpeed();
    float rel = (bx - padX) / (PAD_W / 2);
    bvx = rel * sp * 0.75f;
    bvy = -sqrtf(fmaxf(sp * sp - bvx * bvx, sp * sp * 0.3f));
    by = PAD_Y - 1;
  }

  // bricks
  int c = (int)((bx - OFFSET_X) / (BW + GAP));
  int r = (int)((by - TOP) / (BH + GAP));
  if (bx >= OFFSET_X && by >= TOP && c >= 0 && c < COLS && r >= 0 && r < ROWS && bricks[r][c]) {
    float inX = bx - OFFSET_X - c * (BW + GAP);
    float inY = by - TOP - r * (BH + GAP);
    if (inX < BW && inY < BH) {
      bricks[r][c] = false;
      bricksLeft--;
      score++;
      bvy = -bvy;
      happyUntil = now + 250;
    }
  }

  if (bricksLeft == 0) {  // next level, a bit faster
    level++;
    fillBricks();
    stuck = true;
  }

  if (by > H + 2) {
    lives--;
    stuck = true;
    if (lives <= 0) gameOverBegin(over, score, "duvar");
  }

  drawScene();
}

void wallIcon(int cx, int cy) {
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 4; c++) canvas.fillRect(cx - 15 + c * 8, cy - 12 + r * 5, 6, 3, 1);
  canvas.fillCircle(cx + 3, cy + 2, 1, 1);
  drawMiniPip(cx, cy + 10, 18, 6, MP_OPEN);
}
