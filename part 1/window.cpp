//talking to windows
#include "window.h"
#include <windows.h>
#include <windowsx.h>
#include <gl/gl.h>

int windowWidth = 1200;
int windowHeight = 760;
Mouse mouse = {0, 0, false};

static HWND window;
static bool running=true;

void setWindowTitle(const char* text) {
    SetWindowTextA(window , text);
}

void stopWithError(const char* text) {
    MessageBoxA(window, text, "something went wrong", MB_ICONERROR);
    ExitProcess(1);
}

static  LRESULT CALLBACK onMessage( HWND target, UINT message, WPARAM w, LPARAM l) {
 if (message == WM_DESTROY) {
    running = false;
    return 0;
 }
 if (message == WM_SIZE && LOWORD(l) > 0 && HIWORD(l) > 0) {
    windowWidth = LOWORD(l);
    windowHeight = HIWORD(l);
    return 0;
 }
 if (message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN) {
    mouse.x = (float)GET_X_LPARAM(l);
    mouse.y = (float)GET_Y_LPARAM(l);
    if (message == WM_LBUTTONDOWN)  mouse.clicked = true;
    return 0;
 }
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
        "CheckYesterday", "CheckYesterday", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left, size.bottom - size.top,
        nullptr, nullptr, program, nullptr);
    if (window == nullptr) stopWithError("could not open a window.");
}

static HDC startOpenGL() { 
    HDC screen = GetDC(window);
    PIXELFORMATDESCRIPTOR wanted = {};
    wanted.nSize = sizeof(wanted);
    wanted.nVersion = 1;
    wanted.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    wanted.iPixelType = PFD_TYPE_RGBA;
    wanted.cColorBits = 32;
    wanted.cDepthBits = 24;
    SetPixelFormat(screen, ChoosePixelFormat(screen, &wanted), &wanted);

    HGLRC context = wglCreateContext(screen);if (context == nullptr) stopWithError("Could not start OpenGL.");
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

    QueryPerformanceCounter(&now);
    float seconds = (float)(now.QuadPart - before.QuadPart) / (float)ticksPerSecond.QuadPart;
    before = now;

    loop(seconds);
    mouse.clicked = false;
    SwapBuffers(screen); 
    Sleep(1);            
  }
  return 0;
}
