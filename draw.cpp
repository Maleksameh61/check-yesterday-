// drawing with the gpu
#include "draw.h"
#include "window.h"
#include <windows.h>
#include <GL/gl.h>
#include <cstddef>

#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81

GLuint (APIENTRY* glCreateShader)(GLenum);
void (APIENTRY* glShaderSource)(GLuint, GLsizei, const char**, const GLint*);
void (APIENTRY* glCompileShader)(GLuint);
void (APIENTRY* glGetShaderiv)(GLuint, GLenum, GLint*);
void (APIENTRY* glGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, char*);
GLuint (APIENTRY* glCreateProgram)();
void (APIENTRY* glAttachShader)(GLuint, GLuint);
void (APIENTRY* glLinkProgram)(GLuint);
void (APIENTRY* glUseProgram)(GLuint);
GLint (APIENTRY* glGetUniformLocation)(GLuint, const char*);
void (APIENTRY* glUniform3f)(GLint, float, float, float);
void (APIENTRY* glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const float*);
void (APIENTRY* glGenVertexArrays)(GLsizei, GLuint*);
void (APIENTRY* glBindVertexArray)(GLuint);
void (APIENTRY* glGenBuffers)(GLsizei, GLuint*);
void (APIENTRY* glBindBuffer)(GLenum, GLuint);
void (APIENTRY* glBufferData)(GLenum, ptrdiff_t, const void*, GLenum);
void (APIENTRY* glEnableVertexAttribArray)(GLuint);
void (APIENTRY* glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);

#define LOAD(f) f = (decltype(f))wglGetProcAddress(#f); if (!f) stopWithError(#f);

void loadGL() {
    LOAD(glCreateShader)
    LOAD(glShaderSource)
    LOAD(glCompileShader)
    LOAD(glGetShaderiv)
    LOAD(glGetShaderInfoLog)
    LOAD(glCreateProgram)
    LOAD(glAttachShader)
    LOAD(glLinkProgram)
    LOAD(glUseProgram)
    LOAD(glGetUniformLocation)
    LOAD(glUniform3f)
    LOAD(glUniformMatrix4fv)
    LOAD(glGenVertexArrays)
    LOAD(glBindVertexArray)
    LOAD(glGenBuffers)
    LOAD(glBindBuffer)
    LOAD(glBufferData)
    LOAD(glEnableVertexAttribArray)
    LOAD(glVertexAttribPointer)
}

const char* vertexCode = R"(#version 330 core
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
uniform mat4 view;
uniform vec3 middle;
uniform vec3 size;
out vec3 n;
void main() {
    n = normal;
    gl_Position = view * vec4(middle + pos * size, 1.0);
}
)";

const char* pixelCode = R"(#version 330 core
in vec3 n;
uniform vec3 colour;
out vec4 result;
void main() {
    vec3 sun = normalize(vec3(-0.4, 1.0, 0.5));
    float light = 0.45 + 0.55 * max(dot(normalize(n), sun), 0.0);
    result = vec4(colour * light, 1.0);
}
)";

GLuint program;
float zoom = 0.36f;
Vec3 camRight, camUp, camForward;

void addShader(GLenum type, const char* code) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &code, nullptr);
    glCompileShader(s);

    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char error[1000];
        glGetShaderInfoLog(s, 1000, nullptr, error);
        stopWithError(error);
    }
    glAttachShader(program, s);
}

void makeCube() {
    float a[6] = {-0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f};
    float b[6] = {-0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f};
    float cube[216] = {};
    int c = 0;

    for (int side = 0; side < 6; side++) {
        int x = side % 3;
        float dir = side < 3 ? 1.0f : -1.0f;
        for (int i = 0; i < 6; i++) {
            cube[c + x] = dir / 2;
            cube[c + (x + 1) % 3] = a[i];
            cube[c + (x + 2) % 3] = b[i];
            cube[c + 3 + x] = dir;
            c += 6;
        }
    }

    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube), cube, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void*)12);
}

void startDrawing() {
    loadGL();
    program = glCreateProgram();
    addShader(GL_VERTEX_SHADER, vertexCode);
    addShader(GL_FRAGMENT_SHADER, pixelCode);
    glLinkProgram(program);
    glUseProgram(program);
    makeCube();
    glEnable(GL_DEPTH_TEST);
}

void aimCamera(const Camera& camera) {
    camForward = normalize(subtract(camera.target, camera.eye));
    camRight = normalize(cross(camForward, {0, 1, 0}));
    camUp = cross(camRight, camForward);
}

void beginFrame(const Camera& camera, Colour background) {
    glViewport(0, 0, windowWidth, windowHeight);
    glClearColor(background.r, background.g, background.b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    aimCamera(camera);
    float aspect = (float)windowWidth / windowHeight;
    Mat4 view = multiply(perspective(zoom, aspect, 0.1f, 300), lookFrom(camera.eye, camRight, camUp, camForward));
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, view.n);
}

Vec3 directionThrough(const Camera& camera, float pixelX, float pixelY) {
    aimCamera(camera);
    float aspect = (float)windowWidth / windowHeight;
    float x = (pixelX / windowWidth * 2 - 1) * zoom * aspect;
    float y = (1 - pixelY / windowHeight * 2) * zoom;
    return normalize(add(camForward, add(scale(camRight, x), scale(camUp, y))));
}

void drawBox(Vec3 middle, Vec3 size, Colour colour) {
    glUniform3f(glGetUniformLocation(program, "middle"), middle.x, middle.y, middle.z);
    glUniform3f(glGetUniformLocation(program, "size"), size.x, size.y, size.z);
    glUniform3f(glGetUniformLocation(program, "colour"), colour.r, colour.g, colour.b);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}
