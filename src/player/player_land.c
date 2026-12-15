#include "player/contact_tags.h"
#include "player/player_hits.h"
#include "player/player_movement.h"
#include "player/player_sound.h"
#include "player/player.h"

/* the land-higher lesson counts a landing on a LAND_HIGHER_TAG contact more
 * than LAND_HIGHER_RISE above Player.floor_height, the takeoff's height */
enum { LAND_HIGHER_TAG = 17 };
#define LAND_HIGHER_RISE 5.0F
/* the least drop from Player.air_peak_y that lands soft, medium or hard. a
 * shorter drop resumes idle */
#define SOFT_LANDING_DROP 5.0F
#define MEDIUM_LANDING_DROP 20.0F
#define HARD_LANDING_DROP 40.0F

void land_player(Player *player, int action)
{
    int next;
    float drop;

    if (player->position.y > player->floor_height + LAND_HIGHER_RISE &&
        player->extension_hits &&
        player->extension_hits->tag == LAND_HIGHER_TAG) {
        player->training_move = TRAINING_LAND_HIGHER;
    }

    if (player->air_motion_phase == AIR_LONG_FALL) {
        if (player->air_timer > 0) {
            next = RESUME_LAND_DROP;
        } else {
            player_stagger_hit(player);
            player_sound_7(player);
            return;
        }
    } else {
        switch (action) {
        case CONTACT_BUMP_LEFT:
            next = RESUME_BUMP_LEFT;
            break;
        case CONTACT_BUMP_RIGHT:
            next = RESUME_BUMP_RIGHT;
            break;
        case CONTACT_GROUND_SLIDE:
            reset_player_combo(player);
            /* fall through */
        case CONTACT_GROUND:
            drop = player->air_peak_y - player->position.y;
            if (drop < SOFT_LANDING_DROP) {
                next = RESUME_FINISH_IDLE;
            } else if (drop < MEDIUM_LANDING_DROP) {
                next = RESUME_LAND_SOFT;
            } else if (drop < HARD_LANDING_DROP) {
                next = RESUME_LAND_MEDIUM;
            } else {
                next = RESUME_LAND_HARD;
            }
            break;
        case CONTACT_STAGGER_BACK:
            player_stagger_reverse(player);
            return;
        case CONTACT_DAMAGE_BACK:
            player_stagger_reverse_damage(player);
            return;
        case CONTACT_HAZARD_BACK:
            player_stagger_reverse(player);
            return;
        default:
            /* @bug player_wall_land passes on the forward contacts too,
             * CONTACT_STAGGER_FORWARD to CONTACT_HAZARD_FORWARD. no case takes
             * them, so a wall ride that meets one loops forever here */
            for (;;) {
            }
        }
    }

    play_player_contact(player);
    if (player->surface_jump &&
        has_contact_tag(player->primary_tag, hit_tags_10_9)) {
        float speed = player->vertical_speed;
        if (speed < 0) {
            speed = -speed;
        }
        player->speed = speed;
        player_resume(player, RESUME_LAND_DROP);
    } else if (player->resume_action_override) {
        player_resume(player, player->resume_action_override);
    } else {
        player_resume(player, next);
    }
}

void player_set_air_tilt(Player *player)
{
    player->angle_x = 0;
    player->angle_z = 0;
    if (player->reverse_air_tilt) {
        if (player->heading_grade > 0) {
            if (player->speed < 0) {
                player->air_tilt = player->heading_grade;
            } else {
                player->air_tilt = 0;
            }
        } else {
            if (player->speed < 0) {
                player->air_tilt = 0;
            } else {
                player->air_tilt = player->heading_grade;
            }
        }
    } else {
        if (player->heading_grade > 0) {
            if (player->speed < 0) {
                player->air_tilt = 0;
            } else {
                player->air_tilt = player->heading_grade;
            }
        } else {
            if (player->speed < 0) {
                player->air_tilt = player->heading_grade;
            } else {
                player->air_tilt = 0;
            }
        }
    }
}
