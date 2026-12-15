#ifndef JGR_STAGELAST_SET00_H
#define JGR_STAGELAST_SET00_H

#include "collision/model.h"
#include "textures/texture.h"
#include "stages/stage_targets.h"
#include "sound/playback.h"

typedef struct Set00Task {
    Task task;
    int reserved[4];
    unsigned char reserved_before_state, state, previous, reserved_after_state;
    /* the ticks left before set00's next sound, counted only while none
     * plays. each sound sets it as it starts: 7 seconds, less 0.7 for each
     * step stagelast_phase has taken */
    int sound_timer;
    /* current is the pose drawn. from keeps the pose current had when state
     * last changed. weight, rising from 0 to 1, blends from that pose into
     * motion */
    Motion *current, *from, *motion;
    float frame, weight;
    short base_frame, left_frame, right_frame;
    unsigned short texture_timer;
    CollisionGroup *base, *alternate;
    TargetState *target;
    Model *effect;
    Motion *effect_motion;
    float effect_frame;
    SoundEffect *sound;
} Set00Task;

typedef void (*Set00TaskStep)(Set00Task *);

/* the final stage's progress, in stagelast_phase. each of the four group
 * targets advances it once, so the last of them brings it to FINAL_CONTACT.
 * set00 advances it past FINAL_PREPARE_CLEAR when its target is completed.
 * update_final_stage advances it past FINAL_CONTACT, FINAL_CLEAR and
 * FINAL_WAIT_CLEAR */
enum FinalPhase {
    FINAL_START,
    FINAL_FIRST_TARGET,
    FINAL_SECOND_TARGET,
    FINAL_PREPARE_CONTACT,
    FINAL_CONTACT,
    FINAL_PREPARE_CLEAR,
    FINAL_CLEAR,
    FINAL_WAIT_CLEAR,
    FINAL_DONE
};

/* update_stagelast_alt sets stagelast_contact when the skater touches the
 * LastGroup in FINAL_CONTACT. it stays set until the contact camera ends */
extern int stagelast_phase, stagelast_contact;

/* a nonzero object gives the LastGroup a target */
void create_stagelast_alt(Task *parent, StageObject *object);
/* the matrix set00 follows from FINAL_PREPARE_CLEAR on */
extern float (*stagelast_set00_matrix)[4];
extern float stagelast_set00_joints[2][4][4];

/* motion_matrices writes joints 4 and 7 of set00's base model into
 * stagelast_set00_joints. draw_set00_base draws the left and right pair
 * motions there */
extern JointMatrix stagelast_set00_targets[];
extern Vec3 stagelast_set00_position, stagelast_set00_offset;

/* the step animate_set00 calls when a state's motion ends, by Set00State */
extern Set00TaskStep stagelast_set00_steps[];

extern Model *stagelast_set00_model, *stagelast_set01_model;
extern Model *stagelast_set02_model, *stagelast_set03_model;
extern Model *stagelast_set04_model, *stagelast_set06_model,
    *stagelast_set17_model;
extern TextureList *stagelast_set00_textures, *stagelast_set01_textures;
extern TextureList *stagelast_set02_textures, *stagelast_set03_textures;
extern TextureList *stagelast_set04_textures, *stagelast_set06_textures,
    *stagelast_set17_textures;
extern Motion *stagelast_set00_motion, *stagelast_set17_motions[],
    *stagelast_pair_motions[];
extern CollisionModel *stagelast_set00_collision, *stagelast_set01_collision;

/* set00's target is made from the first stage object here */
extern StageObject **stagelast_set17_targets;

/* set00 keeps the pointer, so matrix must stay live while set00 uses it */
void set_stagelast_matrix(float matrix[4][4]);
/* rotate list's first count names by one: each takes the next one's place,
 * and the first goes last. list must hold a name even when count is 0 */
void cycle_set00_textures(Set00Task *actor, TextureList *list, int count);
void update_set00_base(Set00Task *actor);
void update_set00_alternate(Set00Task *actor);
/* draw set00's base model and set02. while queue_busy is 0 or
 * stagelast_phase is past FINAL_START, also draw set17 in current's pose.
 * then draw set04 and set06 at each of stagelast_set00_joints, in its pair
 * motion. the caller must have pushed a matrix, which this pops before the
 * pair motions. it pushes a copy of the matrix below before it returns */
void draw_set00_base(Set00Task *actor);
void draw_set00_alternate(Set00Task *actor);
void update_set00_sound(Set00Task *actor);

/* Set00Task.state, which indexes stagelast_set17_motions and
 * stagelast_set00_steps */
enum Set00State {
    SET00_FINISH_0,
    SET00_FINISH_1,
    SET00_LOOP,
    SET00_VARIATION,
    SET00_REWIND
};

void finish_set00_motion_0(Set00Task *actor);
void finish_set00_motion_1(Set00Task *actor);
/* at each end of SET00_LOOP, play SET00_VARIATION one time in ten, and
 * otherwise play the loop again */
void advance_set00_loop(Set00Task *actor);
void finish_set00_variation(Set00Task *actor);
void rewind_set00_motion(Set00Task *actor);

#endif
