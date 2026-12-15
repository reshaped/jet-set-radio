/* the includer defines DRAW_TRAIL, TRAIL_TYPE, TRAIL_SCALE and TRAIL_GROWTH.
 * it also names the data this file declares: TRAIL_MODELS, TIP_MODELS,
 * TRAIL_TEXTURE, TRAIL_SPHERE and TRAIL_MATERIAL */
#include "draw/ninja_state.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "textures/lists.h"
#include "draw/material.h"
#include "motion/mesh.h"
#include "collision/query.h"
#include "task/draw.h"
#include "system/member_offset.h"

#define POINT(field, n)                                                        \
    ((Vec3 *)((char *)vec_at(trail, n) + MEMBER_OFFSET(TRAIL_TYPE, field)))

extern Model *TRAIL_MODELS[4], *TIP_MODELS[5];
extern TextureList *TRAIL_TEXTURE;
extern BoundingSphere TRAIL_SPHERE;
extern NinjaMaterial TRAIL_MATERIAL;

void njCnkEasyDrawObject(Model *);

/* short 5 of a model's polygon list holds its texture number below these
 * bits. the models are shared, so each draw writes its own number there */
enum { TRAIL_TEXTURE_FLAGS = 0xc000 };
#define MODEL_TEXTURE(model) ((short *)(model)->mesh->polygons)[5]
/* TRAIL_SPHERE's radius at a size of 1. each segment scales it by its size */
#define TRAIL_SPHERE_RADIUS 3

#pragma opt_common_subs off
#pragma opt_propagation off
/* draw samples first to last - 2 as billboards facing the camera, then the
 * tip at sample last - 1. segment i's size is
 * scales[i] * (TRAIL_SCALE + i * TRAIL_GROWTH), and the tip's
 * TRAIL_SCALE + (last - 1) * TRAIL_GROWTH. TRAIL_MODELS holds two pairs of
 * segment models, and models[i] picks a pair. TIP_MODELS holds a pair for a
 * trail with TRAIL_HIT or TRAIL_BLOCKED, then a pair for any other. each draw
 * takes the model of its pair for the camera's side of the tip's direction.
 * trail->last must be 1 or more unless the trail has TRAIL_FINISHED */
void DRAW_TRAIL(TRAIL_TYPE *trail)
{
    Angles camera, direction;
    int side, i, texture;
    Model *tip;
    float scale;
    int byte;
    char *cursor;
    int last;

    if (trail->flags & TRAIL_FINISHED) {
        return;
    }
    aim_toward_vector(&camera, &current_camera.direction, ANGLE_HALF_TURN);
    camera.x = -camera.x;
    last = -1;
    last = trail->last + last;
    aim_toward_vector(&direction, POINT(directions, last), ANGLE_HALF_TURN);
    if (signed_angle_difference(camera.y, direction.y) < 0) {
        side = 0;
        if (trail->flags & (TRAIL_HIT | TRAIL_BLOCKED)) {
            tip = TIP_MODELS[0];
        } else {
            tip = TIP_MODELS[2];
        }
    } else {
        side = 1;
        if (trail->flags & (TRAIL_HIT | TRAIL_BLOCKED)) {
            tip = TIP_MODELS[1];
        } else {
            tip = TIP_MODELS[3];
        }
    }

    njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
    njSetTexture(TRAIL_TEXTURE);
    scale = TRAIL_SCALE;
    texture = trail->texture;
    TRAIL_SPHERE.radius = TRAIL_SPHERE_RADIUS;
    njPushMatrixEx();
    for (i = 0, cursor = (char *)vec_at(trail, i), byte = i;
         i < trail->last - 1;
         byte += sizeof(float), cursor += sizeof(Vec3), ++i) {
        float size = *(float *)((char *)trail->scales + byte) * scale;
        if (i >= trail->first) {
            NinjaMaterial material = TRAIL_MATERIAL;
            Model *model;
            njPushMatrixEx();
            njTranslateEx((Vec3 *)(cursor + MEMBER_OFFSET(TRAIL_TYPE, points)));
            rotate_y(camera.y);
            rotate_x(camera.x);
            scale_matrix(size, size, size);
            TRAIL_SPHERE.radius = size * TRAIL_SPHERE_RADIUS;
            model = TRAIL_MODELS[trail->models[i] + side];
            MODEL_TEXTURE(model) &= TRAIL_TEXTURE_FLAGS;
            MODEL_TEXTURE(model) |= texture;
            material.alpha = *(float *)((char *)trail->alphas + byte);
            set_constant_material(&material);
            njCnkEasyDrawObject(model);
            njPopMatrixEx();
        }
        scale += TRAIL_GROWTH;
        if (--texture < 0) {
            texture = TRAIL_TEXTURE_FRAMES - 1;
        }
    }

    njTranslateEx(POINT(points, i));
    rotate_y(camera.y);
    rotate_x(camera.x);
    scale_matrix(scale, scale, scale);
    MODEL_TEXTURE(tip) &= TRAIL_TEXTURE_FLAGS;
    MODEL_TEXTURE(tip) |= trail->tip_texture;
    njCnkEasyDrawObject(tip);
    njPopMatrixEx();
}
