#pragma once
#include <vector>
#include "mathutil.h"

struct Vertex {
    float x, y, z;
    float r, g, b;
};

using VertexList = std::vector<Vertex>;

// Axis-aligned box centered at `center`, full size `size`. Faces are pre-shaded
// (top brightest, bottom darkest) to fake lighting without a real light pass.
void AddBox(VertexList& out, const Vec3& center, const Vec3& size, const Vec3& color);

// Flat quad on the XZ plane (floor tile) at height y.
void AddFloorQuad(VertexList& out, float cx, float cz, float w, float d, float y, const Vec3& color);

// Screen-space (pixel) rectangle for HUD, top-left origin, y-down.
void AddRect2D(VertexList& out, float x, float y, float w, float h, const Vec3& color);

// One 7-segment digit (0-9) at pixel position (x,y) top-left, `size` = digit height.
void AddDigit2D(VertexList& out, int digit, float x, float y, float size, const Vec3& color);

// Right-aligned number, rightmost digit ends at pixel x = rightX.
void AddNumber2D(VertexList& out, long value, float rightX, float y, float size, const Vec3& color);
