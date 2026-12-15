#include "event/script_partner.h"
#include "event/script_effect_table.h"
#include "event/script_motion.h"
#include "player/player_assets.h"
#include "player/skater.h"

int script_partner_blending(ScriptPartner *partner)
{
    int blending;

    switch (partner->state) {
    case SKATER_BLEND:
        blending = 1;
        break;
    default:
        blending = 0;
        break;
    }
    return blending;
}

void blend_script_partner(ScriptPartner *partner, int next_state)
{
    partner->next_state = next_state;
    partner->state = SKATER_BLEND;
}

int script_partner_id(int selector)
{
    int id = SKATER_BEAT;
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        id = scene->selection.character;
    }
    switch (selector) {
    case 1:
        id = SKATER_BEAT;
        break;
    case 2:
        id = SKATER_GUM;
        break;
    case 3:
        id = SKATER_TAB;
        break;
    case 4:
        id = SKATER_COMBO;
        break;
    case 5:
        id = SKATER_SLATE;
        break;
    case 6:
        id = SKATER_PIRANHA;
        break;
    case 7:
        id = SKATER_CUBE;
        break;
    case 8:
        id = SKATER_MEW;
        break;
    case 9:
        id = SKATER_YOYO;
        break;
    case 10:
        id = SKATER_GARAM;
        break;
    case 11:
        id = SKATER_POISON_JAM;
        break;
    case 12:
        id = SKATER_LOVE_SHOCKERS;
        break;
    case 13:
        id = SKATER_NOISE_TANKS;
        break;
    case 14:
        id = SKATER_POISON_JAM_ALT;
        break;
    }
    return id;
}

Vec3 *script_partner_curve(int id)
{
    return script_motion_curve(id, script_partner_ease_in,
                               script_partner_ease_out);
}

void set_partner_accessory(ScriptPartner *partner, int index)
{
    partner->extra_texture = player_texture_5(partner->skater);
    partner->extra_model = player_model_5(partner->skater);
    partner->extra_motion = player_extra_motions(partner->skater)[index];
}
