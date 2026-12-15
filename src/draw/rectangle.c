#include "draw/rectangle.h"

void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags)
{
    Polygon2D polygon;
    SpritePoint points[4];
    unsigned colors[4];
    UV uv[4];
    points[0].x = left;
    points[0].y = top;
    points[1].x = right;
    points[1].y = points[0].y;
    points[2].x = points[1].x;
    points[2].y = bottom;
    points[3].x = points[0].x;
    points[3].y = points[2].y;
    polygon.points = points;
    polygon.colors = colors;
    colors[0] = color;
    colors[1] = color;
    colors[2] = color;
    colors[3] = color;
    if (flags & NJD_USE_TEXTURE) {
        polygon.uv = uv;
        uv[0].u = 0;
        uv[0].v = 0;
        uv[1].u = UV_SIDE;
        uv[1].v = 0;
        uv[2].u = UV_SIDE;
        uv[2].v = UV_SIDE;
        uv[3].u = 0;
        uv[3].v = UV_SIDE;
    } else {
        polygon.uv = 0;
    }
    polygon.count = 4;
    njDrawPolygon2D(&polygon, 4, depth, flags);
}
