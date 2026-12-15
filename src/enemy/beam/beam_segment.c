#include "draw/sprites.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/beam/beam.h"
#include "task/draw.h"

/* the SDK's function, declared here to take BeamVertex */
void njDrawPolygon3DEx(BeamVertex *vertices, int count, int trans);

/* the units the sight line runs on past history_index's entry, fading out */
#define BEAM_EXTENSION 50.0F

/* a sight line with SNIPER_HIT draws the first HIT_VERTICES of the strip. one
 * without draws all MISS_VERTICES, the last two fading out past its end */
#define HIT_VERTICES 4
#define MISS_VERTICES 6

#pragma opt_common_subs off
#pragma opt_propagation off
void draw_beam_segment(Task *task)
{
    BeamStrip strip = enemy_beam_vertices;
    Angles rotation;
    Vec3 extension, point;
    Vec3 *end;
    unsigned hit_mask;
    Vec3 *second;

    hit_mask = SNIPER_HIT;
    if (BEAM(task)->owner->flags & hit_mask) {
        end = BEAM_SAMPLE(enemy_history_index);
    } else {
        end = BEAM_SAMPLE(BEAM(task)->history_index);
        extension = *end;
        njSubVector(&extension, &BEAM(task)->origin);
        njUnitVector(&extension);
        extension.x *= BEAM_EXTENSION;
        extension.y *= BEAM_EXTENSION;
        extension.z *= BEAM_EXTENSION;
    }
    /* @bug with the camera's direction below 0.1 on both x and z,
     * aim_toward_vector leaves rotation unset, and the edges' offsets turn by
     * whatever the stack held */
    aim_toward_vector(&rotation, &current_camera.direction, ANGLE_HALF_TURN);
    rotation.x = -rotation.x;
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_y(rotation.y);
    rotate_x(rotation.x);
    njMemCopy(&point, &strip.vertices[0].position, sizeof(Vec3));
    transform_point(&point, &strip.vertices[0].position);
    second = &strip.vertices[1].position;
    njMemCopy(&point, second, sizeof(Vec3));
    transform_point(&point, second);
    njPopMatrixEx();

    strip.vertices[2] = strip.vertices[0];
    strip.vertices[3] = strip.vertices[1];
    njAddVector(&strip.vertices[0].position, &BEAM(task)->origin);
    njAddVector(second, &BEAM(task)->origin);
    njAddVector(&strip.vertices[2].position, end);
    njAddVector(&strip.vertices[3].position, end);
    if (!(BEAM(task)->owner->flags & SNIPER_HIT)) {
        strip.vertices[4] = strip.vertices[2];
        strip.vertices[5] = strip.vertices[3];
        strip.vertices[4].color = BEAM_FADE_COLOR;
        strip.vertices[5].color = BEAM_FADE_COLOR;
        njAddVector(&strip.vertices[4].position, &extension);
        njAddVector(&strip.vertices[5].position, &extension);
    }
    njPopMatrixEx();
    njPushMatrixEx();
    njControl3D(0);
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE);
    if (BEAM(task)->owner->flags & SNIPER_HIT) {
        njDrawPolygon3DEx(strip.vertices, HIT_VERTICES, 1);
    } else {
        njDrawPolygon3DEx(strip.vertices, MISS_VERTICES, 1);
    }
    njPopMatrixEx();
    njPushMatrixEx();
}
