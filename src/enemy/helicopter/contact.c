#include "enemy/helicopter/helicopter.h"

#pragma opt_common_subs off

void accept_helicopter_contact(Helicopter *v)
{
    if (v->hits) {
        v->enemy->flags &= ~ENEMY_AIRBORNE;
        v->enemy->flags |= HELICOPTER_CONTACT;
    } else {
        v->enemy->flags |= ENEMY_AIRBORNE;
        v->enemy->flags &= ~HELICOPTER_CONTACT;
    }
    v->enemy->position = v->next_position;
    v->hits = 0;
}
