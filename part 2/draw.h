// the drawings
#pragma once
#include "maths.h"
#include <string>
#include <vector>

struct Colour {
    float r, g, b;
    float a = 1;
};

struct Camera {
    Vec3 eye;
    Vec3 target;
    float zoom = 0.36f;
};

struct Model {
    unsigned int id;
    int points;
};

void startDrawing();
void beginFrame(const Camera& camera, Colour background);

Model makeModel(const std::vector<float>& numbers);
void drawModel(Model model, Vec3 middle, Vec3 size, Colour colour, float turn = 0, float tilt = 0);
void drawBox(Vec3 middle, Vec3 size, Colour colour, float turn = 0, float tilt = 0);

void drawRect(float x, float y, float width, float height, Colour colour);
void drawText(const std::string& text, float x, float y, float size, Colour colour);
float textWidth(const std::string& text, float size);

Vec3 directionThrough(const Camera& camera, float pixelX, float pixelY);
bool findOnScreen(const Camera& camera, Vec3 spot, float& pixelX, float& pixelY);