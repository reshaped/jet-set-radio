#include "event/script_player.h"
#include "player/player_motion.h"
#include "sound/effect_call.h"

/* a skate clip plays BANK_SKATER's STEP_SOUND at frames FIRST_STEP_FRAME and
 * SECOND_STEP_FRAME */
#define STEP_SOUND 10
#define FIRST_STEP_FRAME 1
#define SECOND_STEP_FRAME 16

void script_player_steps(ScriptPlayer *player, int id)
{
    switch (id) {
    case CLIP_SKATE_SLOW:
    case CLIP_SKATE_MEDIUM:
    case CLIP_SKATE_FAST:
    case CLIP_SKATE_TOP:
    case CLIP_LEAN_NEGATIVE:
    case CLIP_LEAN_NEGATIVE_FAST:
    case CLIP_LEAN_POSITIVE:
    case CLIP_LEAN_POSITIVE_FAST:
    case CLIP_SKATE_ALT:
        if ((int)player->frame == FIRST_STEP_FRAME ||
            (int)player->frame == SECOND_STEP_FRAME) {
            PLAY_EFFECT(EFFECT_CAMERA, &player->task, &player->position,
                        BANK_SKATER, STEP_SOUND);
        }
        break;
    }
}
