#include "timing.h"
#include "enemy/enemy_loader.h"
#include "player/player.h"
#include "object/stage_play.h"
#include "player/player_spawn.h"
#include "motion/vector.h"
#include "stages/resources.h"
#include "stages/draw.h"
#include "object/area_spawns.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "task/event.h"
#include "motion/discrete.h"
#include "enemy/final/stagelast_set00.h"
#include "enemy/final/stagelast_trail.h"
#include "stages/stage_time.h"
#include "stages/stage_targets.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

enum { CONTACT_EVENT_STARTED = 1, EVENT_PRELOADED = 2 };

enum { CONTACT_EVENT = 90, CLEAR_EVENT = 103 };

enum FallStep {
    FALL_CHECK,
    FALL_FADE_OUT,
    FALL_WAIT_BLACK,
    FALL_RESTART,
    FALL_FADE_IN
};

#define FALL_HEIGHT -100.0F
#define CARDINAL_RANGE 350.0F
/* the TrailEmitter.request for no lower endpoint: the emitter stays on its
 * upper loop, or returns to it */
#define REQUEST_UPPER_LOOP 4

typedef struct {
    int background_frame;
    TrailEmitter *emitter;
    unsigned flags;
    unsigned fall_step;
    FadeTask *fade;
} LastStage;

int final_cell_area(int cell)
{
    return 0;
}

void init_final_stage(Task *task)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

/* common subexpression elimination is off for destroy_final_stage alone */
#pragma opt_common_subs off
/* start_final_stage allocates stage->buffer at the group's first update, and
 * this frees it. a group deleted before its first update reaches here with
 * the buffer null */
void destroy_final_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    LastStage *last = stage->buffer;
#ifdef NONMATCHING
    if (last && last->fade) {
        delete_task(&last->fade->task);
        last->fade = 0;
    }
#else
    /* @bug the original reads last->fade without testing last */
    if (last->fade) {
        delete_task(&last->fade->task);
        last->fade = 0;
    }
#endif
    disable_cell_light();
    disable_cell_colors();
    clear_stage_targets(task);
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

#pragma opt_common_subs on
void start_final_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    LastStage *last;
    int time_limit;
    SprayCanSpawn ***spray;
    HealthSpawn ***health;

    stage_object_state = 0;
    stage_object_model_a = stage1_object_model_a;
    stage_object_texture_a = stage1_object_texture_a;
    stage_object_motion_a = stage1_object_motion_a;
    stage_object_model_b = stage1_object_model_b;
    stage_object_texture_b = stage1_object_texture_b;
    stage_object_motion_b = stage1_object_motion_b;
    stage_object_model_c = stage1_object_model_c;
    stage_object_motion_c = stage1_object_motion_c;
    stage_object_model_d = stage1_object_model_d;
    stage_object_texture_d = stage1_object_texture_d;
    stage->unused_status = 0;
    stage->buffer = syMalloc(sizeof(LastStage));
    last = stage->buffer;
    last->emitter = (TrailEmitter *)create_trail_emitter(task);
    stagelast_phase = FINAL_START;
    stagelast_contact = 0;
    create_group_target(task, stagelast_group_targets[0], 0);
    create_group_target(task, stagelast_group_targets[1], 1);
    create_group_target(task, stagelast_group_targets[2], 2);
    create_group_target(task, stagelast_group_targets[3], 3);
    create_stagelast_alt(task, 0);
    create_set00(task);
    create_enemy_controller(task);
    get_play_state();
    time_limit = stage_time_limit();
    reset_stage_cells();
    if (time_limit) {
        set_stage_timer(stage_timer_ticks(time_limit));
        set_stage_timeout(stagelast_timeout);
    }
    set_view_a(2000, 200.0F);
    set_range_a(120.0F, 110.0F);
    set_stage_range(1200.0F, 800.0F);
    set_range_c(1750.0F, 1250.0F);
    {
        /* the final stage has no light table, so init_cell_light gets null */
        CellLight *lights = 0;
        init_cell_light(lights, 0.64F, 0.83F, 1.0F, 0.09F, 0.84F, -0.01F, 0.95F,
                        0.73F);
    }
    init_cell_colors(&light_color, &light_dark_color, &light_source, 0, 112,
                     173, 254, 180, 85, -0.01F, -0.6F, 0.04F, 0);
    last->background_frame = 0;
    last->flags = 0;
    last->fall_step = FALL_CHECK;
    last->fade = 0;
    init_stage_events(task, 0);
    spray = mission_spray_spawns();
    health = mission_health_spawns();
    set_spray_spawns(task, spray);
    set_health_spawns(task, health);
    start_spray_area(task, 0);
    start_health_area(task, 0);
}

/* common subexpression elimination is off for finish_final_stage alone */
#pragma opt_common_subs off
/* update_final_stage always returns -1, so update_stage_group never calls
 * this */
void finish_final_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    LastStage *last = stage->buffer;
#ifdef NONMATCHING
    if (last && last->fade) {
        delete_task(&last->fade->task);
        last->fade = 0;
    }
#else
    if (last->fade) {
        delete_task(&last->fade->task);
        last->fade = 0;
    }
#endif
    disable_cell_light();
    disable_cell_colors();
    clear_spray_slots(task);
    clear_health_slots(task);
    delete_stage_triggers(task);
    stop_stage_targets(task);
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
}

/* these hold to the file's end. in update_final_stage, the original's arm
 * of the cardinal-point loop tests i < 4L once before its first pass. it then
 * steps a byte offset and a point beside i. copy propagation, strength
 * reduction and loop-invariant motion are off so that none rewrites that
 * shape */
#pragma opt_common_subs on
#pragma opt_propagation off
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
int update_final_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    Player *player;
    LastStage *last = stage->buffer;
    int i;

    player = (Player *)find_task(TASK_PLAYER);

    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
    }
    update_stage_cells();
    update_stage_triggers(task);
    if (stagelast_contact) {
        if ((last->flags & CONTACT_EVENT_STARTED) && current_event() < 0) {
            place_player(&stagelast_positions[1], &stagelast_rotation, 1);
            stagelast_phase++;
            last->flags &= ~(CONTACT_EVENT_STARTED | EVENT_PRELOADED);
            stagelast_contact = 0;
#ifdef NONMATCHING
        } else if (!(last->flags & CONTACT_EVENT_STARTED)) {
            start_camera_event(CONTACT_EVENT);
            if (last->emitter) {
                delete_task(&last->emitter->task);
                last->emitter = 0;
            }
            last->flags |= CONTACT_EVENT_STARTED;
        }
#else
        } else {
            start_camera_event(CONTACT_EVENT);
            delete_task(&last->emitter->task);
            last->emitter = 0;
            last->flags |= CONTACT_EVENT_STARTED;
        }
#endif
    } else if (stagelast_phase == FINAL_PREPARE_CONTACT &&
               !(last->flags & EVENT_PRELOADED)) {
        preload_camera_event(CONTACT_EVENT);
        last->flags |= EVENT_PRELOADED;
    } else if (stagelast_phase == FINAL_PREPARE_CLEAR &&
               !(last->flags & EVENT_PRELOADED)) {
        if (!find_task(TASK_CAMERA_PARENT)) {
            preload_camera_event(CLEAR_EVENT);
            last->flags |= EVENT_PRELOADED;
        }
    } else if (stagelast_phase == FINAL_CLEAR) {
        start_camera_event(CLEAR_EVENT);
        stagelast_phase++;
    } else if (stagelast_phase == FINAL_WAIT_CLEAR && current_event() < 0) {
#ifdef NONMATCHING
        set_play_step(PLAY_STAGE_CLEAR);
#else
        ((PlayTask *)find_task(TASK_PLAY))->step = PLAY_STAGE_CLEAR;
#endif
        set_stage_clear_request(1);
        stagelast_phase++;
    }
    switch (last->fall_step) {
    case FALL_CHECK:
#ifdef NONMATCHING
        if (!player) {
            break;
        }
#endif
        if (!queue_busy && player->position.y < FALL_HEIGHT) {
            last->fall_step = FALL_FADE_OUT;
        }
        break;
    case FALL_FADE_OUT:
        last->fade = (FadeTask *)create_fade_task(task);
        begin_fade(last->fade, 0xff000000, SCREEN_FADE_STEP * MOTION_STEP);
        last->fall_step = FALL_WAIT_BLACK;
        /* fall through */
    case FALL_WAIT_BLACK:
        if (get_fade_state(last->fade)) {
            break;
        }
        last->fall_step = FALL_RESTART;
        /* fall through */
    case FALL_RESTART:
        place_player(stagelast_positions, 0, 1);
        begin_fade(last->fade, 0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        last->fall_step = FALL_FADE_IN;
        /* fall through */
    case FALL_FADE_IN:
        if (!get_fade_state(last->fade)) {
            last->fall_step = FALL_CHECK;
            delete_task(&last->fade->task);
            last->fade = 0;
        }
        break;
    }
    if (last->emitter) {
        last->emitter->request = REQUEST_UPPER_LOOP;
        if (player) {
            /* each cardinal point takes the skater's height first, so
             * njDistanceP2P measures the distance in the XZ plane. the first
             * point within CARDINAL_RANGE requests the emitter's lower endpoint
             * of the same index */
#ifdef NONMATCHING
            for (i = 0; i < 4; ++i) {
                Vec3 *point = &stagelast_cardinal_points[i];
                point->y = player->position.y;
                if (njDistanceP2P(&player->position, point) < CARDINAL_RANGE) {
                    last->emitter->request = i;
                    break;
                }
            }
#else
            int offset;
            Vec3 *point;
            i = 0;
            if (i < 4L) {
                offset = i;
                point = vec_at(stagelast_cardinal_points, i);
                do {
                    *(float *)((char *)&stagelast_cardinal_points[0].y +
                               offset) = player->position.y;
                    if (njDistanceP2P(&player->position, point) <
                        CARDINAL_RANGE) {
                        last->emitter->request = i;
                        break;
                    }
                    i++;
                    offset += sizeof(Vec3);
                    point++;
                } while (i < 4L);
            }
#endif
        }
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_final_stage(Task *task)
{
    LastStage *last = ((StageGroupTask *)task)->buffer;
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    njControl3D(0);
    njSetTexture(stagelast_background_textures);
    draw_motion_frame(stagelast_background_model, stagelast_background_motion,
                      last->background_frame, MESH_EASY);
#ifdef NONMATCHING
    if (!port_is_midpoint() &&
        ++last->background_frame >= stagelast_background_motion->frames) {
        last->background_frame = 0;
    }
#else
    if (++last->background_frame >= stagelast_background_motion->frames) {
        last->background_frame = 0;
    }
#endif
}

void draw_child_final_stage(Command *cmd)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
}
