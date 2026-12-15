/* a replay script per district. after a soft reset from the pad, the main
 * task hands the transition task the next district's row. each row loads
 * four graffiti images and the title, then the district's stage and a
 * replay. STAGE_FINAL's row, which no reset selects, repeats
 * STAGE_BENTEN's. STAGE_BANTAM's row loads its replay without a stage */
#include "task/transition_tables.h"
#include "task/transition_private.h"

#pragma aligndata8(attract_replays)
ReplayScripts attract_replays = {{
#include "content/attract_replays.inc"
}};
