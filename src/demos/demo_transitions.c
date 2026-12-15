#include "event/demo_transitions.h"
#include "task/transition_private.h"

TransitionStep demo_player_steps[SKATER_COUNT][STEPS_PER_SKATER] = {
#include "content/demo_player_steps.inc"
};

DemoPair demo_stage_steps = {{
#include "content/demo_stage_steps.inc"
}};
DemoPair demo_replay_steps = {{
#include "content/demo_replay_steps.inc"
}};

/* the original's ending_save_prompt passes the transition only
 * &demo_save_steps. the transition reads all six steps from there, so the
 * three definitions below must keep this order */
TransitionStep demo_save_steps = {LOAD_FONT_MAIN, 0};
TransitionStep demo_save_choice = {LOAD_TITLE, 0};
DemoLoad demo_stage1_load = {{
#include "content/demo_stage1_load.inc"
}};

/* update_demo_stage runs a district's load script, and its texture script
 * once the garage closes. the scripts' names follow StageGroup order from
 * stage1, STAGE_SHIBUYA's, with stagelast in STAGE_FINAL's place */
DemoLoad demo_stage2_load = {{
#include "content/demo_stage2_load.inc"
}};
DemoLoad demo_stage3_load = {{
#include "content/demo_stage3_load.inc"
}};
DemoTriple demo_stagelast_load = {{
#include "content/demo_stagelast_load.inc"
}};
DemoLoad demo_stage5_load = {{
#include "content/demo_stage5_load.inc"
}};
DemoLoad demo_stage6_load = {{
#include "content/demo_stage6_load.inc"
}};

DemoPair demo_stage1_texture = {{
#include "content/demo_stage1_texture.inc"
}};
DemoPair demo_stage2_texture = {{
#include "content/demo_stage2_texture.inc"
}};
DemoPair demo_stage3_texture = {{
#include "content/demo_stage3_texture.inc"
}};
DemoPair demo_stagelast_texture = {{
#include "content/demo_stagelast_texture.inc"
}};
DemoPair demo_stage5_texture = {{
#include "content/demo_stage5_texture.inc"
}};
DemoPair demo_stage6_texture = {{
#include "content/demo_stage6_texture.inc"
}};
