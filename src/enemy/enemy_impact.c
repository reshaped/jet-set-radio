/* an impact draws a flash and smoke where it is created. for a few ticks early
 * in its smoke, it appends its position to enemy_impact_points. a chain node
 * reads it there the tick after */
#include "timing.h"
#include "player/player.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "task/queue.h"
#include "draw/material.h"
#include "sound/playback.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "effect/trail_segments.h"
#include "stages/group.h"
#include "collision/body_model.h"
#include "textures/lists.h"
#include "motion/mesh.h"
#include "enemy/enemy_impact.h"
#include "effect/effect_code.h"
#include "enemy/enemy_group.h"

/* codes for play_enemy_sound. COMMON_IMPACT_SOUND's sample is in
 * BANK_ENEMY_MIDI */
#define HELICOPTER_IMPACT_SOUND PACK_EFFECT(ENEMY_HELICOPTER, 3)
#define HEAVY_HELICOPTER_IMPACT_SOUND PACK_EFFECT(ENEMY_HEAVY_HELICOPTER, 3)
#define TANK_IMPACT_SOUND PACK_EFFECT(ENEMY_TANK, 2)
#define COMMON_IMPACT_SOUND PACK_EFFECT(-1, 16)

/* the flash's alpha falls by FLASH_FADE a tick from frame FLASH_FADE_FRAME on.
 * the smoke's falls by SMOKE_FADE a tick from SMOKE_FADE_FRAME on */
#define FLASH_FADE_FRAME 5
#define FLASH_FADE 0.1F
#define SMOKE_FADE_FRAME 50
#define SMOKE_FADE (1.0F / 30)

/* an impact queues its command while the skater is nearer than
 * COMMAND_DISTANCE. the command draws within that depth. the impact draws
 * within IMPACT_DRAW_DEPTH, and its smoke as a toon within IMPACT_TOON_DEPTH,
 * each scaled by enemy_view_scale */
#define COMMAND_DISTANCE 500
#define IMPACT_DRAW_DEPTH 600
#define IMPACT_TOON_DEPTH 300

/* an impact registers its body for its first BODY_SECONDS. over those, it
 * records its position on each smoke frame after RECORD_AFTER_FRAME and
 * before RECORD_BEFORE_FRAME */
#define BODY_SECONDS 0.7F
#define RECORD_AFTER_FRAME 5
#define RECORD_BEFORE_FRAME 10

/* the height above its end that an impact's segment starts from */
#define SEGMENT_HEIGHT 20

typedef struct {
    Task task;
    Vec3 position;
    int yaw;
    float flash_alpha, smoke_alpha;
    /* segments counts the segments registered so far */
    unsigned short segments, type;
    int age;
    Model *flash, *smoke;
    TextureList *flash_texture, *smoke_texture;
    Motion *flash_motion, *smoke_motion;
    int flash_frame, smoke_frame;
    Segment *segment;
    CollisionBody *body;
    SoundEffect *sound;
} Impact;

typedef struct {
    Command command;
    float flash_alpha, smoke_alpha;
    int flash_frame, smoke_frame;
} ImpactCommand;

void init_enemy_impact(Impact *impact);
void destroy_enemy_impact(Impact *impact);
void update_enemy_impact(Impact *impact);
void draw_enemy_impact(Impact *impact);
void init_impact_command(Task *task, Command *entry);
void draw_impact_command(ImpactCommand *command);
void register_enemy_impact(Impact *);

void create_enemy_impact_effect(Vec3 *position, int type)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    if (parent) {
        int id = allocate_effect_id();
        Impact *impact = (Impact *)create_task(
            parent, (TaskCallback)update_enemy_impact,
            (TaskCallback)draw_enemy_impact, (TaskCallback)init_enemy_impact,
            (TaskCallback)destroy_enemy_impact, sizeof(Impact), id, 0);
        impact->position = *position;
        impact->type = type;
    }
}

void init_enemy_impact(Impact *impact)
{
    impact->yaw = rand() / RAND_RANGE * 65536.0F;
    impact->flash_alpha = impact->smoke_alpha = 0;
    impact->segments = 0;
    impact->age = 0;
    impact->flash = enemy_shared_part_1_model;
    impact->smoke = enemy_shared_part_0_model;
    impact->flash_texture = enemy_shared_part_1_texture;
    impact->smoke_texture = enemy_shared_part_0_texture;
    impact->flash_motion = enemy_shared_part_1_motion;
    impact->smoke_motion = enemy_shared_part_0_motion;
    impact->flash_frame = impact->smoke_frame = -1;
    impact->segment = create_segment(impact->task.id);
    impact->segment->tag = 63;
    impact->body = create_body(32, 1, 0, &impact_body_model);
    /* @bug create_task runs this before create_enemy_impact_effect stores
     * type, so type is still zero, IMPACT_COMMON. every impact plays
     * COMMON_IMPACT_SOUND */
    if (impact->type == IMPACT_HELICOPTER) {
        impact->sound = play_enemy_sound(&impact->task, &impact->position,
                                         HELICOPTER_IMPACT_SOUND);
    } else if (impact->type == IMPACT_HEAVY_HELICOPTER) {
        impact->sound = play_enemy_sound(&impact->task, &impact->position,
                                         HEAVY_HELICOPTER_IMPACT_SOUND);
    } else if (impact->type == IMPACT_TANK) {
        impact->sound = play_enemy_sound(&impact->task, &impact->position,
                                         TANK_IMPACT_SOUND);
    } else {
        impact->sound = play_enemy_sound(&impact->task, &impact->position,
                                         COMMON_IMPACT_SOUND);
    }
}

void destroy_enemy_impact(Impact *impact)
{
    free_segment(impact->segment);
    free_body(impact->body);
    free_effect_id(impact->task.id);
}

void update_enemy_impact(Impact *impact)
{
    Player *player;
    if (!impact->smoke_motion) {
        return;
    }
    if (impact->sound) {
        if (impact->sound->finished) {
            delete_task(&impact->sound->task);
            impact->sound = 0;
        } else {
            position_effect(impact->sound, &impact->position);
        }
    }
    if (impact->flash_motion) {
        if (++impact->flash_frame >= impact->flash_motion->frames) {
            impact->flash_motion = 0;
        }
        if (impact->flash_frame >= FLASH_FADE_FRAME) {
            impact->flash_alpha -= FLASH_FADE;
        }
    }
    if (++impact->smoke_frame >= impact->smoke_motion->frames) {
        impact->smoke_motion = 0;
        delete_task(&impact->task);
        return;
    }
    if (impact->smoke_frame >= SMOKE_FADE_FRAME) {
        impact->smoke_alpha -= SMOKE_FADE;
    }
    njPushMatrixEx();
    njTranslateEx(&impact->position);
    rotate_y(impact->yaw);
    impact->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(impact->task.matrix));
    register_enemy_impact(impact);
    njPopMatrixEx();
    player = (Player *)find_task(TASK_PLAYER);
    if (njDistanceP2P(&impact->position, &player->position) <
        COMMAND_DISTANCE) {
        create_command(&impact->task, (CommandCallback)draw_impact_command,
                       init_impact_command, 0, sizeof(ImpactCommand));
    }
}

void draw_enemy_impact(Impact *impact)
{
    NinjaMaterial material = impact_draw_material;
    float depth;
    if (!impact->smoke_motion) {
        return;
    }
    if (!sphere_depth_visible(&impact_draw_bounds.center,
                              impact_draw_bounds.radius,
                              enemy_view_scale * IMPACT_DRAW_DEPTH, &depth)) {
        return;
    }
    if (impact->flash_motion) {
        if (impact->flash_alpha != 0) {
            njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(-1, NJD_FST_UA);
            material.alpha = impact->flash_alpha;
            set_constant_material(&material);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
        }
        njSetTexture(impact->flash_texture);
        draw_motion(impact->flash, impact->flash_motion, impact->flash_frame,
                    MESH_EASY);
    }
    if (impact->smoke_alpha != 0) {
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        material.alpha = impact->smoke_alpha;
        set_constant_material(&material);
    } else {
        njControl3D(NJD_CONTROL_3D_SHADOW);
    }
    njSetTexture(impact->smoke_texture);
    if (depth < enemy_view_scale * IMPACT_TOON_DEPTH) {
        draw_motion(impact->smoke, impact->smoke_motion, impact->smoke_frame,
                    MESH_TOON);
    } else {
        draw_motion(impact->smoke, impact->smoke_motion, impact->smoke_frame,
                    MESH_EASY);
    }
}

void init_impact_command(Task *task, Command *entry)
{
    Impact *impact = (Impact *)task;
    ImpactCommand *command = (ImpactCommand *)entry;
    command->flash_alpha = impact->flash_alpha;
    command->smoke_alpha = impact->smoke_alpha;
    command->flash_frame = impact->flash_frame;
    command->smoke_frame = impact->smoke_frame;
}

void draw_impact_command(ImpactCommand *command)
{
    NinjaMaterial material = impact_command_material;
    float depth;
    if (!sphere_depth_visible(&impact_draw_bounds.center,
                              impact_draw_bounds.radius, COMMAND_DISTANCE,
                              &depth)) {
        return;
    }
    if (command->flash_frame < enemy_shared_part_1_motion->frames) {
        if (command->flash_alpha != 0) {
            njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(-1, NJD_FST_UA);
            material.alpha = command->flash_alpha;
            set_constant_material(&material);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
        }
        njSetTexture(enemy_shared_part_1_texture);
        draw_motion(enemy_shared_part_1_model, enemy_shared_part_1_motion,
                    command->flash_frame, MESH_EASY);
    }
    if (command->smoke_alpha != 0) {
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        material.alpha = command->smoke_alpha;
        set_constant_material(&material);
    } else {
        njControl3D(NJD_CONTROL_3D_SHADOW);
    }
    njSetTexture(enemy_shared_part_0_texture);
    draw_motion(enemy_shared_part_0_model, enemy_shared_part_0_motion,
                command->smoke_frame, MESH_TOON);
}

void register_enemy_impact(Impact *impact)
{
    if (++impact->age < GAME_TICKS_PER_SECOND * BODY_SECONDS) {
        register_body_motion(impact->body, impact->smoke_motion,
                             impact->smoke_frame, 0, impact->task.id, 0);
        if (impact->smoke_frame > RECORD_AFTER_FRAME &&
            impact->smoke_frame < RECORD_BEFORE_FRAME) {
            int row = 1 - enemy_last_impact_row;
            int column = enemy_impact_count++;
#ifdef NONMATCHING
            /* the port drops a tick's positions after the eighth. the
             * original stores them past the row */
            if (column >= 0 && column < ENEMY_IMPACT_LIMIT) {
                unsigned offset = ((row << 1) + (unsigned)row) *
                                  sizeof(float[ENEMY_IMPACT_LIMIT]);
                *vec_at((char *)enemy_impact_points + offset, column) =
                    impact->position;
            }
#else
            unsigned offset = ((row << 1) + (unsigned)row) *
                              sizeof(float[ENEMY_IMPACT_LIMIT]);
            *vec_at((char *)enemy_impact_points + offset, column) =
                impact->position;
#endif
        }
    }
    /* @bug the test reads segments before the increment and the lookup reads
     * it after, so the nine segments end at entries 1 to 9 of
     * impact_segment_offsets. entry 0 is never used, and entry 9 is past the
     * table. the original layout has impact_draw_material's zeros there,
     * which the port's arm spells */
    if (impact->segments++ < IMPACT_SEGMENTS) {
        Vec3 start, end;
#ifdef NONMATCHING
        if (impact->segments < IMPACT_SEGMENTS) {
            transform_point(vec_at(impact_segment_offsets, impact->segments),
                            &end);
        } else {
            Vec3 zero = {0.0F, 0.0F, 0.0F};
            transform_point(&zero, &end);
        }
#else
        transform_point(vec_at(impact_segment_offsets, impact->segments), &end);
#endif
        start = end;
        start.y += SEGMENT_HEIGHT;
        register_segment(impact->segment, &start, &end, 0, impact->task.id, 3);
    }
}
