#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "player/player.h"
#include "collision/contact.h"
#pragma opt_common_subs off

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* how far maintain_wall_ride lets the skater's travel along a wall turn from
 * its heading, against Player.wall_side's way */
enum { WALL_TURN_SLACK = 5 * ANGLE_FULL_TURN / 360 };

int player_surface_contact_state(Player *player)
{
    Hit *hit;
    int angle;
    int delta;
    CapsuleHit *wall;
    int wall_angle;
    unsigned contacts;
    HitSettings *settings;

    if (player->secondary_hits[0]) {
        player->secondary_tag = player->secondary_hits[0]->tag;
    } else if (player->secondary_hits[1]) {
        player->secondary_tag = player->secondary_hits[1]->tag;
    }
    player->contact_speed_limit = NO_CONTACT_SPEED_LIMIT;
    if (player->hazard_hit_cooldown <= 0) {
        hit = find_contact_hit(player->secondary_hits[1], hit_tag_27);
        if (hit) {
            player_apply_impulse(player);
            resolve_player_capsules(player, secondary_contact_tags,
                                    secondary_contact_tags_narrow, 0);
            player->hazard_hit_cooldown = player->settings->hazard_hit_interval;
            angle = player_wall_angle(player, hit->data);
            if (ABS(angle_delta(player->angle, angle)) < ANGLE_QUARTER_TURN) {
                return CONTACT_HAZARD_FORWARD;
            }
            return CONTACT_HAZARD_BACK;
        }
    }

    hit = player_secondary_contact(player);
    if (hit) {
        player->contact_speed_limit = player->settings->contact_speed;
        player_apply_impulse(player);
        wall = hit->data;
        angle = player_projected_angle(player, wall);
        delta = angle_delta(player->angle, angle);
        contacts = resolve_player_capsules(player, secondary_contact_tags,
                                           secondary_contact_tags_narrow, 0);
        if ((ABS(delta) < player->settings->contact_angle &&
             (contacts == 1 || !player->head_on_contact)) ||
            has_contact_tag(player->primary_tag, hit_tags_5_31_61)) {
            player->angle = angle;
            return CONTACT_GROUND_SLIDE;
        }
        if (ABS(player->speed) <=
            (settings = player->settings)->contact_speed) {
            player->contact_speed_limit = settings->slow_contact_speed;
            return CONTACT_GROUND_SLIDE;
        }
        if (ABS(delta) < settings->slide_angle) {
            player->angle = angle;
            if (player->speed < 0) {
                if (delta > 0) {
                    return CONTACT_BUMP_LEFT;
                }
                return CONTACT_BUMP_RIGHT;
            }
            if (delta > 0) {
                return CONTACT_BUMP_RIGHT;
            }
            return CONTACT_BUMP_LEFT;
        }
        wall_angle = player_wall_angle(player, wall);
        if (ABS(angle_delta(player->angle, wall_angle)) < ANGLE_QUARTER_TURN) {
            player->angle = wall_angle;
            if (ABS(player->speed) < player->settings->rebound_speed) {
                return CONTACT_STAGGER_FORWARD;
            }
            return CONTACT_DAMAGE_FORWARD;
        }
        player->angle = wall_angle + ANGLE_HALF_TURN;
        if (ABS(player->speed) < player->settings->rebound_speed) {
            return CONTACT_STAGGER_BACK;
        }
        return CONTACT_DAMAGE_BACK;
    }
    return CONTACT_GROUND;
}

int player_air_contact_state(Player *player)
{
    Hit *hit;
    int angle;
    int delta;
    CapsuleHit *wall;
    int wall_angle;
    HitSettings *settings;

    if (player->secondary_hits[0]) {
        player->secondary_tag = player->secondary_hits[0]->tag;
    } else if (player->secondary_hits[1]) {
        player->secondary_tag = player->secondary_hits[1]->tag;
    }
    hit = find_contact_hit(player->secondary_hits[0], all_secondary_hit_tags);
    if (!hit) {
        hit =
            find_contact_hit(player->secondary_hits[1], all_secondary_hit_tags);
        if (!hit) {
            return CONTACT_AIR;
        }
    }

    player_apply_push(player);
    wall = hit->data;
    angle = player_projected_angle(player, wall);
    delta = angle_delta(player->angle, angle);
    if (has_contact_tag(hit->tag, wall_ride_tags) &&
        player_above_floor(player) &&
        ABS(delta) < player->settings->wall_entry_angle) {
        resolve_player_capsules(player, all_secondary_hit_tags,
                                all_secondary_hit_tags, 0);
        player->angle = angle;
        wall_angle = game_angle(wall->plane.normal.x, wall->plane.normal.z);
        if (player->speed < 0) {
            if (angle_delta(player->angle, wall_angle) > 0) {
                player->wall_side = 0;
            } else {
                player->wall_side = 1;
            }
        } else {
            if (angle_delta(player->angle, wall_angle) > 0) {
                player->wall_side = 1;
            } else {
                player->wall_side = 0;
            }
        }
        player->wall_height = player->position.y;
        player->wall_plane = wall->plane;
        return CONTACT_WALL_RIDE;
    }

    if (ABS(delta) < (settings = player->settings)->wall_align_angle) {
        if (resolve_player_capsules(player, all_secondary_hit_tags,
                                    all_secondary_hit_tags, 0) == 1) {
            player->angle = player_projected_angle(player, wall);
        }
        return CONTACT_AIR_SLIDE;
    }
    if (ABS(player->speed) < settings->wall_deflect_speed) {
        if (resolve_player_capsules(player, all_secondary_hit_tags,
                                    all_secondary_hit_tags, 0)) {
            player->angle_x = 0;
            player->angle_z = 0;
        }
        return CONTACT_AIR_SLIDE;
    }
    if (ABS(delta) < settings->wall_deflect_angle) {
        player->angle = player_projected_angle(player, wall);
        resolve_player_capsules(player, all_secondary_hit_tags,
                                all_secondary_hit_tags, 0);
        if (player->speed < 0) {
            if (delta > 0) {
                return CONTACT_AIR_BUMP_LEFT;
            }
            return CONTACT_AIR_BUMP_RIGHT;
        }
        if (delta > 0) {
            return CONTACT_AIR_BUMP_RIGHT;
        }
        return CONTACT_AIR_BUMP_LEFT;
    }
    resolve_player_capsules(player, all_secondary_hit_tags,
                            all_secondary_hit_tags, 0);
    wall_angle = player_wall_angle(player, wall);
    if (ABS(angle_delta(wall_angle, player->angle)) < ANGLE_QUARTER_TURN) {
        player->angle = wall_angle;
        if (ABS(player->speed) < player->settings->wall_impact_speed) {
            return CONTACT_AIR_REBOUND_FORWARD;
        }
        return CONTACT_AIR_STAGGER_FORWARD;
    }
    player->angle = wall_angle + ANGLE_HALF_TURN;
    if (ABS(player->speed) < player->settings->wall_impact_speed) {
        return CONTACT_AIR_REBOUND_BACK;
    }
    return CONTACT_AIR_STAGGER_BACK;
}

int maintain_wall_ride(Player *player)
{
    Hit *hit;
    int angle;
    CapsuleHit *wall;
    int delta, side;

    hit = find_contact_hit(player->secondary_hits[0], all_secondary_hit_tags);
    if (!hit) {
        hit =
            find_contact_hit(player->secondary_hits[1], all_secondary_hit_tags);
        if (!hit) {
            return CONTACT_AIR;
        }
    }

    if (has_contact_tag(hit->tag, wall_ride_tags)) {
        wall = hit->data;
        angle = player_projected_angle(player, wall);
        delta = angle_delta(player->angle, angle);
        side = player->wall_side;
        if ((!side && delta >= -WALL_TURN_SLACK &&
             delta < player->settings->wall_follow_angle) ||
            (side && delta <= WALL_TURN_SLACK &&
             delta > -player->settings->wall_follow_angle)) {
            resolve_player_capsules(player, wall_ride_tags, wall_ride_tags,
                                    player->stats->wall_reach -
                                        player->stats->wall_radius);
            if (resolve_player_capsules(player, secondary_tags_no_4_10,
                                        secondary_tags_no_4_10, 0)) {
                return CONTACT_AIR;
            }
            player->angle = angle;
            player->wall_height = player->position.y;
            player->wall_plane = wall->plane;
            return CONTACT_WALL_RIDE;
        }
    }
    resolve_player_capsules(player, all_secondary_hit_tags,
                            all_secondary_hit_tags, 0);
    return CONTACT_AIR;
}
