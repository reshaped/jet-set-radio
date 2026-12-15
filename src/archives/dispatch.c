#include "archives/requests.h"
#include "task/transition_private.h"

/* point task->reads at row script->value of the table for script->command.
 * the row isn't checked against the table's length. a command with no table
 * leaves reads as it was */
void setup_transition(Transition *task)
{
    switch (task->script->command) {
    case LOAD_LOGO:
        task->reads = logo_loads[task->script->value];
        break;
    case LOAD_TITLE:
        task->reads = title_loads[task->script->value];
        break;
    case LOAD_TITLE_LOGO:
        task->reads = title_logo_loads[task->script->value];
        break;
    case LOAD_GARAGE:
        task->reads = garage_loads[task->script->value];
        break;
    case LOAD_MARK_EDITOR:
        task->reads = mark_editor_loads[task->script->value];
        break;
    case LOAD_PLAYER:
        task->reads = player_loads[task->script->value];
        break;
    case LOAD_EFFECTS:
        task->reads = effects_loads[task->script->value];
        break;
    case LOAD_RIVAL:
        task->reads = rival_loads[task->script->value];
        break;
    case LOAD_SECOND_PLAYER:
        task->reads = second_player_loads[task->script->value];
        break;
    case LOAD_PLAYER_SLOT0:
        task->reads = player_slot0_loads[task->script->value];
        break;
    case LOAD_PLAYER_SLOT1:
        task->reads = player_slot1_loads[task->script->value];
        break;
    case LOAD_PLAYER_SLOT2:
        task->reads = player_slot2_loads[task->script->value];
        break;
    case LOAD_PLAYER_SLOT3:
        task->reads = player_slot3_loads[task->script->value];
        break;
    case LOAD_ENEMY:
        task->reads = enemy_loads[task->script->value];
        break;
    case LOAD_STAGE:
        task->reads = stage_loads[task->script->value];
        break;
    case LOAD_MISSION_DATA:
        task->reads = mission_data_loads[task->script->value];
        break;
    case LOAD_MISSION_SET:
        task->reads = mission_set_loads[task->script->value];
        break;
    case LOAD_DEMO:
        task->reads = demo_loads[task->script->value];
        break;
    case LOAD_EVENT:
        task->reads = event_loads[task->script->value];
        break;
    case LOAD_REPLAY:
        task->reads = replay_loads[task->script->value];
        break;
    case LOAD_STAGE1_AREA:
        task->reads = stage1_area_loads[task->script->value];
        break;
    case LOAD_STAGE2_AREA:
        task->reads = stage2_area_loads[task->script->value];
        break;
    case LOAD_STAGE3_ZONE:
        task->reads = stage3_zone_loads[task->script->value];
        break;
    case LOAD_FONT_TEXTURE:
        task->reads = font_texture_loads[task->script->value];
        break;
    case LOAD_FONT_ENGLISH:
        task->reads = font_english_loads[task->script->value];
        break;
    case LOAD_FONT_JAPANESE:
        task->reads = font_japanese_loads[task->script->value];
        break;
    case LOAD_PROMO:
        task->reads = promo_loads[task->script->value];
        break;
    case LOAD_GRAFFITI:
        task->reads = graffiti_loads[task->script->value];
        break;
    case LOAD_LOADING:
        task->reads = loading_loads[task->script->value];
        break;
    case LOAD_OPTIONS:
        task->reads = options_loads[task->script->value];
        break;
    case LOAD_OPTIONS_FONT:
        task->reads = options_font_loads[task->script->value];
        break;
    case LOAD_SOUND:
        task->reads = sound_loads[task->script->value];
        break;
    case LOAD_FONT_MAIN:
        task->reads = font_main_loads[task->script->value];
        break;
    case LOAD_TUTORIAL:
        task->reads = tutorial_loads[task->script->value];
        break;
    }
}
