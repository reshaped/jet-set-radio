#include "motion/motion.h"

/* from FINAL_PREPARE_CLEAR on, the alternate group samples joint 63 of its
 * model here. draw_stagelast_alt draws stagelast_set23_model under it.
 * update_set00_alternate multiplies it in through stagelast_set00_matrix,
 * which update_stagelast_alt points here */
float stagelast_joint63[4][4];

#pragma aligndata8(stagelast_alt_targets)
JointMatrix stagelast_alt_targets[] = {{63, stagelast_joint63}, {-1, 0}};
/* @bug update_stagelast_alt indexes this by stagelast_phase each tick.
 * phases from FINAL_CLEAR on read past its six entries */
float stagelast_alt_frame_steps[6] = {
#include "content/stagelast_alt_frame_steps.inc"
};
