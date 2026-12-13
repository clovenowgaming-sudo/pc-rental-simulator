#include "model.h"

static void pushTri(VertexList& out, Vec3 a, Vec3 b, Vec3 c, Vec3 col) {
    out.push_back({a.x, a.y, a.z, col.x, col.y, col.z});
    out.push_back({b.x, b.y, b.z, col.x, col.y, col.z});
    out.push_back({c.x, c.y, c.z, col.x, col.y, col.z});
}

static void pushQuad(VertexList& out, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 col) {
    pushTri(out, a, b, c, col);
    pushTri(out, a, c, d, col);
}

void AddBox(VertexList& out, const Vec3& c, const Vec3& size, const Vec3& color) {
    float hx = size.x * 0.5f, hy = size.y * 0.5f, hz = size.z * 0.5f;
    Vec3 p[8] = {
        {c.x - hx, c.y - hy, c.z - hz}, {c.x + hx, c.y - hy, c.z - hz},
        {c.x + hx, c.y + hy, c.z - hz}, {c.x - hx, c.y + hy, c.z - hz},
        {c.x - hx, c.y - hy, c.z + hz}, {c.x + hx, c.y - hy, c.z + hz},
        {c.x + hx, c.y + hy, c.z + hz}, {c.x - hx, c.y + hy, c.z + hz},
    };
    Vec3 top    = color * 1.15f;
    Vec3 bottom = color * 0.55f;
    Vec3 front  = color * 1.0f;
    Vec3 back   = color * 0.7f;
    Vec3 left   = color * 0.8f;
    Vec3 right  = color * 0.9f;

    pushQuad(out, p[0], p[1], p[2], p[3], front);
    pushQuad(out, p[5], p[4], p[7], p[6], back);
    pushQuad(out, p[4], p[0], p[3], p[7], left);
    pushQuad(out, p[1], p[5], p[6], p[2], right);
    pushQuad(out, p[3], p[2], p[6], p[7], top);
    pushQuad(out, p[4], p[5], p[1], p[0], bottom);
}

void AddFloorQuad(VertexList& out, float cx, float cz, float w, float d, float y, const Vec3& color) {
    float hw = w * 0.5f, hd = d * 0.5f;
    Vec3 a{cx - hw, y, cz - hd}, b{cx + hw, y, cz - hd}, cc{cx + hw, y, cz + hd}, dd{cx - hw, y, cz + hd};
    pushQuad(out, a, b, cc, dd, color);
}

void AddRect2D(VertexList& out, float x, float y, float w, float h, const Vec3& color) {
    Vec3 a{x, y, 0}, b{x + w, y, 0}, c{x + w, y + h, 0}, d{x, y + h, 0};
    pushQuad(out, a, b, c, d, color);
}

// segment order: a(top) b(top-right) c(bottom-right) d(bottom) e(bottom-left) f(top-left) g(middle)
static const bool DIGIT_SEG[10][7] = {
    {1,1,1,1,1,1,0}, // 0
    {0,1,1,0,0,0,0}, // 1
    {1,1,0,1,1,0,1}, // 2
    {1,1,1,1,0,0,1}, // 3
    {0,1,1,0,0,1,1}, // 4
    {1,0,1,1,0,1,1}, // 5
    {1,0,1,1,1,1,1}, // 6
    {1,1,1,0,0,0,0}, // 7
    {1,1,1,1,1,1,1}, // 8
    {1,1,1,1,0,1,1}, // 9
};

void AddDigit2D(VertexList& out, int digit, float x, float y, float size, const Vec3& color) {
    if (digit < 0 || digit > 9) return;
    float t = size * 0.18f;
    float w = size * 0.6f;
    const bool* s = DIGIT_SEG[digit];
    if (s[0]) AddRect2D(out, x + t, y, w - 2 * t, t, color);                       // a
    if (s[1]) AddRect2D(out, x + w - t, y, t, size * 0.5f, color);                 // b
    if (s[2]) AddRect2D(out, x + w - t, y + size * 0.5f, t, size * 0.5f, color);   // c
    if (s[3]) AddRect2D(out, x + t, y + size - t, w - 2 * t, t, color);            // d
    if (s[4]) AddRect2D(out, x, y + size * 0.5f, t, size * 0.5f, color);           // e
    if (s[5]) AddRect2D(out, x, y, t, size * 0.5f, color);                        // f
    if (s[6]) AddRect2D(out, x + t, y + size * 0.5f - t * 0.5f, w - 2 * t, t, color); // g
}

void AddNumber2D(VertexList& out, long value, float rightX, float y, float size, const Vec3& color) {
    bool neg = value < 0;
    if (neg) value = -value;
    char buf[24];
    int n = 0;
    if (value == 0) buf[n++] = '0';
    while (value > 0 && n < 23) { buf[n++] = char('0' + (value % 10)); value /= 10; }

    float spacing = size * 0.75f;
    float x = rightX - spacing;
    for (int i = 0; i < n; i++) {
        AddDigit2D(out, buf[i] - '0', x, y, size, color);
        x -= spacing;
    }
    if (neg) AddRect2D(out, x + spacing * 0.25f, y + size * 0.45f, spacing * 0.5f, size * 0.1f, color);
}
