#ifndef JGR_DEMO_TRANSITIONS_H
#define JGR_DEMO_TRANSITIONS_H

#include "task/stage.h"
#include "player/skater.h"

typedef struct {
    TransitionStep steps[2];
} DemoPair;
typedef struct {
    TransitionStep steps[3];
} DemoTriple;
typedef struct {
    TransitionStep steps[4];
} DemoLoad;

/* the credits' scripts, which ending_replay runs */
#define STEPS_PER_SKATER 5
extern TransitionStep demo_player_steps[SKATER_COUNT][STEPS_PER_SKATER];
extern DemoPair demo_stage_steps, demo_replay_steps;
/* demo_save_steps begins the save prompt's script, six steps that run on
 * through demo_save_choice and demo_stage1_load's four */
extern TransitionStep demo_save_steps, demo_save_choice;
extern DemoLoad demo_stage1_load, demo_stage2_load, demo_stage3_load,
    demo_stage5_load, demo_stage6_load;
extern DemoTriple demo_stagelast_load;
extern DemoPair demo_stage1_texture, demo_stage2_texture, demo_stage3_texture;
extern DemoPair demo_stagelast_texture, demo_stage5_texture,
    demo_stage6_texture;

#endif
