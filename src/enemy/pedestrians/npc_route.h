#ifndef JGR_NPC_ROUTE_H
#define JGR_NPC_ROUTE_H

#include "enemy/enemy_resources.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "enemy/pedestrians/npc_routes.h"
#include "player/player.h"
#include "task/queue.h"
#include "task/stage.h"
#include "sound/effect_ids.h"
#include "sound/playback.h"
#include "motion/discrete.h"
#include "collision/query.h"

/* RouteNpc.state, which indexes npc_route_states for a route NPC and
 * npc_alt_route_states for an alternate one. NPC_START_REACTION starts a
 * dodge or a flight, and NPC_REACT runs it. nothing enters NPC_IDLE_ONCE */
enum NpcState {
    NPC_INIT,
    NPC_WAIT_SPAWN,
    NPC_WALK,
    NPC_IDLE_LOOP,
    NPC_IDLE_ONCE,
    NPC_START_REACTION,
    NPC_REACT,
    NPC_RISE,
    NPC_FALLEN
};

/* draw_npc and draw_alt_npc set NPC_CULLED while npc_visibility returns
 * NPC_VIEW_NONE. a culled NPC stands still, and one culled from NPC_REACT on
 * starts over at NPC_INIT. NPC_HIDDEN keeps an NPC undrawn from NPC_INIT until
 * it has once been culled */
enum NpcFlags { NPC_CULLED = 0x1, NPC_HIDDEN = 0x2 };

/* npc_visibility's results, by the NPC's camera depth. the draws fade a close
 * or a far NPC */
#define NPC_VIEW_NONE 0 /* out of view, or past npc_far */
#define NPC_VIEW_CLOSE 1 /* up to npc_fade */
#define NPC_VIEW_FULL 2 /* past npc_fade and short of npc_near */
#define NPC_VIEW_FAR 3 /* from npc_near on */

/* RoutePlacement.model values. a model of NPC_MODELS or more ends a placement
 * table. crowd_e's bank starts at CROWD_E_FIRST_MODEL. NPC_ALT_MODEL_A and
 * NPC_ALT_MODEL_B make alternate NPCs, which flee where route NPCs dodge */
#define NPC_MODELS 76U
#define NPC_ALT_MODEL_A 43
#define NPC_ALT_MODEL_B 44
#define CROWD_E_FIRST_MODEL 59

/* create_npc_group skips a placement whose motion is this or more */
#define NPC_PLACEMENT_MOTIONS 25

/* one NPC of a stage's placement table. the NPC starts at points[0], facing
 * rotation */
typedef struct {
    /* model indexes npc_route_models and the stage's bank, and motion indexes
     * npc_route_motions and the bank's motions. after a dodge most models
     * loop extra_motions[3], and play_recovery plays extra_motions[2] once
     * first */
    unsigned char model, motion, play_recovery, count;
    /* count points, and exactly one for an alternate NPC. the NPC walks to
     * each in turn and back to points[0], or with one point stands */
    Vec3 *points;
    Angles rotation;
} RoutePlacement;

/* a pedestrian's task */
typedef struct {
    Task task;
    Vec3 position, next; /* next is where a walking or dodging NPC moves */
    Angles rotation;
    float speed, vertical_speed;
    unsigned flags, state;
    RouteModel *model_settings;
    RouteMotion *motion_settings;
    unsigned point;
    /* the heading the NPC is drawn with. a route NPC's follows rotation.y but
     * through NPC_REACT, where it keeps choose_npc_dodge's angle. an alternate
     * NPC's changes only in choose_npc_dodge */
    int yaw;
    unsigned slot; /* the npc_slots index of its dodge */
    /* distance is from the skater. depth is the NPC's camera depth at the
     * last draw */
    float distance, depth;
    int reserved;
    Vec3 direction; /* the unit heading of its last dodge or flight */
    RoutePlacement *placement;
    TextureList *texture;
    Model *model;
    Motion **motions, **extra_motions, *motion;
    unsigned frame;
    Segment *segment;
    Hit *hits;
    Player *player;
    SoundEffect *sound;
    unsigned timer; /* the ticks counted toward a repeated sound */
#if defined(DREAMCAST) && SHINE_SCENERY
    /* Clip identity and phase before the update. Only an adjacent step
     * through the same clip can supply a midpoint. */
    struct {
        Model *model;
        Motion *motion;
        MotionTrack *tracks;
        unsigned short index, frames, frame;
        short yaw;
        unsigned char state, half;
    } sample;
#endif
} RouteNpc;

typedef struct {
    Command command;
    Model *model;
    TextureList *texture;
    Motion *motion;
    unsigned frame;
} NpcCommand;

/* the route NPCs in a dodge, for try_npc_group_dodge. npc_start_dodge takes
 * the first free slot, and the dodge's end or a cull frees it.
 * create_npc_group empties them all */
#define NPC_SLOTS 10
extern RouteNpc *npc_slots[NPC_SLOTS];
/* the commands update_npc has recorded since draw_npc_group last ran */
extern unsigned npc_command_count;
/* camera depths, which draw_npc_group sets each draw from npc_route_settings.
 * an NPC within npc_fade fades as it nears the camera. one from npc_near on
 * fades until npc_far, past which it isn't drawn. npc_inv_fade is
 * 1 / npc_fade, and npc_inv_range 1 / (npc_far - npc_near) */
extern float npc_fade, npc_inv_fade, npc_near, npc_far, npc_inv_range;

/* the skater's velocity as a unit vector, which update_npc_group sets each
 * tick while the skater task exists */
extern Vec3 npc_player_direction;

#define NPC(t) ((RouteNpc *)(t))

/* the most an NPC turns toward its way in a tick, in 1/65536 turns. it is
 * 10 degrees, rounded down */
#define NPC_MAX_TURN 0x71c

/* the TaskInit of a group's NPCs, one per pedestrian bank, given the NPC's
 * RoutePlacement as arg. each deletes the task where the bank has no model
 * for the placement. init_crowd_e also deletes it below CROWD_E_FIRST_MODEL */
void init_crowd_a(Task *task, void *arg);
void init_crowd_b(Task *task, void *arg);
void init_crowd_c(Task *task, void *arg);
void init_crowd_e(Task *task, void *arg);

void destroy_npc_group(Task *);
void update_npc_group(Task *);
void draw_npc_group(Task *);
void destroy_npc(Task *);
void update_npc(Task *);
void draw_npc(Task *);
void update_alt_npc(Task *);
void draw_alt_npc(Task *);
/* the command update_npc records, which a replay draws when it shows that
 * tick. init copies the NPC's model, texture, motion and frame */
void init_npc_command(Task *task, Command *entry);
void draw_npc_command(Command *entry);
/* update_npc calls this from NPC_REACT on, with the hits of the last
 * probe_npc_ground. the NPC lands on the first hit. where
 * enemy_ignores_hit_tag names that hit's tag, the NPC moves off the surface
 * and turns along it. it then lands on the next hit whose tag isn't ignored.
 * with no hit to land on, the NPC gains downward speed. a still or culled NPC
 * stays */
void move_route_npc(Task *);
/* register the segment from above position to below next, whose hits
 * move_route_npc reads next tick. a still or culled NPC registers none and
 * drops its hits */
void probe_npc_ground(Task *);
void advance_npc_waypoint(Task *);
/* each advances *frame by one. loop_npc_motion wraps it to 0 past the
 * motion's last frame. finish_npc_motion holds it at the last frame, and
 * returns 1 there and 0 before */
void loop_npc_motion(Motion *, unsigned *);
int finish_npc_motion(Motion *, unsigned *);
/* try_npc_player_dodge dodges the skater, and try_npc_group_dodge an NPC in
 * npc_slots. each that dodges calls choose_npc_dodge, sets the NPC's speed
 * and returns 1. otherwise it returns 0 and changes nothing */
int try_npc_player_dodge(Task *);
int try_npc_group_dodge(Task *);
void update_npc_repeat_sound(Task *);
int npc_visibility(Task *);
/* a negative sound plays -sound from BANK_STAGE_MIDI, and any other from
 * BANK_STAGE_SHOT. during attract_playback it plays nothing and returns null */
SoundEffect *play_npc_sound(Task *parent, Vec3 *position, int sound);

/* a route NPC turns a quarter turn to a random side of angle. it takes that
 * side's dodge motion. an alternate NPC keeps its heading and takes its
 * flight motion. either is drawn facing angle */
void choose_npc_dodge(Task *task, int angle);

#endif
