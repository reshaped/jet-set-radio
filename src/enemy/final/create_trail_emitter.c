/* the emitter loops its upper motion at each upper position in turn. while
 * a lower position is requested, it loops its lower motion there. each lower
 * loop plays a sound and launches a trail */
#include "draw/ninja_state.h"
#include "motion/mesh.h"
#include "task/factories.h"
#include "draw/matrix.h"
#include "enemy/final/stagelast_trail.h"
#include "enemy/enemy_sound.h"
#include "motion/discrete.h"
#include "stages/stage_targets.h"
#include "textures/lists.h"

extern BoundingSphere stagelast_set21_bounds;
extern Vec3 stagelast_set21_upper[2], stagelast_set21_lower[4];
extern int stagelast_set21_upper_angles[2], stagelast_set21_lower_angles[4];
extern TextureList *stagelast_set21_textures, *stagelast_set22_textures;
extern Model *stagelast_set21_model, *stagelast_set22_model;
extern Motion *stagelast_set21_motions[2];
extern JointPoints *stagelast_set21_targets;

/* EMITTER_NO_REQUEST is TrailEmitter.request when no lower position is
 * asked for. the lower motion plays EMITTER_SOUND at EMITTER_SOUND_FRAME,
 * and launches a trail at EMITTER_TRAIL_FRAME */
enum {
    EMITTER_NO_REQUEST = 4,
    EMITTER_SOUND_FRAME = 170,
    EMITTER_TRAIL_FRAME = 297
};
#define EMITTER_SOUND 0x180001

/* the ticks each trail extends before it retracts */
#define EMITTER_TRAIL_TICKS 133

/* draw_trail_emitter draws nothing while stagelast_set21_bounds lies past
 * this camera depth */
#define EMITTER_DRAW_DEPTH 10000

enum EmitterState {
    EMITTER_START_UPPER = 0,
    EMITTER_LOOP_UPPER = 1,
    EMITTER_FINISH_UPPER = 2,
    EMITTER_START_LOWER = 3,
    EMITTER_LOOP_LOWER = 4,
    EMITTER_FINISH_LOWER = 5
};

void init_trail_emitter(Task *);
void destroy_trail_emitter(Task *);
void update_trail_emitter(Task *);
void draw_trail_emitter(Task *);

Task *create_trail_emitter(Task *parent)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task(parent, update_trail_emitter, draw_trail_emitter,
                       init_trail_emitter, destroy_trail_emitter,
                       sizeof(TrailEmitter), id, 0);
}

void init_trail_emitter(Task *task)
{
    TrailEmitter *emitter = (TrailEmitter *)task;
    emitter->position = stagelast_set21_upper;
    emitter->yaw = stagelast_set21_upper_angles[0];
    emitter->state = EMITTER_START_UPPER;
    emitter->request = EMITTER_NO_REQUEST;
    emitter->upper = 0;
    emitter->model = stagelast_set21_model;
    emitter->texture = stagelast_set21_textures;
    emitter->motion = stagelast_set21_motions[0];
    emitter->frame = 0;
    emitter->shadow = stagelast_set22_model;
    emitter->shadow_texture = stagelast_set22_textures;
    emitter->source.position = &stagelast_set21_targets->dst[0];
    emitter->source.target = &stagelast_set21_targets->dst[1];
    emitter->source.duration = EMITTER_TRAIL_TICKS;
}

void destroy_trail_emitter(Task *task)
{
}

void update_trail_emitter(Task *task)
{
    TrailEmitter *emitter = (TrailEmitter *)task;
    if (emitter->sound) {
        if (emitter->sound->finished) {
            delete_task(&emitter->sound->task);
            emitter->sound = 0;
        } else {
            position_effect(emitter->sound, emitter->position);
        }
    }
    switch (emitter->state & 0xffU) {
    case EMITTER_FINISH_LOWER:
        if (++emitter->frame >= emitter->motion->frames) {
            emitter->state = EMITTER_START_UPPER;
        } else {
            if (emitter->frame == EMITTER_TRAIL_FRAME) {
                emitter->trail = create_trail(task, &emitter->source);
            } else if (emitter->frame == EMITTER_SOUND_FRAME) {
                if (emitter->sound) {
                    delete_task(&emitter->sound->task);
                }
                emitter->sound =
                    play_enemy_sound(task, emitter->position, EMITTER_SOUND);
            }
            break;
        }
        /* fall through */
    case EMITTER_START_UPPER:
        emitter->position =
            vec_at(stagelast_set21_upper, (emitter->upper & 0xff));
        emitter->yaw = stagelast_set21_upper_angles[(emitter->upper & 0xff)];
        emitter->frame = 0;
        emitter->motion = stagelast_set21_motions[0];
        emitter->state = EMITTER_LOOP_UPPER;
        break;
    case EMITTER_LOOP_UPPER:
#ifdef NONMATCHING
        if ((emitter->request & 0xff) < EMITTER_NO_REQUEST) {
#else
        if ((emitter->request & 0xff) != EMITTER_NO_REQUEST) {
#endif
            emitter->state = EMITTER_FINISH_UPPER;
            emitter->lower = (emitter->request & 0xff);
        }
        if (++emitter->frame >= emitter->motion->frames) {
            emitter->frame = 0;
            emitter->upper = 1 - (emitter->upper & 0xff);
            emitter->position =
                vec_at(stagelast_set21_upper, (emitter->upper & 0xff));
            emitter->yaw =
                stagelast_set21_upper_angles[(emitter->upper & 0xff)];
        }
        break;
    case EMITTER_FINISH_UPPER:
        if (++emitter->frame >= emitter->motion->frames) {
            emitter->state = EMITTER_START_LOWER;
        } else {
            break;
        }
        /* fall through */
    case EMITTER_START_LOWER:
        emitter->position =
            vec_at(stagelast_set21_lower, (emitter->lower & 0xff));
        emitter->yaw = stagelast_set21_lower_angles[(emitter->lower & 0xff)];
        emitter->frame = 0;
        emitter->motion = stagelast_set21_motions[1];
        emitter->state = EMITTER_LOOP_LOWER;
        break;
    case EMITTER_LOOP_LOWER:
        if ((emitter->request & 0xff) == EMITTER_NO_REQUEST) {
            emitter->state = EMITTER_FINISH_LOWER;
        }
        if (++emitter->frame >= emitter->motion->frames) {
            emitter->frame = 0;
        }
        if (emitter->frame == EMITTER_TRAIL_FRAME) {
            emitter->trail = create_trail(task, &emitter->source);
        } else if (emitter->frame == EMITTER_SOUND_FRAME) {
            if (emitter->sound) {
                delete_task(&emitter->sound->task);
            }
            emitter->sound =
                play_enemy_sound(task, emitter->position, EMITTER_SOUND);
        }
        break;
    }
    njPushMatrixEx();
    njTranslateEx(emitter->position);
    njRotateY(0, emitter->yaw);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if ((emitter->state & 0xff) == EMITTER_LOOP_LOWER ||
        (emitter->state & 0xff) == EMITTER_FINISH_LOWER) {
        motion_points(emitter->model, emitter->motion, emitter->frame,
                      &stagelast_set21_targets);
        add_target_contact(stagelast_set21_targets->dst);
    }
    njPopMatrixEx();
}

void draw_trail_emitter(Task *task)
{
    TrailEmitter *emitter = (TrailEmitter *)task;
    float depth;
    if (sphere_depth_visible(&stagelast_set21_bounds.center,
                             stagelast_set21_bounds.radius, EMITTER_DRAW_DEPTH,
                             &depth)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(emitter->texture);
        draw_motion_frame(emitter->model, emitter->motion, emitter->frame,
                          MESH_TOON);
        njSetTexture(emitter->shadow_texture);
        draw_motion_frame(emitter->shadow, emitter->motion, emitter->frame,
                          MESH_SIMPLE);
    }
}
