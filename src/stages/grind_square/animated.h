#ifndef JGR_STAGE6_ANIMATED_H
#define JGR_STAGE6_ANIMATED_H

#include "stages/motion_prop.h"

/* the platform rests at PLATFORM_REST_FRAME. the stage reference's approach
 * plays it back to frame 0. the skater's ride plays it on to its last frame.
 * the ride starts a sound at PLATFORM_SOUND_FRAME */
enum { PLATFORM_REST_FRAME = 27, PLATFORM_SOUND_FRAME = 201 };

enum PlatformState {
    PLATFORM_INIT,
    PLATFORM_WAIT,
    PLATFORM_APPROACH,
    PLATFORM_READY,
    PLATFORM_RETURN,
    PLATFORM_RIDE,
    PLATFORM_WAIT_RESET,
    PLATFORM_REWIND,
    PLATFORM_REMOVE
};

typedef struct {
    Task task;
    int state, timer;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    Motion *motion;
    float frame;
    CollisionGroup *collision;
    Hit *hits;
    CollisionBody *body;
    Hit *body_hits;
    TaskPlacement *placement;
    UvAnimation *scroll;
    SoundEffect *sounds[4];
} Stage6Animated;

/* the UV animation every platform shares. each platform's draw advances it
 * one tick, so n platforms in range run it n times as fast */
extern UvAnimation stage6_prop_scroll;

/* set up the platform from placement and the stage_object_ tables at its
 * index. they must point at group 3's, as spawn_stage6_group3 sets them */
void init_stage6_animated(Stage6Animated *prop, TaskPlacement *placement);
void update_stage6_animated(Stage6Animated *prop);
void draw_stage6_animated(Stage6Animated *prop);
void destroy_stage6_animated(Stage6Animated *prop);

/* sound holds the bank in its high 16 bits and the effect ID in its low 16.
 * play_effect ignores position, so place the effect with
 * position_stage6_effect */
SoundEffect *play_stage6_effect(Task *parent, unsigned sound, Vec3 *position);
void position_stage6_effect(SoundEffect *effect, Vec3 *position);

/* update_stage6_animated places the platform's sounds at
 * stage6_prop_sound_position. that is the platform's position plus
 * stage6_prop_joint_position, where its motion puts the root joint */
extern Vec3 stage6_prop_sound_position, stage6_prop_joint_position;
/* motion_points writes the root joint's position through this */
extern JointPoints *stage6_prop_joint;

#endif
