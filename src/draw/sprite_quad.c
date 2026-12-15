#include "draw/sprite_quad.h"

void draw_sprite_quad(SpriteQuad *q)
{
    SpriteVertex v[4];
    SpritePoint corner[4], point[4];

    corner[0].x = -q->width * q->pivot_x * q->scale_x;
    corner[0].y = -q->height * q->pivot_y * q->scale_y;
    corner[1].x = -q->width * q->pivot_x * q->scale_x;
    corner[1].y = q->height * (1 - q->pivot_y) * q->scale_y;
    corner[2].x = q->width * (1 - q->pivot_x) * q->scale_x;
    corner[2].y = -q->height * q->pivot_y * q->scale_y;
    corner[3].x = q->width * (1 - q->pivot_x) * q->scale_x;
    corner[3].y = q->height * (1 - q->pivot_y) * q->scale_y;
    if (q->angle) {
        rotate_sprite_point(&point[0], &corner[0], q->angle);
        rotate_sprite_point(&point[1], &corner[1], q->angle);
        rotate_sprite_point(&point[2], &corner[2], q->angle);
        rotate_sprite_point(&point[3], &corner[3], q->angle);
    } else {
        point[0] = corner[0];
        point[1] = corner[1];
        point[2] = corner[2];
        point[3] = corner[3];
    }

    point[0].x = q->width * q->pivot_x * q->scale_x + q->x + point[0].x;
    point[0].y = q->height * q->pivot_y * q->scale_y + q->y + point[0].y;
    point[1].x = q->width * q->pivot_x * q->scale_x + q->x + point[1].x;
    point[1].y = q->height * q->pivot_y * q->scale_y + q->y + point[1].y;
    point[2].x = q->width * q->pivot_x * q->scale_x + q->x + point[2].x;
    point[2].y = q->height * q->pivot_y * q->scale_y + q->y + point[2].y;
    point[3].x = q->width * q->pivot_x * q->scale_x + q->x + point[3].x;
    point[3].y = q->height * q->pivot_y * q->scale_y + q->y + point[3].y;

    v[0].x = point[0].x;
    v[0].y = point[0].y;
    v[0].z = -1.0F / q->depth;
    v[0].u = q->u0;
    v[0].v = q->v0;
    v[0].col = q->colors[0];
    v[1].x = point[1].x;
    v[1].y = point[1].y;
    v[1].z = -1.0F / q->depth;
    v[1].u = q->u0;
    v[1].v = q->v1;
    v[1].col = q->colors[1];
    v[2].x = point[2].x;
    v[2].y = point[2].y;
    v[2].z = -1.0F / q->depth;
    v[2].u = q->u1;
    v[2].v = q->v0;
    v[2].col = q->colors[2];
    v[3].x = point[3].x;
    v[3].y = point[3].y;
    v[3].z = -1.0F / q->depth;
    v[3].u = q->u1;
    v[3].v = q->v1;
    v[3].col = q->colors[3];
    flip_sprite_uv(v, q->flags);
    njSetTextureNum(q->texture);
    njDrawTexture(v, 4, njGetTextureNumG(), 1);
}
