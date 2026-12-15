#include "player/skater.h"
#include "task/stage.h"
#include "object/scene_load.h"
/* common subexpression elimination is off for the whole file */
#pragma opt_common_subs off
#include "text/menu.h"
#include "menu/garage_challenge.h"
#include "task/scene.h"
#include "save/settings.h"

FadeTask *challenge_fade;
const char *challenge_text[GARAGE_SKATERS];
signed char challenge_available[GARAGE_SKATERS];

/* selected starts at the first challenger in challenge_order, Pots as
 * CHALLENGE_POTS. with no challenger it stays 0, which is no challenge slot */
void init_garage_challenge(Task *task)
{
    long i;

    CHALLENGE(task)->state = CHALLENGE_START;
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        garage_active_motions[i] = garage_challenge_motions[i];
        garage_frames[i] = 0;
        if (game_settings.characters[i] == SKATER_CHALLENGER) {
            challenge_available[i] = 1;
        } else {
            challenge_available[i] = -1;
        }
    }
    challenge_available[SKATER_BEAT] = -1;
    challenge_available[SKATER_GUM] = -1;
    challenge_available[SKATER_TAB] = -1;
    {
        ChallengeOrder order = challenge_order;
        CHALLENGE(task)->selected = 0;
        for (i = FIRST_CHALLENGE; i < CHALLENGE_ORDER_LENGTH; ++i) {
            if (game_settings.characters[order.characters[i]] ==
                SKATER_CHALLENGER) {
                if (order.characters[i] == SKATER_POTS) {
                    CHALLENGE(task)->selected = CHALLENGE_POTS;
                } else {
                    CHALLENGE(task)->selected = order.characters[i];
                }
                break;
            }
        }
    }
    CHALLENGE(task)->cancelled = 0;
    CHALLENGE(task)->choice = CHALLENGE_ACCEPT;
    CHALLENGE(task)->camera_frame = 0;
    /* this first caption comes from map_text through a volatile pointer, for
     * the original's bytes. the plain spelling is map_text[35] */
    {
        const char **labels = *(const char **volatile *)&map_text;
        challenge_text[SKATER_COMBO] = labels[35];
    }
    challenge_text[SKATER_SLATE] = map_text[41];
    challenge_text[SKATER_PIRANHA] = map_text[36];
    challenge_text[SKATER_CUBE] = map_text[39];
    challenge_text[SKATER_MEW] = map_text[38];
    challenge_text[SKATER_YOYO] = map_text[40];
    challenge_text[SKATER_GARAM] = map_text[37];
#ifdef JGR_JP
    challenge_text[SKATER_POISON_JAM] = map_text[39];
    challenge_text[SKATER_LOVE_SHOCKERS] = map_text[39];
    challenge_text[CHALLENGE_POTS] = map_text[39];
#else
    challenge_text[SKATER_POISON_JAM] = map_text[37];
    challenge_text[SKATER_LOVE_SHOCKERS] = map_text[37];
    challenge_text[CHALLENGE_POTS] = map_text[37];
#endif
    if (game_settings.characters[SKATER_COMBO] == SKATER_CHALLENGER ||
        game_settings.characters[SKATER_CUBE] == SKATER_CHALLENGER) {
        Scene *scene = (Scene *)find_task(TASK_SCENE);
        scene->selection.character = SKATER_CUBE;
        scene->selected_skater = SKATER_BEAT;
        scene->selection.stage_group = STAGE_SHIBUYA;
        scene->selection.stage_index = 6;
        ensure_scene_loader();
        CHALLENGE(task)->forced = 1;
    } else {
        CHALLENGE(task)->forced = 0;
    }
}
