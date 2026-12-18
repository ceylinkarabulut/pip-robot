// Game list and shared game helpers
#include "games.h"
#include <stdio.h>

const Game GAMES[] = {
  {"Kanat",    flappyStart, flappyUpdate, flappyIcon},
  {"Su",       fluidStart,  fluidUpdate,  fluidIcon},
  {"Kurabiye", cookieStart, cookieUpdate, cookieIcon},
  {"Hop Hop",  hopStart,    hopUpdate,    hopIcon},
  {"Duvar",    wallStart,   wallUpdate,   wallIcon},
  {"Refleks",  reflexStart, reflexUpdate, reflexIcon},
};
const int GAME_COUNT = sizeof(GAMES) / sizeof(GAMES[0]);

void gameOverBegin(GameOver& g, uint16_t score, const char* key) {
  g.active = true;
  g.score = score;
  g.at = now;
  uint16_t best = loadBest(key, 0);
  g.newBest = score > best;
  if (g.newBest) {
    saveBest(key, score);
    best = score;
  }
  g.best = best;
}

bool gameOverUpdate(GameOver& g) {
  canvas.fillRoundRect(22, 6, 84, 52, 6, 0);
  canvas.drawRoundRect(22, 6, 84, 52, 6, 1);

  drawMiniPip(64, 16, 16, 12, g.newBest ? MP_HAPPY : MP_OUCH);

  char buf[24];
  snprintf(buf, sizeof(buf), "Skor %u", (unsigned)g.score);
  drawCentered(buf, 25);
  if (g.newBest) {
    drawCentered("Yeni rekor!", 35);
  } else {
    snprintf(buf, sizeof(buf), "Rekor %u", (unsigned)g.best);
    drawCentered(buf, 35);
  }
  if (now - g.at > 700 && (now / 400) % 2) drawCentered("dokun", 46);

  if (in.tap && now - g.at > 700) {
    g.active = false;
    return true;
  }
  return false;
}

void drawScoreTop(uint16_t score) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%u", (unsigned)score);
  int16_t x1, y1;
  uint16_t w, h;
  canvas.setTextSize(1);
  canvas.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
  canvas.fillRect((W - w) / 2 - 2, 0, w + 4, 9, 0);  // black box so it is readable
  drawCentered(buf, 1);
}
