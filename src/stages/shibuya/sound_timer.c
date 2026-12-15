#include "stages/stage_time.h"

/* update_stage1_sound counts its ticks here. a sound starts only when the
 * count is a multiple of 30 seconds. start_shibuya_stage sets the count
 * to 1 */
unsigned stage1_sound_timer;
