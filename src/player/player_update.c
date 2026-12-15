#include "timing.h"
#include "system/timer.h"
#include "player/player.h"
#include "player/player_hits.h"
#include "player/player_pose.h"
#include "player/player_command.h"
#include "collision/regions.h"
#include "stages/stage_targets.h"
#include "stages/stage_cells.h"
#include "effect/effect_motion.h"

#pragma opt_common_subs off
void update_player(Player *player)
{
    int i;
    unsigned start = syTmrGetCount();

    if (player->contact && !player->just_spawned) {
        player->position_delta = player->contact->offset;
    } else {
        player->position_delta.x = 0;
        player->position_delta.y = 0;
        player->position_delta.z = 0;
    }
    clear_player_events(player);
    player->probe_delta.x = 0;
    player->probe_delta.y = 0;
    player->probe_delta.z = 0;
    player->previous_position = player->position;
    player->in_water = 0;
    player->recenter_view = 0;
    player->spray_point_active = 0;
    if (player->hit_timer > 0 || player->health < player->stats->health_step) {
        player->aux_motion = AUX_HURT;
    } else {
        player->aux_motion = AUX_SKATING;
    }
    player->head_on_contact = 0;
    if (player_button_held(player->task.parent, PLAYER_BUTTON_R)) {
        player->right_trigger_held = 1;
    } else {
        player->right_trigger_held = 0;
    }
    for (i = STICK_HISTORY - 1; i != 0; --i) {
        player->stick_lengths[i] = player->stick_lengths[i - 1];
        player->stick_angles[i] = player->stick_angles[i - 1];
    }
    player->stick_lengths[0] = player_stick_length(player->task.parent);
    player->stick_angles[0] =
        player->view->angle - player_stick_angle(player->task.parent);

    player->update(player);
    request_camera_recenter(player);
    update_player_motion(player);
    update_player_events(player);
    if (player->hit_lock && player->motion_done) {
        player->hit_lock = 0;
    }
    if (player->hazard_hit_cooldown > 0) {
        --player->hazard_hit_cooldown;
    }
    if (player->duration > 0) {
        --player->duration;
    }
    update_player_points(player);
    create_command(&player->task, (CommandCallback)draw_player_command,
                   (CommandInit)init_player_command,
                   (CommandCallback)destroy_player_command,
                   sizeof(PlayerCommand));
    query_player_contact(&player->previous_position, &player->position,
                         &player->contact, player->task.id);
    /* view_region is the answer to the previous call's query. query_region
     * sets next_view_region to null. check_regions writes it only if a
     * region holds the queried position */
    player->view_region = player->next_view_region;
    query_region(&player->position, &player->next_view_region);
    check_trigger_failure(player);

    if (player->hit_timer > 0) {
        player->aux_motion = AUX_HURT;
        --player->hit_timer;
        if (player->hit_stun_active) {
            player->state = PLAYER_STATE_RECOVERY;
        }
        if (!player->hit_timer) {
            player->hit_stun_active = 0;
            if (count_player_attackers(player)) {
                player->attacker_damage_timer =
                    player->settings->attacker_damage_interval;
            }
        }
    } else if (count_player_attackers(player)) {
        if (player->attacker_damage_timer > 0) {
            --player->attacker_damage_timer;
            if (!player->attacker_damage_timer) {
                damage_player(player, player->stats->damage[DAMAGE_HELD], 1);
            }
        }
    }
    if (player->secondary_timer > 0) {
        --player->secondary_timer;
    }
    if (player->health_flash_timer > 0) {
        --player->health_flash_timer;
    }
    if (player->effect_timer > 0.0F) {
        player->effect_timer -= 1.0F;
    }
    /* target_frame wraps at the length of player_effect_motions[2].
     * draw_player draws a different entry at that frame: entry 17 */
    if (player->stage_target && !player->stage_target->completed) {
        advance_motion(player_effect_motions[2], &player->target_frame,
                       MOTION_STEP, MOTION_LOOP);
    }
    if (player->just_spawned) {
        player->just_spawned = 0;
    }
    advance_player_aux_motion(player);
    ++player->spawn_ticks;
    syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));
}
