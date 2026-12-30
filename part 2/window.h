//the windows stuff
#pragma once
#include <string>

struct Mouse {
    float x, y;
    bool clicked;
    bool held;
    bool right;
    float moveX, moveY;
    float wheel;
};

extern int windowWidth;
extern int windowHeight;
extern Mouse mouse;
extern bool held[256];
extern bool pressed[256];
extern std::string typed;

void setWindowTitle(const char* text);
void stopWithError(const char* text);
void lockMouse(bool on);
void paintLetters(unsigned char* pixels, int* widths, int size);

void setup();
void loop(float seconds);

