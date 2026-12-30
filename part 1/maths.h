// the math for the 3d models and figures
#pragma once
#include <cmath>

struct Vec3 {
    float x, y, z;
};

inline Vec3 add(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 subtract(Vec3 a, Vec3 b) {
   return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 scale(Vec3 a, float amount) {
    return {a.x * amount, a.y * amount, a.z * amount};
}

inline float dot (Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline Vec3 normalize(Vec3 a) {
    float length = std::sqrt(dot(a, a));
    return scale(a, 1.0f / length);
}

struct Mat4 {
    float n[16];
};

inline Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 result;
    for (int column = 0; column < 4; column++) {
        for (int row = 0; row < 4; row++) {
            float total = 0;
            for (int i = 0; i < 4; i++) {
                total+= a.n[i * 4 + row] * b.n[column * 4 + i];
            }
            result.n[column * 4 + row] = total;
        }
    }
    return result;
}

inline Mat4 perspective(float halfHeight, float aspect, float nearest, float furthest) {
    float depth = nearest - furthest;
    return {
        1.0f / (halfHeight * aspect), 0, 0, 0,
        0, 1.0f / halfHeight, 0, 0,
        0, 0, (nearest + furthest) / depth, -1,
        0, 0, 2 * nearest * furthest / depth, 0,
    };
}

inline Mat4 lookFrom(Vec3 eye, Vec3 right, Vec3 up, Vec3 forward) {
    return {
        right.x, up.x, -forward.x, 0,
        right.y, up.y, -forward.y, 0,
        right.z, up.z, -forward.z, 0,
        -dot(right, eye), -dot(up, eye), dot(forward, eye), 1,
    };
}
