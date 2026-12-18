// List of games and shared game helpers
#pragma once
#include "pip.h"

struct Game {
  const char* name;
  void (*start)();
  void (*update)(float dt);   // update + draw one frame
  void (*icon)(int cx, int cy);
};

extern const Game GAMES[];
extern const int GAME_COUNT;

// ---------- Shared "game over" panel (game_common.cpp) ----------
struct GameOver {
  bool active;
  uint16_t score;
  uint16_t best;
  bool newBest;
  uint32_t at;
};
void gameOverBegin(GameOver& g, uint16_t score, const char* key);
bool gameOverUpdate(GameOver& g);  // draws the panel, true = player wants to play again
void drawScoreTop(uint16_t score);

// ---------- Games ----------
void flappyStart();  void flappyUpdate(float dt);  void flappyIcon(int cx, int cy);
void fluidStart();   void fluidUpdate(float dt);   void fluidIcon(int cx, int cy);
void cookieStart();  void cookieUpdate(float dt);  void cookieIcon(int cx, int cy);
void hopStart();     void hopUpdate(float dt);     void hopIcon(int cx, int cy);
void wallStart();    void wallUpdate(float dt);    void wallIcon(int cx, int cy);
void reflexStart();  void reflexUpdate(float dt);  void reflexIcon(int cx, int cy);
