// Shared things every part of Pip uses
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

// ---------- Screen ----------
constexpr int W = 128;
constexpr int H = 64;
extern GFXcanvas1 canvas;  // everything is drawn here first, main.cpp sends it to the OLED

// ---------- Time ----------
extern uint32_t now;  // millis() at the start of this frame

// ---------- Input (filled in by main.cpp every frame) ----------
struct Input {
  bool touch;       // finger is on the sensor
  bool tap;         // finger touched this frame
  bool release;     // finger lifted this frame
  uint32_t holdMs;  // how long the finger has been on the sensor
  float tiltX;      // gravity on the screen, -1..1  (upright = 0, 1)
  float tiltY;
  float tiltZ;
  float jolt;       // how hard Pip is being moved (0 = still)
};
extern Input in;
extern bool mpuOk;

// ---------- Upright face (main.cpp) ----------
extern float uprightSpin;  // how fast Pip is being turned (rad/s)

// ---------- Switching between face / menu / games ----------
void goToFace();
void goToMenu();
void startGame(int index);

// ---------- Helpers ----------
float approach(float current, float target, float speed, float dt);
float frand(float a, float b);
void drawCentered(const char* text, int y, uint8_t size = 1);

enum MiniPipExpr : uint8_t { MP_OPEN, MP_BLINK, MP_HAPPY, MP_OUCH, MP_WIDE };
void drawMiniPip(int cx, int cy, int w, int h, MiniPipExpr expr, float lookX = 0);
void drawSmallHeart(int cx, int cy);

// ---------- Best scores (kept in flash, survive power off) ----------
uint16_t loadBest(const char* key, uint16_t fallback = 0);
void saveBest(const char* key, uint16_t value);

// ---------- Face (face.cpp) ----------
void faceEnter(bool happy);
void faceUpdate(float dt);

// ---------- Menu (menu.cpp) ----------
void menuEnter();
void menuUpdate(float dt);
