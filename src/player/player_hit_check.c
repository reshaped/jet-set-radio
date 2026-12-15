#include "timing.h"
#include "hud/hud_meters.h"
#include "player/player_contact_motion.h"
#include "player/player_hits.h"
#include "player/player_sound.h"
#include "player/player.h"
#pragma opt_common_subs off

/* the health a small pickup restores, 20 percent of maximum, and a large one,
 * 50 percent. each rounds down */
#define SMALL_HEALTH_PICKUP(maximum)                                           \
    ((int)((((maximum) << 2) + (unsigned)(maximum)) << 2) / 100)
#define LARGE_HEALTH_PICKUP(maximum) ((maximum) * 50 / 100)

int check_player_hit(Player *player, int *slot, float *strength, int effects)
{
    unsigned i;
    Hit *hit;
    PairHit *pair, *first;
    int group, player_part = -1;
    float speed;

    if (player->just_spawned || player->defeated) {
        return PLAYER_HIT_NONE;
    }

    if (player->flags & PLAYER_COLLECT_SPRAY) {
        for (hit = player->body_hits; hit; hit = hit->next) {
            pair = hit->data;
            if (pair->other_part == BODY_SPRAY_ONE) {
                player->spray_count++;
                play_player_spray_pickup(player);
                player->training_pickup = 1;
                break;
            }
            if (pair->other_part == BODY_SPRAY_FIVE) {
                player->spray_count += 5;
                play_player_spray_pickup(player);
                player->training_pickup = 1;
                break;
            }
        }
    }

    if (player->flags & PLAYER_COLLECT_HEALTH) {
        for (hit = player->body_hits; hit; hit = hit->next) {
            pair = hit->data;
            if (pair->other_part == BODY_HEALTH_SMALL) {
                /* both pickups add through a pointer to Player.health, where
                 * the clamp below names the field */
                int *health;
                *(health = &player->health) +=
                    SMALL_HEALTH_PICKUP(player->max_health);
                if (player->max_health < player->health) {
                    player->health = player->max_health;
                }
                play_player_health_pickup(player);
                create_small_health_effect();
                player->health_flash_timer = GAME_TICKS_PER_SECOND;
                break;
            }
            if (pair->other_part == BODY_HEALTH_LARGE) {
                int *health;
                *(health = &player->health) +=
                    LARGE_HEALTH_PICKUP(player->max_health);
                if (player->max_health < player->health) {
                    player->health = player->max_health;
                }
                play_player_health_pickup(player);
                create_large_health_effect();
                player->health_flash_timer = GAME_TICKS_PER_SECOND;
                break;
            }
        }
    }

    if (player->flags & PLAYER_COLLECT_GRAFFITI) {
        for (hit = player->body_hits; hit; hit = hit->next) {
            pair = hit->data;
            if (pair->other_part == BODY_GRAFFITI_A ||
                pair->other_part == BODY_GRAFFITI_B ||
                pair->other_part == BODY_GRAFFITI_C) {
                player_effect_15(player);
                break;
            }
        }
    }

    if (player->hit_timer > 0) {
        return PLAYER_HIT_NONE;
    }

    /* the earliest entry of player_hit_order that some hit's other_part
     * matches decides. that entry's first hit gives the direction, and its
     * fastest gives the strength. the group is the skater's side that all
     * those hits struck, or IMPACT_CENTER where they differ */
    for (i = 0; i < PLAYER_HIT_PRIORITIES; i++) {
        group = IMPACT_UNSET;
        first = 0;
        speed = 0;
        for (hit = player->body_hits; hit; hit = hit->next) {
            pair = hit->data;
            if (pair->other_part != player_hit_order[i] ||
                hit->id == player->task.id) {
                continue;
            }
            switch (group) {
            case IMPACT_UNSET:
                group = player_hit_group(pair->part);
                break;
            case IMPACT_CENTER:
                break;
            case IMPACT_LEFT:
                if (player_hit_group(pair->part) != IMPACT_LEFT) {
                    group = IMPACT_CENTER;
                }
                break;
            case IMPACT_RIGHT:
                if (player_hit_group(pair->part) != IMPACT_RIGHT) {
                    group = IMPACT_CENTER;
                }
                break;
            }
            if (pair->other_speed > speed) {
                speed = pair->other_speed;
            }
            if (!first) {
                first = pair;
            }
            if (player_part < 0) {
                player_part = pair->part;
            }
        }

        if (player_part >= 0 && effects &&
            !(player->flags & PLAYER_SECONDARY) &&
            !player->follow_turn_locked) {
            switch (((const unsigned *)player_hit_order)[i]) {
            default:
                create_billboard_hit(player, player->task.id, player_part);
                break;
            case BODY_HEAVY:
            case BODY_KNOCKDOWN:
            case BODY_VEHICLE:
            case BODY_VEHICLE_ALT:
            case BODY_OBSTACLE:
                create_attached_hit(player, player->task.id, player_part);
                break;
            case BODY_HIT_SEQUENCE:
                create_hit_sequence(player, player->task.id);
                break;
            case BODY_TRAIL:
                player_voice_12(player);
                create_hit_trail(player, player->task.id, player_part);
                break;
            case BODY_BLAST:
                create_attached_hit(player, player->task.id, player_part);
                create_hit_trail(player, player->task.id, player_part);
                break;
            case BODY_TRIO:
                if (player->secondary_timer <= 0) {
                    create_billboard_hit(player, player->task.id, player_part);
                }
                break;
            }
        }

        if (first) {
            if (slot) {
                *slot = player_impact_direction(player, first, group);
            }
            if (strength) {
                *strength = speed;
            }
            switch (((const unsigned *)player_hit_order)[i]) {
            /* another skater's body, any of its twenty parts */
            case BODY_LEFT_HAND:
            case BODY_LEFT_ELBOW:
            case BODY_LEFT_SHOULDER:
            case BODY_LEFT_CLAVICLE:
            case BODY_RIGHT_HAND:
            case BODY_RIGHT_ELBOW:
            case BODY_RIGHT_SHOULDER:
            case BODY_RIGHT_CLAVICLE:
            case BODY_HEAD:
            case BODY_NECK:
            case BODY_CHEST:
            case BODY_WAIST:
            case BODY_LEFT_SKATE:
            case BODY_LEFT_KNEE:
            case BODY_LEFT_HIP:
            case BODY_RIGHT_SKATE:
            case BODY_RIGHT_KNEE:
            case BODY_RIGHT_HIP:
            case BODY_PELVIS:
            case BODY_ROOT:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_SECONDARY;
                }
                return PLAYER_HIT_SKATER;
            case BODY_GUARD_ALT:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_GUARD;
            case BODY_ENEMY:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_ENEMY;
            case BODY_HEAVY:
            case BODY_VEHICLE:
            case BODY_VEHICLE_ALT:
            case BODY_OBSTACLE:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_HEAVY;
            case BODY_HIT_SEQUENCE:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_SEQUENCE;
            case BODY_BLAST:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_BLAST;
            case BODY_TRAIL:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_TRAIL;
            case BODY_KNOCKDOWN:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_KNOCKDOWN;
            case BODY_TRIO:
                if (player->flags & PLAYER_SECONDARY) {
                    return PLAYER_HIT_NONE;
                }
                if (player->secondary_timer > 0) {
                    return PLAYER_HIT_NONE;
                }
                return PLAYER_HIT_TRIO;
            default:
                for (;;) {
                }
            }
        }
    }
    return PLAYER_HIT_NONE;
}
