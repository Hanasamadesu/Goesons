#pragma once

#include <cmath>

namespace math3d {

// Column-major 4x4 matrix matching OpenGL ES layout
struct Mat4 {
    float m[16] = {};
};

inline Mat4 identity() {
    Mat4 out;
    out.m[0] = 1.0f;
    out.m[5] = 1.0f;
    out.m[10] = 1.0f;
    out.m[15] = 1.0f;
    return out;
}

inline Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 out;
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            out.m[c * 4 + r] =
                a.m[0 * 4 + r] * b.m[c * 4 + 0] +
                a.m[1 * 4 + r] * b.m[c * 4 + 1] +
                a.m[2 * 4 + r] * b.m[c * 4 + 2] +
                a.m[3 * 4 + r] * b.m[c * 4 + 3];
        }
    }
    return out;
}

inline Mat4 perspective(float fovy_rad, float aspect, float znear, float zfar) {
    const float f = 1.0f / std::tan(fovy_rad * 0.5f);
    Mat4 out;
    out.m[0] = f / (aspect > 0.0f ? aspect : 1.0f);
    out.m[5] = f;
    out.m[10] = (zfar + znear) / (znear - zfar);
    out.m[11] = -1.0f;
    out.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return out;
}

inline Mat4 translate(float x, float y, float z) {
    Mat4 out = identity();
    out.m[12] = x;
    out.m[13] = y;
    out.m[14] = z;
    return out;
}

inline Mat4 rotateX(float angle_rad) {
    const float c = std::cos(angle_rad);
    const float s = std::sin(angle_rad);
    Mat4 out = identity();
    out.m[5] = c;
    out.m[6] = s;
    out.m[9] = -s;
    out.m[10] = c;
    return out;
}

inline Mat4 rotateY(float angle_rad) {
    const float c = std::cos(angle_rad);
    const float s = std::sin(angle_rad);
    Mat4 out = identity();
    out.m[0] = c;
    out.m[2] = -s;
    out.m[8] = s;
    out.m[10] = c;
    return out;
}

}  // namespace math3d
