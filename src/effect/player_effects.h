#ifndef JGR_PLAYER_EFFECTS_H
#define JGR_PLAYER_EFFECTS_H

#include "effect/effect_motion.h"
#include "task/trail.h"

/* every create_ function in this header creates its effect's task as a child
 * of parent, a skater's task. the task takes a free ID from
 * TASK_PLAYER_EFFECT_FIRST to TASK_PLAYER_EFFECT_LAST, and isn't created when
 * none is free */

/* a PLAYER_SECONDARY skater gets no marker, trails or skate tracks, and no
 * skater gets a marker during attract_playback. character selects the skater
 * whose texture list 4 the trails and ribbon draw with */
void create_player_marker(Task *parent);
void create_player_trails(Task *parent, int character);
void create_ribbon(Task *parent, int character);
void create_player_reflection(Task *parent);
void create_wake_source(Task *parent);
void create_player_spray(Task *parent);
void create_skate_tracks(Task *parent);

/* side selects skate 0 or 1. point is the index in Player.points of the
 * point the streak or spray follows */
void create_grind_effect(Task *parent, int side);
void create_skate_emitter(Task *parent, int side);
void create_skate_trail(Task *parent, int side);
void create_skate_streak(Task *parent, int point);
void create_point_spray(Task *parent, int point);

/* the icon over a skater, and the model of the graffiti group the skater can
 * spray. icon_scale and group_scale ease between 0 and 1 in 0.2 seconds.
 * group indexes textures and models. it is -1 until the skater first can
 * spray */
typedef struct {
    Task task;
    int visible, group;
    float group_scale;
    int animated;
    float icon_scale;
    TextureList *textures[4];
    Model *models[4];
    Model *icon;
    Motion *motion;
    float frame;
} PlayerMarker;

void update_player_marker(Task *);
void draw_player_marker(Task *);
void init_player_marker(Task *);

/* the spray at the skater's PLAYER_POINT_SPRAY_START. it points at
 * PLAYER_POINT_SPRAY_END during a motion with PLAYER_MOTION_SPRAY, and at
 * target_center while the skater sprays */
typedef struct {
    Task task;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
    int visible;
} PlayerSpray;

void update_player_spray(Task *);
void draw_player_spray(Task *);
void init_player_spray(Task *);

/* a spray at Player.points[index], shown while spray_point_active is set.
 * its model turns a quarter turn about x, and never with the skater */
typedef struct {
    Task task;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
    int index;
    int visible;
} PointSpray;

void update_point_spray(Task *);
void draw_point_spray(Task *);
void init_point_spray(Task *, void *);

/* the two trails behind a skater, and the endpoints each takes this tick */
typedef struct {
    Trail *left, *right;
    Vec3 left_points[2], right_points[2];
} TrailPair;

/* a skater's trails show during an air or surface trick. otherwise they
 * show at the stats' trail_speed or faster, or at trail_speed_8 in
 * ACTION_SURFACE_RUN. destroy_player_trails retires both */
typedef struct {
    Task task;
    int visible;
    TrailPair pair;
} PlayerTrails;

void update_player_trails(Task *);
void draw_player_trails(Task *);
void init_player_trails(Task *, void *);
void destroy_player_trails(Task *);

/* the sparks of one skate, shown while the skater grinds with that skate on
 * the rail. they grow with speed, to full size at 25 km/h */
typedef struct {
    Task task;
    int side, visible;
    float frame;
    Model *model;
    Motion *motion;
} GrindEffect;

void update_grind_effect(Task *);
void draw_grind_effect(Task *);
void init_grind_effect(Task *, void *);

/* the spark emitter of one skate. it creates a spark under TASK_HUD_ROOT on
 * each frame skate_spark_frames sets for the skate. it does so while the
 * skater's motion is ACTION_SKATE or ACTION_SPRINT and boost_timer is set. the
 * skater must also be out of water */
typedef struct {
    Task task;
    int side;
    Vec3 position;
    Angles rotation;
    float size, speed;
} SkateEmitter;

void update_skate_emitter(Task *);
void init_skate_emitter(Task *, void *);

/* a streak along the path of Player.points[point] over the last tick. it
 * shows out of water while the motion has PLAYER_MOTION_STREAK. the point
 * must also move more than 0.5 in the tick */
typedef struct {
    Task task;
    int point, visible;
    Vec3 position, previous;
    int reserved;
    Model *model;
    Motion *motion;
    float frame;
} SkateStreak;

void update_skate_streak(Task *);
void draw_skate_streak(Task *);
void init_skate_streak(Task *, void *);

/* the wake source creates a wake under TASK_HUD_ROOT at the skater's
 * ground_point. it does so each tick the skater is in water faster than
 * 10 km/h */
typedef struct {
    Task task;
    Vec3 position;
    int angle;
    Vec3 scale;
} WakeSource;

void update_wake_source(Task *);

/* a wake that moves on at the velocity of the SkateTrail that left it */
typedef struct {
    Task task;
    Vec3 position, velocity;
    Model *model;
    Motion *motion;
    float frame, speed;
} MovingWake;

void init_moving_wake(Task *, void *);
void update_moving_wake(Task *);
void draw_moving_wake(Task *);

#endif
