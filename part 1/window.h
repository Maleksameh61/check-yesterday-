//the windows stuff
#pragma once

struct Mouse {
    float x, y;
    bool clicked;
};

extern int windowWidth;
extern int windowHeight;
extern Mouse mouse;

void setWindowTitle(const char* text);
void stopWithError(const char* text);

void setup();
void loop(float seconds);
