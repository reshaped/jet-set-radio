#ifndef JGR_MEMBER_EFFECT_H
#define JGR_MEMBER_EFFECT_H

#include "enemy/squad/member_assets.h"
#include "draw/material.h"
#include "enemy/enemy_groups.h"

enum MemberEffectState {
    MEMBER_EFFECT_TARGET,
    MEMBER_EFFECT_ARC,
    MEMBER_EFFECT_START,
    MEMBER_EFFECT_ADVANCE,
    MEMBER_EFFECT_FINISH
};

/* MemberEffect.aim picks a heading and a distance. the effect aims that
 * distance past where the skater would be in half a second, along that
 * heading. it flies there in half a second. MEMBER_AIM_DIRECT and
 * MEMBER_AIM_LEAD keep the skater's heading. MEMBER_AIM_OFFSET turns it
 * 45 degrees either way at random */
#define MEMBER_AIM_DIRECT 0
#define MEMBER_AIM_OFFSET 1
#define MEMBER_AIM_LEAD 2
#define MEMBER_AIM_COUNT 3
/* the distances MEMBER_AIM_OFFSET and MEMBER_AIM_LEAD add. MEMBER_AIM_DIRECT
 * adds none */
#define OFFSET_AIM_DISTANCE 10
#define LEAD_AIM_DISTANCE 30

/* an attack's effect starts this far above its member or vehicle */
#define MEMBER_EFFECT_HEIGHT 10

/* past overlay frame EFFECT_FADE_FRAME, member_effect_advance lowers
 * color.alpha by EFFECT_FADE_STEP a tick, from 0 */
#define EFFECT_FADE_FRAME 60
#define EFFECT_FADE_STEP (1.0F / 60.0F)

typedef struct {
    Task task;
    int state;
    NinjaMaterial color;
    Vec3 position;
    Angles rotation;
    float speed, vertical_speed;
    unsigned flags, aim, arc_ticks;
    Model *model, *overlay_model;
    Motion *motion, *overlay;
    float frame, overlay_frame;
    Segment *segment;
    Hit *hits;
    CollisionBody *body;
    Hit *body_hits;
    SoundEffect *sound;
} MemberEffect;

#define EFFECT(t) ((MemberEffect *)(t))

/* create a MemberEffect under task, at position. aim is a MEMBER_AIM_* value */
void create_member_effect(Task *task, Vec3 *position, unsigned aim);
void target_member_effect(Task *);
void offset_member_effect(Task *);
void lead_member_effect(Task *);
void register_member_effect(Task *);

/* move the effect speed units along its rotation, in x and z only.
 * member_effect_arc moves y */
void advance_member_effect(Task *);
extern NinjaMaterial member_effect_initial_color;
extern TaskCallback member_effect_states[];
extern BoundingSphere riot_police_bounds;
extern Angles direct_aim_angles, offset_aim_angles, lead_aim_angles;

#endif
