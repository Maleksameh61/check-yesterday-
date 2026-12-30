// the chess board
#include "window.h"
#include "draw.h"
#include <cmath>
#include <string>

Colour green = {0.18f, 0.35f, 0.27f};
Colour wood = {0.42f, 0.28f, 0.17f};
Colour light = {0.93f, 0.80f, 0.57f};
Colour dark = {0.55f, 0.35f, 0.21f};
Colour gold = {0.96f, 0.72f, 0.18f};

Camera camera = {{4, 11.5f, 14}, {4, 0, 4.3f}};

int mouseRow = -1, mouseCol = -1;
int pickedRow = -1, pickedCol = -1;

void findSquare() {
    mouseRow = -1;
    mouseCol = -1;

    Vec3 dir = directionThrough(camera, mouse.x, mouse.y);
    if (dir.y >= 0) return;

    float dist = -camera.eye.y / dir.y;
    int row = (int)floor(camera.eye.z + dir.z * dist);
    int col = (int)floor(camera.eye.x + dir.x * dist);

    if (row >= 0 && row < 8 && col >= 0 && col < 8) {
        mouseRow = row;
        mouseCol = col;
    }
}

void click() {
    pickedRow = mouseRow;
    pickedCol = mouseCol;

    std::string title = "Check Yesterday";
    if (pickedRow != -1) {
        title += " - ";
        title += (char)('a' + pickedCol);
        title += (char)('8' - pickedRow);
    }
    setWindowTitle(title.c_str());
}

void drawBoard() {
    drawBox({4, -0.3f, 4}, {8.6f, 0.4f, 8.6f}, wood);

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Colour c = dark;
            if ((row + col) % 2 == 0) c = light;
            if (row == pickedRow && col == pickedCol) c = gold;
            if (row == mouseRow && col == mouseCol) {
                c.r = c.r * 0.75f + 0.25f;
                c.g = c.g * 0.75f + 0.25f;
                c.b = c.b * 0.75f + 0.25f;
            }
            drawBox({col + 0.5f, -0.05f, row + 0.5f}, {1, 0.1f, 1}, c);
        }
    }
}

void setup() {
    startDrawing();
}

void loop(float seconds) {
    findSquare();
    if (mouse.clicked) click();

    beginFrame(camera, green);
    drawBoard();
}
