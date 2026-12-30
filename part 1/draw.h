// the drawings
#pragma once
#include "maths.h"

struct Colour {
  float r, g, b; 
};

struct Camera {
  Vec3 eye;    
  Vec3 target; 
};

void startDrawing();
void beginFrame(const Camera& camera, Colour background);
void drawBox(Vec3 middle, Vec3 size, Colour colour);

Vec3 directionThrough(const Camera& camera, float pixelX, float pixelY);
