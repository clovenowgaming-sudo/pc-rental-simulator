#pragma once
#include <cmath>

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() {}
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
};

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// column-major 4x4, OpenGL convention: m[col*4+row]
struct Mat4 {
    float m[16];

    static Mat4 identity() {
        Mat4 r{};
        for (int i = 0; i < 16; i++) r.m[i] = 0.0f;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    static Mat4 multiply(const Mat4& a, const Mat4& b) {
        Mat4 r{};
        for (int col = 0; col < 4; col++) {
            for (int row = 0; row < 4; row++) {
                float sum = 0.0f;
                for (int k = 0; k < 4; k++)
                    sum += a.m[k * 4 + row] * b.m[col * 4 + k];
                r.m[col * 4 + row] = sum;
            }
        }
        return r;
    }

    static Mat4 perspective(float fovyRad, float aspect, float nearZ, float farZ) {
        Mat4 r{};
        for (int i = 0; i < 16; i++) r.m[i] = 0.0f;
        float f = 1.0f / std::tan(fovyRad * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (farZ + nearZ) / (nearZ - farZ);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
        return r;
    }

    static Mat4 ortho(float l, float rr, float b, float t, float n, float f) {
        Mat4 r = identity();
        r.m[0] = 2.0f / (rr - l);
        r.m[5] = 2.0f / (t - b);
        r.m[10] = -2.0f / (f - n);
        r.m[12] = -(rr + l) / (rr - l);
        r.m[13] = -(t + b) / (t - b);
        r.m[14] = -(f + n) / (f - n);
        return r;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 f = center - eye;
        float fl = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
        f = Vec3(f.x / fl, f.y / fl, f.z / fl);

        Vec3 s(f.y * up.z - f.z * up.y, f.z * up.x - f.x * up.z, f.x * up.y - f.y * up.x);
        float sl = std::sqrt(s.x * s.x + s.y * s.y + s.z * s.z);
        s = Vec3(s.x / sl, s.y / sl, s.z / sl);

        Vec3 u(s.y * f.z - s.z * f.y, s.z * f.x - s.x * f.z, s.x * f.y - s.y * f.x);

        Mat4 r = identity();
        r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
        r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -(s.x * eye.x + s.y * eye.y + s.z * eye.z);
        r.m[13] = -(u.x * eye.x + u.y * eye.y + u.z * eye.z);
        r.m[14] = (f.x * eye.x + f.y * eye.y + f.z * eye.z);
        return r;
    }
};
