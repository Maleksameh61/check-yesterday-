//talking to windows
#include "window.h"
#include <windows.h>
#include <windowsx.h>
#include <gl/gl.h>
#include <cstring>

int windowWidth = 1200;
int windowHeight = 760;
Mouse mouse = {};
bool held[256];
bool pressed[256];
std::string typed;

static HWND window;
static bool running = true;
static bool locked = false;

void setWindowTitle(const char* text) {
    SetWindowTextA(window, text);
}

void stopWithError(const char* text) {
    MessageBoxA(window, text, "something went wrong", MB_ICONERROR);
    ExitProcess(1);
}

static POINT middleOfWindow() {
    POINT p = {windowWidth / 2, windowHeight / 2};
    ClientToScreen(window, &p);
    return p;
}

void lockMouse(bool on) {
    if (on == locked) return;
    locked = on;
    ShowCursor(!on);
    POINT p = middleOfWindow();
    if (GetForegroundWindow() == window) SetCursorPos(p.x, p.y);
}

static void readLockedMouse() {
    mouse.moveX = 0;
    mouse.moveY = 0;
    if (!locked || GetForegroundWindow() != window) return;

    POINT now;
    POINT p = middleOfWindow();
    GetCursorPos(&now);
    mouse.moveX = (float)(now.x - p.x);
    mouse.moveY = (float)(now.y - p.y);
    SetCursorPos(p.x, p.y);
}

void paintLetters(unsigned char* pixels, int* widths, int size) {
    int w = size * 16;
    int h = size * 6;
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;

    unsigned char* paper;
    HDC pen = CreateCompatibleDC(nullptr);
    HBITMAP picture = CreateDIBSection(pen, &info, DIB_RGB_COLORS, (void**)&paper, nullptr, 0);
    HFONT font = CreateFontA(-size * 3 / 4, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, 0, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
    SelectObject(pen, picture);
    SelectObject(pen, font);
    SetTextColor(pen, RGB(255, 255, 255));
    SetBkMode(pen, TRANSPARENT);

    for (int i = 0; i < 95; i++) {
        char letter = (char)(32 + i);
        SIZE s;
        GetTextExtentPoint32A(pen, &letter, 1, &s);
        widths[i] = s.cx;
        TextOutA(pen, i % 16 * size + 2, i / 16 * size, &letter, 1);
    }
    GdiFlush();
    for (int i = 0; i < w * h; i++) pixels[i] = paper[i * 4];

    DeleteDC(pen);
    DeleteObject(picture);
    DeleteObject(font);
}

static LRESULT CALLBACK onMessage(HWND target, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_DESTROY) {
        running = false;
        return 0;
    }
    if (message == WM_SIZE && LOWORD(l) > 0 && HIWORD(l) > 0) {
        windowWidth = LOWORD(l);
        windowHeight = HIWORD(l);
        return 0;
    }
    if (message == WM_KILLFOCUS) {
        memset(held, 0, sizeof(held));
        mouse.held = false;
        mouse.right = false;
        return 0;
    }

    if (message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN) {
        mouse.x = (float)GET_X_LPARAM(l);
        mouse.y = (float)GET_Y_LPARAM(l);
    }
    if (message == WM_LBUTTONDOWN) {
        mouse.clicked = true;
        mouse.held = true;
        SetCapture(window);
    }
    if (message == WM_LBUTTONUP) {
        mouse.held = false;
        ReleaseCapture();
    }
    if (message == WM_RBUTTONDOWN) mouse.right = true;
    if (message == WM_RBUTTONUP) mouse.right = false;
    if (message == WM_MOUSEWHEEL) mouse.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.0f;

    if (message == WM_KEYDOWN && w < 256) {
        if (!held[w]) pressed[w] = true;
        held[w] = true;
    }
    if (message == WM_KEYUP && w < 256) held[w] = false;
    if (message == WM_CHAR && w >= 32 && w < 127) typed += (char)w;

    return DefWindowProcA(target, message, w, l);
}

static void openWindow(HINSTANCE program) {
    SetProcessDPIAware();
    WNDCLASSA kind = {};
    kind.style = CS_OWNDC;
    kind.lpfnWndProc = onMessage;
    kind.hInstance = program;
    kind.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    kind.lpszClassName = "CheckYesterday";
    RegisterClassA(&kind);

    RECT size = {0, 0, windowWidth, windowHeight};
    AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);
    window = CreateWindowA(
        "CheckYesterday", "Check Yesterday", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
        nullptr, nullptr, program, nullptr);
    if (window == nullptr) stopWithError("could not open a window.");
}

static PIXELFORMATDESCRIPTOR wantedFormat() {
    PIXELFORMATDESCRIPTOR wanted = {};
    wanted.nSize = sizeof(wanted);
    wanted.nVersion = 1;
    wanted.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    wanted.iPixelType = PFD_TYPE_RGBA;
    wanted.cColorBits = 32;
    wanted.cDepthBits = 24;
    return wanted;
}

typedef BOOL(WINAPI* ChooseSmooth)(HDC, const int*, const float*, UINT, int*, UINT*);

static int findSmoothFormat() {
    HWND test = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, nullptr, nullptr);
    HDC screen = GetDC(test);
    PIXELFORMATDESCRIPTOR wanted = wantedFormat();
    int format = ChoosePixelFormat(screen, &wanted);
    SetPixelFormat(screen, format, &wanted);
    HGLRC context = wglCreateContext(screen);
    wglMakeCurrent(screen, context);

    int list[] = {0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2014, 32, 0x2022, 24, 0x2041, 1, 0x2042, 4, 0};
    int found = 0;
    UINT count = 0;
    ChooseSmooth choose = (ChooseSmooth)wglGetProcAddress("wglChoosePixelFormatARB");
    if (choose && choose(screen, list, nullptr, 1, &found, &count) && count > 0) format = found;

    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(context);
    ReleaseDC(test, screen);
    DestroyWindow(test);
    return format;
}

static HDC startOpenGL() {
    int format = findSmoothFormat();
    HDC screen = GetDC(window);
    PIXELFORMATDESCRIPTOR wanted = wantedFormat();
    SetPixelFormat(screen, format, &wanted);

    HGLRC context = wglCreateContext(screen);
    if (context == nullptr) stopWithError("Could not start OpenGL.");
    wglMakeCurrent(screen, context);
    return screen;
}

int WINAPI WinMain(HINSTANCE program, HINSTANCE, LPSTR, int) {
    openWindow(program);
    HDC screen = startOpenGL();
    setup();

    LARGE_INTEGER ticksPerSecond, before, now;
    QueryPerformanceFrequency(&ticksPerSecond);
    QueryPerformanceCounter(&before);

    while (running) {
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        readLockedMouse();

        QueryPerformanceCounter(&now);
        float seconds = (float)(now.QuadPart - before.QuadPart) / (float)ticksPerSecond.QuadPart;
        before = now;
        if (seconds > 0.1f) seconds = 0.1f;

        loop(seconds);
        mouse.clicked = false;
        mouse.wheel = 0;
        memset(pressed, 0, sizeof(pressed));
        typed.clear();
        SwapBuffers(screen);
        Sleep(1);
    }
    return 0;
}
