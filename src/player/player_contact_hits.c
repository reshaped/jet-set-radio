#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#include "draw/matrix.h"
#include "motion/math.h"
#include "motion/angles.h"
#include "player/player.h"
#include "collision/contact.h"
#include "collision/model.h"

void transform_player_point(Vec3 *out, float x, float y, float z)
{
    Vec3 point;
    point.x = x;
    point.y = y;
    point.z = z;
    transform_point(&point, out);
}

void sample_player_water(Player *player)
{
    Hit *hits;
    if (!player->just_spawned) {
        hits = player->water_hits;
        if (find_surface_hit(hits, water_tags)) {
            player->in_water = 1;
            /* the list's first hit, which need not be the one that matched */
            player->ground_point = ((SegmentHit *)hits->data)->point;
        }
    }
}

/* the first reaction slot of each approach, which its center, left and right
 * slots take in that order. the other body closes while the skater lies ahead
 * of its travel, and recedes otherwise. a closing body is in front when it
 * travels against the skater's facing. a receding body is in front when it
 * travels along that facing. any other body is behind */
enum {
    SLOT_FRONT_CLOSING = 0,
    SLOT_FRONT_RECEDING = 3,
    SLOT_BACK_CLOSING = 6,
    SLOT_BACK_RECEDING = 9
};

/* replace group with its slot in the approach that starts at base. a group
 * other than IMPACT_CENTER, IMPACT_LEFT or IMPACT_RIGHT loops forever */
#define SELECT_SLOT(base)                                                      \
    switch (group) {                                                           \
    case IMPACT_CENTER:                                                        \
        group = (base);                                                        \
        break;                                                                 \
    case IMPACT_LEFT:                                                          \
        group = (base) + 1;                                                    \
        break;                                                                 \
    case IMPACT_RIGHT:                                                         \
        group = (base) + 2;                                                    \
        break;                                                                 \
    default:                                                                   \
        for (;;) {                                                             \
        }                                                                      \
    }

int player_impact_direction(Player *player, PairHit *hit, int group)
{
    Vec3 forward, delta;

    njPushMatrixEx();
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle);
    transform_player_offset(&forward, 0, 0, -10);
    njPopMatrixEx();

    delta.x = hit->position.x - hit->other_previous.x;
    delta.y = hit->position.y - hit->other_previous.y;
    delta.z = hit->position.z - hit->other_previous.z;
    if (vector_dot(&delta, &hit->other_direction) >= 0) {
        if (vector_dot(&forward, &hit->other_direction) <= 0) {
            SELECT_SLOT(SLOT_FRONT_CLOSING)
            player->hit_angle =
                game_angle(hit->previous.x - hit->other_previous.x,
                           hit->previous.z - hit->other_previous.z);
        } else {
            SELECT_SLOT(SLOT_BACK_CLOSING)
            player->hit_angle =
                game_angle(hit->other_previous.x - hit->previous.x,
                           hit->other_previous.z - hit->previous.z);
        }
    } else {
        if (vector_dot(&forward, &hit->other_direction) >= 0) {
            SELECT_SLOT(SLOT_FRONT_RECEDING)
            player->hit_angle =
                game_angle(hit->previous.x - hit->other_previous.x,
                           hit->previous.z - hit->other_previous.z);
        } else {
            SELECT_SLOT(SLOT_BACK_RECEDING)
            player->hit_angle =
                game_angle(hit->other_previous.x - hit->previous.x,
                           hit->other_previous.z - hit->previous.z);
        }
    }
    return group;
}

int player_hit_group(unsigned part)
{
    if (part <= PLAYER_BODY_PARTS - 1) {
        return player_hit_groups[part];
    }
    return IMPACT_UNSET;
}

Hit *player_secondary_contact(Player *player)
{
    Hit *hit =
        find_contact_hit(player->secondary_hits[0], secondary_contact_tags);
    if (!hit) {
        hit = find_contact_hit(player->secondary_hits[1],
                               secondary_contact_tags_narrow);
    }
    return hit;
}

Hit *find_surface_hit(Hit *hit, int *tags)
{
    int slope;
    for (; hit; hit = hit->next) {
        if (has_contact_tag(hit->tag, tags)) {
            if (has_contact_tag(hit->tag, angle_checked_tags)) {
                slope = player_surface_slope(hit->data);
                if ((slope < 0 ? -slope : slope) < ANGLE_FULL_TURN / 6) {
                    return hit;
                }
            } else {
                return hit;
            }
        }
    }
    return 0;
}

Hit *find_contact_hit(Hit *hit, int *tags)
{
    for (; hit; hit = hit->next) {
        if (has_contact_tag(hit->tag, tags)) {
            return hit;
        }
    }
    return 0;
}
