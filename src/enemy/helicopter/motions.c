#include "timing.h"
#include "enemy/helicopter/helicopter.h"

#pragma opt_common_subs off
#pragma opt_propagation off

/* started is an unsigned char, so the mask changes no value. it spells
 * the zero-extension the original does */
#define STARTED(v) ((v)->started & 0xffU)

/* from this speed on, HELICOPTER_CLIP_FLIGHT plays without
 * HELICOPTER_CLIP_HOVER. at 30 ticks a second this is KMH(25). under
 * JGR_PAL50 it is the next float above KMH(25) */
#define FULL_FLIGHT_SPEED (2.3148148F * MOTION_STEP)

/* helicopter_motion_fade_part's part starts to fade at FADE_PART_TICK of
 * part_frame[0], by FADE_PART_STEP a tick */
#define FADE_PART_TICK 60
#define FADE_PART_STEP 0.05F

/* helicopter_motion_fade_parts fades each group's two parts by the group's
 * own part_frame. the first fades from SLOW_FADE_TICK over SLOW_FADE_TICKS
 * ticks, and the second from FAST_FADE_TICK over FAST_FADE_TICKS */
#define SLOW_FADE_TICK 50
#define SLOW_FADE_TICKS 29
#define FAST_FADE_TICK 4
#define FAST_FADE_TICKS 9
/* once the third group's part_frame reaches this, the parts hold */
#define PARTS_HOLD_TICK 78
/* the frame of extra_motions[1] at which the part sound plays again */
#define PART_SOUND_FRAME 16

void update_helicopter_layer(Helicopter *v)
{
    if (v->detail_frame == 0) {
        v->layer = v->motions[HELICOPTER_CLIP_LAYER];
        v->layer_frame = 0;
    }
    if (v->layer &&
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_CLAMP)) {
        v->layer = 0;
    }
}

void helicopter_motion_move(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->flight_frame = 0;
        v->started = STARTED(v) + 1;
    }
    v->frame = v->flight_frame;
    advance_motion(v->motions[HELICOPTER_CLIP_FLIGHT], &v->flight_frame, 1,
                   MOTION_LOOP);
    if (v->enemy->speed == 0) {
        v->motion = v->motions[HELICOPTER_CLIP_HOVER];
        v->blend = 0;
    } else if (v->enemy->speed >= FULL_FLIGHT_SPEED) {
        v->motion = v->motions[HELICOPTER_CLIP_FLIGHT];
        v->blend = 0;
    } else {
        v->motion = v->motions[HELICOPTER_CLIP_HOVER];
        v->blend = v->motions[HELICOPTER_CLIP_FLIGHT];
        v->blend_frame = v->frame;
        v->mix = v->enemy->speed / FULL_FLIGHT_SPEED;
    }
}

void helicopter_motion_start_descent(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->motions[HELICOPTER_CLIP_START_DESCENT];
        v->frame = 0;
        v->started = STARTED(v) + 1;
    } else if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->step = HELICOPTER_ANIM_DESCEND;
    }
}

void helicopter_motion_descend(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->motions[HELICOPTER_CLIP_DESCEND];
        v->frame = 0;
        v->started = STARTED(v) + 1;
    } else {
        advance_motion(v->motion, &v->frame, 1, MOTION_LOOP);
    }
}

void helicopter_motion_finish_descent(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->motions[HELICOPTER_CLIP_FINISH_DESCENT];
        v->frame = 0;
        v->started = STARTED(v) + 1;
    } else if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->step = HELICOPTER_ANIM_MOVE;
    }
}

static inline void play_part_sound(Helicopter *v)
{
    if (v->sound) {
        delete_task(&v->sound->task);
    }
    if (v->variant == HELICOPTER_STANDARD) {
        v->sound = play_enemy_sound(&v->task, &v->enemy->position,
                                    HELICOPTER_SFX_PARTS);
    } else {
        v->sound = play_enemy_sound(&v->task, &v->enemy->position,
                                    HEAVY_HELICOPTER_SFX_PARTS);
    }
}

void helicopter_motion_fade_part(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->extra_motions[0];
        v->frame = 0;
        v->part_frame[0] = 0;
        v->started = STARTED(v) + 1;
        play_part_sound(v);
        return;
    }

    advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP);
    v->part_frame[0]++;
    if (v->part_fade[0] > -1 && v->part_frame[0] >= FADE_PART_TICK) {
        v->part_fade[0] -= FADE_PART_STEP;
    }
}

void helicopter_motion_fade_parts(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->extra_motions[1];
        v->frame = 0;
        v->part_frame[0] = v->part_frame[1] = v->part_frame[2] = 0;
        v->started = STARTED(v) + 1;
        play_part_sound(v);
        return;
    }

    advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP);
    v->part_frame[0]++;
    if (v->part_fade[0] > -1 && v->part_frame[0] >= SLOW_FADE_TICK) {
        v->part_fade[0] -= 1.0F / SLOW_FADE_TICKS;
    }
    if (v->part_fade[1] > -1 && v->part_frame[0] >= FAST_FADE_TICK) {
        v->part_fade[1] -= 1.0F / FAST_FADE_TICKS;
    }
    if (v->frame >= HELICOPTER_PARTS_2_FRAME) {
        v->part_frame[1]++;
        if (v->part_fade[2] > -1 && v->part_frame[1] >= SLOW_FADE_TICK) {
            v->part_fade[2] -= 1.0F / SLOW_FADE_TICKS;
        }
        if (v->part_fade[3] > -1 && v->part_frame[1] >= FAST_FADE_TICK) {
            v->part_fade[3] -= 1.0F / FAST_FADE_TICKS;
        }
    }
    if (v->frame >= HELICOPTER_PARTS_3_FRAME) {
        v->part_frame[2]++;
        if (v->part_fade[4] > -1 && v->part_frame[2] >= SLOW_FADE_TICK) {
            v->part_fade[4] -= 1.0F / SLOW_FADE_TICKS;
        }
        if (v->part_fade[5] > -1 && v->part_frame[2] >= FAST_FADE_TICK) {
            v->part_fade[5] -= 1.0F / FAST_FADE_TICKS;
        }
        if (v->part_frame[2] >= PARTS_HOLD_TICK) {
            v->step = HELICOPTER_ANIM_HOLD;
        }
    }
    if (v->frame == PART_SOUND_FRAME) {
        play_part_sound(v);
    }
}

void helicopter_motion_hold(Task *task)
{
    Helicopter *v = (Helicopter *)task;

    if (!STARTED(v)) {
        v->motion = v->extra_motions[1];
        v->frame = v->motion->frames + (-1.0F);
    }
}
