#include "player/player.h"
#include "graffiti/graffiti_score.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "graffiti/graffiti_strokes.h"
#include "system/member_offset.h"

/* each spray at a target of no group adds SPRAY_PROGRESS toward
 * STROKE_COMPLETE. ten sprays thus fill its stroke from 0. each also scores
 * SPRAY_POINTS. a group target with no TargetPoints scores GROUP_SPRAY_POINTS
 * as its strokes start */
enum { SPRAY_POINTS = 300, SPRAY_PROGRESS = 29, GROUP_SPRAY_POINTS = 500 };

#pragma opt_propagation off
#pragma opt_common_subs off

int try_player_spray(Player *player)
{
    unsigned *progress;
    TargetState *target;
    int group;
    unsigned progress_offset;

    if (player->flags & PLAYER_DISABLE_SPRAY) {
        return 0;
    }
    if (player->target &&
        player_button_pressed(player->task.parent, PLAYER_BUTTON_L)) {
        target = player->target;
        if (target->completed) {
            player->target = 0;
            return 0;
        }
        group = target->object->group;
        if (group && !target->point_count && target->spray_started) {
            player->target = 0;
            return 0;
        }
        if (!group && target->stroke) {
            player->target = 0;
            return 0;
        }

        if (count_player_attackers(player)) {
            player_effect_11(player);
            return 0;
        }
        if (player->spray_count <= 0) {
            player_effect_11(player);
            return 0;
        }

        if (!player->target->object->group) {
            if (!player->target->spray_started) {
                player->target->stroke = 0;
                player->target->spray_started = 1;
            }
            award_direct_points(player, SPRAY_POINTS);
            /* the add goes through a pointer formed from progress's byte
             * offset, where player->target->progress names the same word */
            progress_offset = MEMBER_OFFSET(TargetState, progress);
            progress = (unsigned *)((char *)player->target + progress_offset);
            *progress += SPRAY_PROGRESS;
            if (player->target->progress >= STROKE_COMPLETE) {
                ++player->target->stroke;
                player->target->progress = 0;
                start_target_stroke(player, player->target);
                player_voice_0(player);
                player_effect_13(player);
            }
            refresh_target_paint(player->target);
            player->group_spray = 0;
        } else if (!player->target->point_count) {
            player->target->spray_started = 1;
            player_voice_0(player);
            player_effect_13(player);
            award_direct_points(player, GROUP_SPRAY_POINTS);
            if (player->flags & PLAYER_ALT_GROUP_STROKE) {
                start_group_stroke_alt(player, player->target);
            } else {
                start_group_stroke(player, player->target);
            }
            skip_player_graffiti_trigger(player);
            player->group_spray = 1;
            player->training_group_spray = 1;
        } else {
            return 1;
        }

        player->spraying = 1;
        player->target_center = player->target->center;
        player->target_normal = player->target->normal;
        player->spray_frame = 0;
        player->spray_motion = choose_graffiti_motion(player);
        clear_player_overlay(player, 1);
        --player->spray_count;
    }
    return 0;
}
