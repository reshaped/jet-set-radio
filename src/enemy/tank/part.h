#ifndef JGR_TANK_PART_H
#define JGR_TANK_PART_H

#include "enemy/enemy_group.h"
#include "enemy/enemy_resources.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "stages/group.h"
#include "sound/effect_ids.h"
#include "sound/playback.h"
#include "enemy/enemy_groups.h"
#include "motion/mesh.h"

enum TankPartState {
    TANK_PART_START,
    TANK_PART_OPEN,
    TANK_PART_AIM,
    TANK_PART_FIRE,
    TANK_PART_CLOSE
};

enum TankPartClip {
    TANK_PART_CLIP_OPEN,
    TANK_PART_CLIP_FIRE,
    TANK_PART_CLIP_CLOSE
};

enum { TANK_PART_TURN_STEP = 0x1555, TANK_PART_SFX_FIRE = 0xa0003 };

enum TankPartFlags {
    TANK_PART_FINISHED = 0x10000,
    TANK_PART_REQUEST_ENTER = 0x20000,
    TANK_PART_REQUEST_EXIT = 0x40000
};

typedef struct {
    Task task;
    unsigned short state, step;
    unsigned flags;
    Vec3 position;
    /* the turret's yaw relative to rotation, which place_tank_part copies
     * from the tank */
    int yaw;
    int ticks;
    Angles rotation;
    short repeats, timer;
    /* turn_tank_part turns toward the sample history_delay places behind the
     * newest in enemy_player_history. a delay of PLAYER_HISTORY or more takes
     * the oldest. history_delay stays 0, so the turret turns toward the
     * newest */
    short history_index, history_delay;
    /* the warning probe writes 1 here if the line to the skater is blocked,
     * or 0 */
    int result;
    Vec3 joint;
    Model *model, *lod_model;
    TextureList *textures;
    Model *attachment;
    Motion *motion, *attachment_motion;
    float frame, attachment_frame;
    SoundEffect *sound;
} TankPart;

typedef struct {
    Command command;
    Motion *motion;
    float frame, attachment_frame;
} TankPartCommand;

/* tank_part_actions is indexed by TankPart.state. tank_part_targets places
 * two points on joint 4. beams start from the first, and the attachment sits
 * there facing away from the second */
extern TaskCallback tank_part_actions[];
extern JointPoints *tank_part_targets;
extern BoundingSphere tank_part_bounds;
extern EnemyActionTiming tank_part_timing;

/* the tank places its turret on joint 1 each tick with place_tank_part. the
 * turret never deletes itself: when its closing clip ends, it sets
 * TANK_PART_FINISHED, and the tank deletes it */
TankPart *create_tank_part(Task *parent);
void place_tank_part(TankPart *part, Vec3 *position, Angles *rotation);
void init_tank_part(Task *task);
void destroy_tank_part(Task *task);
void update_tank_part(Task *task);
void draw_tank_part(Task *task);
void init_tank_part_command(Task *task, Command *entry);
void draw_tank_part_command(Command *entry);

/* tank_part_open waits until sync_tank_part clears TANK_PART_REQUEST_ENTER,
 * as it starts the tank's TANK_ANIM_OVERLAY_ENTER. tank_part_close waits the
 * same way on TANK_PART_REQUEST_EXIT */
void tank_part_start(Task *);
void tank_part_open(Task *);
void tank_part_aim(Task *);
void tank_part_fire(Task *);
void tank_part_close(Task *);

#endif
