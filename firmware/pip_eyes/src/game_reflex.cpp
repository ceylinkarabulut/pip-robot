// Refleks: wait until Pip opens its eyes wide, then tap as fast as you can
#include "games.h"
#include <stdio.h>

namespace {

enum State { READY, WAIT, GO, RESULT, EARLY };

State st;
uint32_t stAt, waitMs;
uint16_t lastMs, bestMs;
bool newBest;

void setState(State s) {
  st = s;
  stAt = now;
}

}  // namespace

void reflexStart() {
  bestMs = loadBest("refleks", 0);  // 0 = no record yet
  setState(READY);
}

void reflexUpdate(float /*dt*/) {
  char buf[24];
  uint32_t inState = now - stAt;

  switch (st) {
    case READY:
      drawMiniPip(64, 22, 40, 30, (now / 2500) % 8 == 0 ? MP_BLINK : MP_OPEN);
      drawCentered("Pip gozunu acinca", 42);
      drawCentered("hemen dokun!", 52);
      if (in.tap) {
        waitMs = random(1500, 4500);
        setState(WAIT);
      }
      break;

    case WAIT:
      drawMiniPip(64, 22, 40, 30, MP_BLINK);
      drawCentered("bekle...", 46);
      if (in.tap) setState(EARLY);
      else if (inState > waitMs) setState(GO);
      break;

    case GO:
      drawMiniPip(64, 22, 40, 30, MP_WIDE);
      canvas.setTextSize(2);
      canvas.setCursor(14, 14); canvas.print('!');
      canvas.setCursor(W - 24, 14); canvas.print('!');
      drawCentered("DOKUN!", 44, 2);
      if (in.tap) {
        lastMs = (uint16_t)(inState > 9999 ? 9999 : inState);
        newBest = (bestMs == 0 || lastMs < bestMs);
        if (newBest) {
          bestMs = lastMs;
          saveBest("refleks", bestMs);
        }
        setState(RESULT);
      }
      break;

    case RESULT:
      drawMiniPip(64, 14, 28, 20, newBest ? MP_HAPPY : MP_OPEN);
      snprintf(buf, sizeof(buf), "%u ms", (unsigned)lastMs);
      drawCentered(buf, 30, 2);
      if (newBest) {
        drawCentered("Yeni rekor!", 52);
      } else {
        snprintf(buf, sizeof(buf), "Rekor %u ms", (unsigned)bestMs);
        drawCentered(buf, 52);
      }
      if (in.tap && inState > 500) {
        waitMs = random(1500, 4500);
        setState(WAIT);
      }
      break;

    case EARLY:
      drawMiniPip(64, 22, 40, 30, MP_OUCH);
      drawCentered("Erken!", 44, 2);
      if (in.tap && inState > 500) {
        waitMs = random(1500, 4500);
        setState(WAIT);
      }
      break;
  }
}

void reflexIcon(int cx, int cy) {  // lightning bolt
  canvas.fillTriangle(cx + 4, cy - 13, cx - 7, cy + 2, cx + 1, cy + 2, 1);
  canvas.fillTriangle(cx - 1, cy - 2, cx + 7, cy - 2, cx - 4, cy + 13, 1);
}
