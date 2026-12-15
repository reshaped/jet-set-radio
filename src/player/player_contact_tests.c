#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "player/player.h"
#include "collision/contact.h"
#pragma opt_common_subs off

/* the byte offset of Player.probe_offsets. test_player_ground reaches
 * probe_offsets[i] as vec_at(player, i) plus this offset, where plain C would
 * write &player->probe_offsets[i] */
#ifdef __MWERKS__
#define PROBE_OFFSET ((unsigned)&((Player *)0)->probe_offsets)
#else
#include <stddef.h>
#define PROBE_OFFSET offsetof(Player, probe_offsets)
#endif

#pragma opt_propagation off
int test_player_ground(Player *player, int *tags)
{
    Hit *hit;
    SegmentHit *surface;
    int i;
    int result;
    Vec3 *delta;
    int hit_offset;

    if (player->just_spawned) {
        player->contact_speed_limit = NO_CONTACT_SPEED_LIMIT;
        return CONTACT_GROUND;
    }
    sample_player_water(player);
    hit = find_surface_hit(player->sweep_hits, tags);
    if (!hit) {
        hit = find_surface_hit(player->extension_hits, tags);
    }
    if (hit) {
        Hit *ground = hit;
        surface = ground->data;
        player->primary_tag = ground->tag;
        player_contact_flags(player, 1);
        player->position = surface->point;
        if (has_contact_tag(ground->tag, hit_tags_5_31_61)) {
            player->heading_grade = 0;
            player->slope_angle = player_slope_angle(player->angle, surface);
            player->surface_slope = 0;
            player->angle_x = 0;
            player->angle_z = 0;
            player->angle += surface->rotation;
        } else {
            player->heading_grade = player_slope_angle(player->angle, surface);
            player->slope_angle = 0;
            player->surface_slope = player_surface_slope(surface);
            player->angle_x = player_surface_pitch(surface);
            player->angle_z = player_surface_roll(surface);
            if (has_contact_tag(ground->tag, grind_tags)) {
                player->angle = align_to_hit_edge(ground->tag, player->angle,
                                                  surface, &player->position);
            } else {
                player->angle += surface->rotation;
            }
        }
        player->ground_plane = surface->plane;
        player->surface_heading = player_surface_angle(player->angle, surface);
        player->wall_height = player->position.y;
        if (has_contact_tag(ground->tag, hit_tag_61)) {
            player->collision_offset.x = 0;
            player->collision_offset.y = 0;
            player->collision_offset.z = 0;
        } else {
            player->collision_offset = surface->displacement;
        }

        /* a hit_tag_12 surface adds one of the three probe offsets to
         * probe_delta, which moves the next step. it is that of the first probe
         * to find no such surface, or probe_offsets[0] when all three did. the
         * loop reads offset_hits through hit_offset, a byte offset that steps
         * beside i */
        if (has_contact_tag(player->primary_tag, hit_tag_12)) {
            delta = player->probe_offsets;
            i = 0;
            if (i < 3) {
                hit_offset = 0;
                do {
                    Hit *probe =
                        *(Hit **)((char *)player->offset_hits + hit_offset);
                    if (!find_surface_hit(probe, hit_tag_12)) {
                        delta =
                            (Vec3 *)((char *)vec_at(player, i) + PROBE_OFFSET);
                        break;
                    }
                    hit_offset += sizeof(Hit *);
                } while (++i < 3);
            }
            player->probe_delta.x += delta->x;
            player->probe_delta.y += delta->y;
            player->probe_delta.z += delta->z;
        }
        if (has_contact_tag(ground->tag, grind_tags)) {
            result = player_surface_contact_state(player);
            if (result == CONTACT_GROUND) {
                return CONTACT_GRIND;
            }
            return result;
        }
        return player_surface_contact_state(player);
    }
    player_prepare_push(player);
    player_contact_flags(player, 0);
    player->position = player->air_position;
    return player_air_contact_state(player);
}

#pragma opt_propagation reset
int test_player_air(Player *player, int *tags)
{
    int angle;
    SegmentHit *surface;
    Hit *hit;
    Vec3 position;

    if (player->just_spawned) {
        return CONTACT_AIR;
    }
    sample_player_water(player);
    hit = find_surface_hit(player->sweep_hits, tags);
    if (!hit) {
        hit = find_surface_hit(player->extension_hits, tags);
    }
    if (hit) {
        surface = hit->data;
        player->primary_tag = hit->tag;
        player_contact_flags(player, 1);
        if (has_contact_tag(hit->tag, hit_tag_61)) {
            player->collision_offset.x = 0;
            player->collision_offset.y = 0;
            player->collision_offset.z = 0;
        } else {
            player->collision_offset = surface->displacement;
        }

        player_resolve_push(player);
        player->position = surface->point;
        if (has_contact_tag(hit->tag, hit_tags_5_31_61)) {
            player->heading_grade = 0;
            player->slope_angle = player_slope_angle(player->angle, surface);
            player->surface_slope = 0;
            player->angle_x = 0;
            player->angle_z = 0;
            player->angle += surface->rotation;
        } else {
            player->heading_grade = player_slope_angle(player->angle, surface);
            player->slope_angle = 0;
            player->surface_slope = player_surface_slope(surface);
            player->angle_x = player_surface_pitch(surface);
            player->angle_z = player_surface_roll(surface);
            if (has_contact_tag(hit->tag, grind_tags)) {
                player_apply_impulse(player);
                angle = align_to_hit_edge(hit->tag, player->angle, surface,
                                          &player->position);
                if (angle_delta(angle, player->angle) < 0) {
                    player->grind_stance = 1;
                } else {
                    player->grind_stance = 0;
                }
                player->angle = angle;
            } else {
                player->angle += surface->rotation;
            }
        }
        player->ground_plane = surface->plane;
        player->surface_heading = player_surface_angle(player->angle, surface);
        player->wall_height = player->position.y;
        if (has_contact_tag(hit->tag, grind_tags)) {
            player_limit_slope_speed(player);
            return CONTACT_GRIND;
        }
        player_slope_drag(player);
        return player_surface_contact_state(player);
    }
    player->position = player->air_position;
    if (player->edge_hits) {
        player->wall_heading =
            align_to_hit_edge(player->edge_hits->tag, player->wall_heading,
                              player->edge_hits->data, &position);
        player->position.x = position.x;
        player->position.z = position.z;
    }
    player_contact_flags(player, 0);
    return player_air_contact_state(player);
}

int test_player_wall(Player *player)
{
    SegmentHit *surface;
    Hit *hit;

    if (player->just_spawned) {
        return CONTACT_AIR;
    }
    sample_player_water(player);
    hit = find_surface_hit(player->sweep_hits, all_contact_tags);
    if (hit) {
        surface = hit->data;
        player->primary_tag = hit->tag;
        player_contact_flags(player, 1);
        if (has_contact_tag(hit->tag, hit_tag_61)) {
            player->collision_offset.x = 0;
            player->collision_offset.y = 0;
            player->collision_offset.z = 0;
        } else {
            player->collision_offset = surface->displacement;
        }
        if (has_contact_tag(hit->tag, hit_tags_5_31_61)) {
            player->heading_grade = 0;
            player->slope_angle = player_slope_angle(player->angle, surface);
            player->surface_slope = 0;
            player->angle_x = 0;
            player->angle_z = 0;
        } else {
            player->heading_grade = player_slope_angle(player->angle, surface);
            player->slope_angle = 0;
            player->surface_slope = player_surface_slope(surface);
            player->angle_x = player_surface_pitch(surface);
            player->angle_z = player_surface_roll(surface);
        }
        player->ground_plane = surface->plane;
        player->surface_heading = player_surface_angle(player->angle, surface);
        player->position = surface->point;
        player->wall_height = player->position.y;
        return player_surface_contact_state(player);
    }
    player->position = player->air_position;
    player_contact_flags(player, 0);
    return maintain_wall_ride(player);
}

int test_player_hit(Player *player)
{
    Plane plane;
    Hit *hit;
    SegmentHit *surface;
    unsigned i, count;

    sample_player_water(player);
    count = 0;
    for (i = 0; i < 3; i++) {
        hit = player->ground_probe_hits[i];
        /* @bug this result is dropped, as the two below are, so each list's
         * first hit is used whatever its tag */
        find_surface_hit(hit, contact_tags);
        if (hit) {
            player->ground_points[i] = ((SegmentHit *)hit->data)->point;
            ++count;
        }
    }

    if (count == 3) {
        plane.point = player->ground_points[0];
        triangle_normal_points(&player->ground_points[0],
                               &player->ground_points[1],
                               &player->ground_points[2], &plane.normal);
        njDistanceP2PL(&player->air_position, &plane, &player->position);
        player->angle_x = -game_angle(-plane.normal.z, plane.normal.y);
        player->angle_z = game_angle(
            -plane.normal.x, game_sqrt(plane.normal.y * plane.normal.y +
                                       plane.normal.z * plane.normal.z));
    } else {
        hit = player->sweep_hits;
        find_surface_hit(hit, contact_tags);
        if (hit) {
            surface = hit->data;
            player->angle_x = player_surface_pitch(surface);
            player->angle_z = player_surface_roll(surface);
            player->position = surface->point;
        } else {
            player->angle_x = 0;
            player->angle_z = 0;
            player->position = player->air_position;
        }
    }
    player->wall_height = player->position.y;
    resolve_player_capsules(player, secondary_contact_tags,
                            secondary_contact_tags_narrow, 0);
    player_contact_flags(player, 0);
    hit = player->sweep_hits;
    find_surface_hit(hit, contact_tags);
    return hit != 0;
}
