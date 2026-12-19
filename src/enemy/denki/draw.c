#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "enemy/denki/denki.h"
#include "system/member_offset.h"
#include "motion/shadow.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* NAME_PAIR(index, bytes) is &names[index] moved on by bytes.
 * DETAIL_VALUE(bytes) is the float that many bytes into the Denki */
#define NAME_PAIR(index, bytes)                                                \
    ((TextureName *)((char *)&((Denki *)task)->names[index] + (bytes)))
#define DETAIL_VALUE(bytes) (*(float *)((char *)enemy + (bytes)))

/* the names that rotate, all but the last, which holds the first meanwhile */
#define ROTATED_NAMES 9

#ifdef __MWERKS__
#pragma opt_loop_invariants off
#pragma opt_strength_reduction off
#pragma opt_propagation off
#endif
void draw_denki(Task *task)
{
    Denki *enemy = (Denki *)task;
    int detail;
    unsigned limit;
    unsigned tail;
    unsigned i;
    int stride;
    unsigned offset;

    if (enemy->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    detail = set_enemy_fade(&denki_bounds, denki_timing.near_range,
                            denki_timing.far_range);
    if (!detail) {
        enemy->owner->flags |= DENKI_CULLED;
    } else {
        enemy->owner->flags &= ~DENKI_CULLED;
    }
    if (enemy->owner->flags & ENEMY_HIDDEN) {
        return;
    }
    if (detail) {
        Model *model;
        int mode;
        if (detail == ENEMY_FULL_DETAIL) {
            model = enemy->model;
            mode = MESH_TOON;
            set_mesh_rotation(enemy_shadow_angle - enemy->owner->rotation.y);
            draw_motion(enemy->shadow, enemy->motion, enemy->frame,
                        MESH_ROTATED);
        } else {
            model = enemy->lod_model;
            mode = MESH_EASY;
        }
        njSetTexture(enemy->textures);
        draw_motion(model, enemy->motion, enemy->frame, mode);
    }

    njSetTexture(&enemy->parts);
    njPushMatrixEx();
    translate(enemy->joint1.x, 0, enemy->joint1.z);
    /* stride is i's byte offset into part_timers, part_yaws and
     * denki_part_models */
    i = 0;
    stride = i;
    do {
        if (*(int *)((char *)enemy->part_timers + stride) > 0) {
            njPushMatrixEx();
            rotate_y(*(int *)((char *)enemy->part_yaws + stride));
            /* both arms draw denki_part_models[i]. the port turns stride back
             * into i, since a host's pointer can be wider than an int */
#ifdef __MWERKS__
            njCnkEasyDrawObject(
                *(Model **)((char *)denki_part_models + stride));
#else
            njCnkEasyDrawObject(
                denki_part_models[(unsigned)stride / sizeof(int)]);
#endif
            njPopMatrixEx();
        }
        stride += sizeof(int);
    } while (++i < DENKI_PARTS);
    njPopMatrixEx();
    if (enemy->state != DENKI_COOLDOWN) {
        int j;
        char *point;
        unsigned detail_points_offset, scale_offset, detail_frame_offset;
        njSetTexture(denki_detail_texture);
        /* point + detail_points_offset is &detail_points[j], and the
         * DETAIL_VALUEs read detail_scale and detail_frame */
        j = 0;
        if (j < DENKI_DETAIL_POINTS) {
            point = (char *)enemy + ((j << 1) + (unsigned)j) * sizeof(float);
            detail_points_offset = MEMBER_OFFSET(Denki, detail_points);
            scale_offset = MEMBER_OFFSET(Denki, detail_scale);
            detail_frame_offset = MEMBER_OFFSET(Denki, detail_frame);
            do {
                njPushMatrixEx();
                njTranslateEx((Vec3 *)(point + detail_points_offset));
                scale_matrix(DETAIL_VALUE(scale_offset),
                             DETAIL_VALUE(scale_offset),
                             DETAIL_VALUE(scale_offset));
                draw_motion(denki_detail_model, denki_detail_motion,
                            DETAIL_VALUE(detail_frame_offset), MESH_EASY);
                njPopMatrixEx();
                point += sizeof(Vec3);
            } while (++j < DENKI_DETAIL_POINTS);
        }
    }

#ifdef NONMATCHING
    /* Only the final draw of a tick advances the texture animation. */
    if (port_is_midpoint()) {
        return;
    }
#endif
    /* names[0] to names[8] rotate one place, by way of names[9], which ends
     * as a copy of names[8]. a do-while copies two names an iteration, and a
     * goto into the next loop copies the rest. together they spell
     * for (i = 0; i < ROTATED_NAMES; ++i) names[i] = names[i + 1] */
    ((Denki *)task)->names[ROTATED_NAMES] = ((Denki *)task)->names[0];
    i = 0;
    limit = 7;
    offset = 0;
    do {
        NAME_PAIR(0, offset)[0] = NAME_PAIR(1, offset)[0];
        NAME_PAIR(0, offset)[1] = NAME_PAIR(1, offset)[1];
        offset += 2 * sizeof(TextureName);
        i += 2;
    } while (i < limit);
    goto remainder;

    do {
        *(TextureName *)((char *)&enemy->names[0] + tail) =
            *(TextureName *)((char *)&enemy->names[1] + tail);
        tail += sizeof(TextureName);
        ++i;
    check_tail:;
    } while (i < ROTATED_NAMES);
    return;
remainder:
#ifdef __MWERKS__
    tail = ((i << 1) + (unsigned)i) * 4;
#else
    tail = i * sizeof(TextureName);
#endif
    goto check_tail;
}
