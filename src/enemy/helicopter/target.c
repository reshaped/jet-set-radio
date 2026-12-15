#include "player/player.h"
#include "motion/vector.h"
#include "enemy/helicopter/helicopter.h"
#include "object/route_guide.h"
#include "stages/group.h"
#include "collision/contact.h"

#define PLAYER(v) ((v)->enemy->player)

/* a HELICOPTER_HIGH_ALTITUDE helicopter aims only at a skater above this
 * y */
#define HIGH_ALTITUDE_AIM_Y 120

int can_start_helicopter_detail(Helicopter *v)
{
    float distance;
    int facing;

    if (!route_guide_active && (v->enemy->flags & HELICOPTER_ALLOW_DETAIL) &&
        !(v->enemy->flags & ENEMY_TARGET_COMPLETE)) {
        /* action is an unsigned char, so the masks change no value. they
         * spell the zero-extension the original does */
        if ((v->action & 0xffU) == HELICOPTER_FOLLOW_ROUTE ||
            (v->action & 0xffU) == HELICOPTER_FACE_PLAYER) {
            distance = v->enemy->distance;
            facing = v->player_ahead;
        } else {
            distance = njDistanceP2P(&v->enemy->position, &PLAYER(v)->position);
            facing = helicopter_player_ahead(v);
        }
        if (distance <= v->movement->detail_range && facing) {
            return 1;
        }
    }
    return 0;
}

int can_aim_helicopter(Helicopter *v)
{
    if (!route_guide_active && (v->enemy->flags & HELICOPTER_ALLOW_AIM) &&
        !(v->enemy->flags &
          (HELICOPTER_DETAIL_ACTIVE | ENEMY_TARGET_COMPLETE)) &&
        !v->cooldown) {
        if (v->variant == HELICOPTER_HIGH_ALTITUDE) {
            if (poll_enemy_trigger(v->enemy) &&
                PLAYER(v)->position.y > HIGH_ALTITUDE_AIM_Y) {
                return 1;
            }
        } else if (v->enemy->distance <= v->movement->aim_range) {
            return 1;
        }
    }
    return 0;
}

#pragma opt_common_subs off

void accept_helicopter_ground(Helicopter *v)
{
    if (v->hits) {
        v->next_position = ((SegmentHit *)v->hits->data)->point;
        v->enemy->flags &= ~ENEMY_AIRBORNE;
        v->enemy->flags |= HELICOPTER_CONTACT;
    } else {
        v->enemy->flags |= ENEMY_AIRBORNE;
        v->enemy->flags &= ~HELICOPTER_CONTACT;
    }
    v->enemy->position = v->next_position;
    v->hits = 0;
}
