#ifndef JGR_STAGELAST_ALT_H
#define JGR_STAGELAST_ALT_H

#include "enemy/final/stagelast_set00.h"
#include "effect/effect_motion.h"
#include "task/queue.h"

/* a LastGroup.flags bit, which update_stagelast_alt sets from
 * FINAL_PREPARE_CLEAR on */
enum { FINAL_ALT_CLEAR = 1 };

typedef struct {
    Task task;
    unsigned short state, flags;
    Model *model;
    TextureList *textures;
    Motion *motion, *collision_motion;
    float frame;
    CollisionGroup *base, *alternate;
    Hit *hits;
    Model *alternate_model;
    TargetState *target;
    Model *effect;
    Motion *effect_motion;
    float effect_frame;
    int reserved;
} LastGroup;

/* the matrix of joint 63 of the LastGroup's model, which motion_matrices
 * writes through stagelast_alt_targets */
extern float stagelast_joint63[4][4];

/* in FINAL_CONTACT, the skater touching the group sets stagelast_contact.
 * from FINAL_PREPARE_CLEAR on, set00 follows the group's joint 63 */
void update_stagelast_alt(LastGroup *group);
void draw_stagelast_alt(Task *task);

/* the frames the group's motion advances a tick, by stagelast_phase */
extern float stagelast_alt_frame_steps[];
extern JointMatrix stagelast_alt_targets[];

#endif
