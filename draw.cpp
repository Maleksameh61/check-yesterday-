// drawing with the gpu
#include "draw.h"
#include "window.h"
#include <windows.h>
#include <GL/gl.h>
#include <cstddef>

#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#define GL_STATIC_DRAW 0x88E4
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_CLAMP_TO_EDGE 0x812F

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
void (APIENTRY* glUniform2f)(GLint, float, float);
void (APIENTRY* glUniform3f)(GLint, float, float, float);
void (APIENTRY* glUniform4f)(GLint, float, float, float, float);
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
    LOAD(glUniform2f)
    LOAD(glUniform3f)
    LOAD(glUniform4f)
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
uniform vec2 angles;
out vec3 n;
vec3 rotate(vec3 p) {
    float s = sin(angles.y);
    float c = cos(angles.y);
    p = vec3(p.x, p.y * c + p.z * s, p.z * c - p.y * s);
    s = sin(angles.x);
    c = cos(angles.x);
    return vec3(p.x * c + p.z * s, p.y, p.z * c - p.x * s);
}
void main() {
    n = rotate(normal / size);
    gl_Position = view * vec4(middle + rotate(pos * size), 1.0);
}
)";

const char* pixelCode = R"(#version 330 core
in vec3 n;
uniform vec4 colour;
out vec4 result;
void main() {
    vec3 sun = normalize(vec3(-0.4, 1.0, 0.5));
    float light = 0.45 + 0.55 * max(dot(normalize(n), sun), 0.0);
    result = vec4(colour.rgb * light, colour.a);
}
)";

const char* flatVertexCode = R"(#version 330 core
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 spot;
uniform vec2 screen;
out vec2 s;
void main() {
    s = spot;
    gl_Position = vec4(pos.x / screen.x * 2.0 - 1.0, 1.0 - pos.y / screen.y * 2.0, 0.0, 1.0);
}
)";

const char* flatPixelCode = R"(#version 330 core
in vec2 s;
uniform sampler2D letters;
uniform vec4 colour;
out vec4 result;
void main() {
    result = vec4(colour.rgb, colour.a * texture(letters, s).a);
}
)";

const int LETTER = 64;

GLuint program, flatProgram;
GLuint flatShape, flatBuffer;
GLuint letters;
int letterWidths[95];
bool flat = false;
Model cube;
Vec3 camRight, camUp, camForward;

void addShader(GLuint target, GLenum type, const char* code) {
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
    glAttachShader(target, s);
}

GLuint makeProgram(const char* vertex, const char* pixel) {
    GLuint made = glCreateProgram();
    addShader(made, GL_VERTEX_SHADER, vertex);
    addShader(made, GL_FRAGMENT_SHADER, pixel);
    glLinkProgram(made);
    return made;
}

Model makeModel(const std::vector<float>& numbers) {
    GLuint shape, buffer;
    glGenVertexArrays(1, &shape);
    glBindVertexArray(shape);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, numbers.size() * 4, numbers.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void*)12);
    return {shape, (int)numbers.size() / 6};
}

void makeCube() {
    float a[6] = {-0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f};
    float b[6] = {-0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f};
    std::vector<float> numbers(216);
    int c = 0;

    for (int side = 0; side < 6; side++) {
        int x = side % 3;
        float dir = side < 3 ? 1.0f : -1.0f;
        for (int i = 0; i < 6; i++) {
            numbers[c + x] = dir / 2;
            numbers[c + (x + 1) % 3] = a[i];
            numbers[c + (x + 2) % 3] = b[i];
            numbers[c + 3 + x] = dir;
            c += 6;
        }
    }
    cube = makeModel(numbers);
}

void makeLetters() {
    int w = LETTER * 16;
    int h = LETTER * 6;
    std::vector<unsigned char> grey(w * h);
    std::vector<unsigned char> pixels(w * h * 4, 255);
    paintLetters(grey.data(), letterWidths, LETTER);
    for (int i = 0; i < w * h; i++) pixels[i * 4 + 3] = grey[i];

    for (int y = h - LETTER; y < h; y++) {
        for (int x = w - LETTER; x < w; x++) pixels[(y * w + x) * 4 + 3] = 255;
    }

    glGenTextures(1, &letters);
    glBindTexture(GL_TEXTURE_2D, letters);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenVertexArrays(1, &flatShape);
    glBindVertexArray(flatShape);
    glGenBuffers(1, &flatBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, flatBuffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void*)8);
}

void startDrawing() {
    loadGL();
    program = makeProgram(vertexCode, pixelCode);
    flatProgram = makeProgram(flatVertexCode, flatPixelCode);
    makeCube();
    makeLetters();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void useFlat(bool on) {
    flat = on;
    glUseProgram(on ? flatProgram : program);
    if (on) glDisable(GL_DEPTH_TEST);
    else glEnable(GL_DEPTH_TEST);
}

void aimCamera(const Camera& camera) {
    camForward = normalize(subtract(camera.target, camera.eye));
    camRight = normalize(cross(camForward, {0, 1, 0}));
    camUp = cross(camRight, camForward);
}

void beginFrame(const Camera& camera, Colour background) {
    glDepthMask(GL_TRUE);
    glViewport(0, 0, windowWidth, windowHeight);
    glClearColor(background.r, background.g, background.b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    useFlat(false);
    aimCamera(camera);
    float aspect = (float)windowWidth / windowHeight;
    Mat4 view = multiply(perspective(camera.zoom, aspect, 0.1f, 300), lookFrom(camera.eye, camRight, camUp, camForward));
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, view.n);
}

void drawModel(Model model, Vec3 middle, Vec3 size, Colour colour, float turn, float tilt) {
    if (flat) useFlat(false);
    glDepthMask(colour.a >= 1);
    glUniform3f(glGetUniformLocation(program, "middle"), middle.x, middle.y, middle.z);
    glUniform3f(glGetUniformLocation(program, "size"), size.x, size.y, size.z);
    glUniform2f(glGetUniformLocation(program, "angles"), turn, tilt);
    glUniform4f(glGetUniformLocation(program, "colour"), colour.r, colour.g, colour.b, colour.a);
    glBindVertexArray(model.id);
    glDrawArrays(GL_TRIANGLES, 0, model.points);
}

void drawBox(Vec3 middle, Vec3 size, Colour colour, float turn, float tilt) {
    drawModel(cube, middle, size, colour, turn, tilt);
}

void addFlat(std::vector<float>& numbers, float x, float y, float w, float h, float u1, float v1, float u2, float v2) {
    numbers.insert(numbers.end(), {
        x, y, u1, v1, x + w, y, u2, v1, x + w, y + h, u2, v2,
        x, y, u1, v1, x + w, y + h, u2, v2, x, y + h, u1, v2,
    });
}

void drawFlat(const std::vector<float>& numbers, Colour colour) {
    if (numbers.empty()) return;
    if (!flat) useFlat(true);
    glUniform2f(glGetUniformLocation(flatProgram, "screen"), (float)windowWidth, (float)windowHeight);
    glUniform4f(glGetUniformLocation(flatProgram, "colour"), colour.r, colour.g, colour.b, colour.a);
    glBindVertexArray(flatShape);
    glBindBuffer(GL_ARRAY_BUFFER, flatBuffer);
    glBufferData(GL_ARRAY_BUFFER, numbers.size() * 4, numbers.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)numbers.size() / 4);
}

void drawRect(float x, float y, float width, float height, Colour colour) {
    std::vector<float> numbers;
    addFlat(numbers, x, y, width, height, 15.5f / 16, 5.5f / 6, 15.5f / 16, 5.5f / 6);
    drawFlat(numbers, colour);
}

int letterNumber(char letter) {
    if (letter < 32 || letter > 126) return '?' - 32;
    return letter - 32;
}

void drawText(const std::string& text, float x, float y, float size, Colour colour) {
    std::vector<float> numbers;
    float scale = size / LETTER;
    for (char letter : text) {
        int i = letterNumber(letter);
        float w = letterWidths[i] + 4.0f;
        float u = i % 16 / 16.0f;
        float v = i / 16 / 6.0f;
        addFlat(numbers, x - 2 * scale, y, w * scale, size, u, v, u + w / (LETTER * 16), v + 1 / 6.0f);
        x += letterWidths[i] * scale;
    }
    drawFlat(numbers, colour);
}

float textWidth(const std::string& text, float size) {
    float width = 0;
    for (char letter : text) width += letterWidths[letterNumber(letter)];
    return width * size / LETTER;
}

Vec3 directionThrough(const Camera& camera, float pixelX, float pixelY) {
    aimCamera(camera);
    float aspect = (float)windowWidth / windowHeight;
    float x = (pixelX / windowWidth * 2 - 1) * camera.zoom * aspect;
    float y = (1 - pixelY / windowHeight * 2) * camera.zoom;
    return normalize(add(camForward, add(scale(camRight, x), scale(camUp, y))));
}

bool findOnScreen(const Camera& camera, Vec3 spot, float& pixelX, float& pixelY) {
    aimCamera(camera);
    Vec3 to = subtract(spot, camera.eye);
    float depth = dot(to, camForward);
    if (depth < 0.1f) return false;

    float aspect = (float)windowWidth / windowHeight;
    pixelX = (dot(to, camRight) / depth / camera.zoom / aspect + 1) / 2 * windowWidth;
    pixelY = (1 - dot(to, camUp) / depth / camera.zoom) / 2 * windowHeight;
    return true;
}
