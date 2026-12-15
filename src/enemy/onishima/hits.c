#include "timing.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/onishima/onishima.h"
#include "player/player.h"
#include "player/player_contact_motion.h"
#include "collision/contact.h"
#include "motion/enemy_reaction.h"

void accelerate_onishima(Task *task, float speed)
{
    if (ONISHIMA(task)->owner->speed < speed) {
        ONISHIMA(task)->owner->speed += ONISHIMA(task)->movement->acceleration;
        if (ONISHIMA(task)->owner->speed > speed) {
            ONISHIMA(task)->owner->speed = speed;
        }
    } else {
        ONISHIMA(task)->owner->speed = speed;
    }
}

void rest_onishima_if_due(Task *task)
{
    if (ONISHIMA(task)->owner->timer++ < ONISHIMA(task)->movement->timeout) {
        return;
    }
    ONISHIMA(task)->owner->flags |= ONISHIMA_RESTING;
    ONISHIMA(task)->previous_state = ONISHIMA(task)->state;
    ONISHIMA(task)->state = ONISHIMA_REST;
    ONISHIMA(task)->owner->timer = 0;
}

#pragma opt_common_subs off
#pragma opt_propagation off
void check_onishima_hits(Task *task)
{
    Hit *hit = ONISHIMA(task)->body_hits;
    PairHit *pair;
    unsigned part;

    switch (ONISHIMA(task)->owner->player->state) {
    case PLAYER_STATE_STAGGER:
    case PLAYER_STATE_KNOCKDOWN:
    case PLAYER_STATE_RECOVERY:
    case PLAYER_STATE_STAGE_CLEAR:
    case PLAYER_STATE_FINISH:
        return;
    }
    for (; hit; hit = hit->next) {
        if (hit->id == TASK_PLAYER) {
            pair = hit->data;
            part = pair->other_part;
            switch (part) {
            case BODY_LEFT_HAND:
            case BODY_LEFT_ELBOW:
            case BODY_LEFT_SHOULDER:
            case BODY_RIGHT_HAND:
            case BODY_RIGHT_ELBOW:
            case BODY_RIGHT_SHOULDER:
            case BODY_LEFT_SKATE:
            case BODY_LEFT_KNEE:
            case BODY_RIGHT_SKATE:
            case BODY_RIGHT_KNEE:
                onishima_hit_listed_player_part(task, pair);
                break;
            default:
                onishima_hit_other_player_part(task, pair);
                break;
            }
            break;
        }
    }
}

/* onishima_hit_direction's results: where the skater's part lies against
 * Onishima's facing, and whether its last step closed on him */
enum { AHEAD_CLOSING, BEHIND_LEAVING, AHEAD_LEAVING, BEHIND_CLOSING };

static inline void respond(Task *task, PairHit *hit)
{
    switch (onishima_hit_direction(task, hit)) {
    case AHEAD_CLOSING:
        knock_onishima_back(task, hit);
        break;
    case BEHIND_LEAVING:
        knock_onishima_forward(task, hit);
        break;
    case AHEAD_LEAVING:
    case BEHIND_CLOSING:
        break;
    }
}

void onishima_hit_other_player_part(Task *task, PairHit *hit)
{
    respond(task, hit);
}

void onishima_hit_listed_player_part(Task *task, PairHit *hit)
{
    respond(task, hit);
}

void knock_onishima_forward(Task *task, PairHit *hit)
{
    ONISHIMA(task)->direction = enemy_hit_response(hit, 0.5F);
    if (ONISHIMA(task)->direction.x != 0 || ONISHIMA(task)->direction.y != 0 ||
        ONISHIMA(task)->direction.z != 0) {
        njUnitVector(&ONISHIMA(task)->direction);
    }
    aim_toward_vector(&ONISHIMA(task)->owner->rotation,
                      &ONISHIMA(task)->direction, ONISHIMA_SLIDE_TURN);
    ONISHIMA(task)->slide_yaw = ONISHIMA(task)->owner->rotation.y;
    if (hit->other_speed - hit->speed < HARD_SLIDE_SPEED) {
        ONISHIMA(task)->owner->speed = LIGHT_SLIDE_SPEED;
        ONISHIMA(task)->owner->vertical_speed =
            ONISHIMA(task)->direction.y * LIGHT_SLIDE_SPEED;
        ONISHIMA(task)->state = ONISHIMA_SLIDE_FORWARD_LIGHT;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_SLIDE_FORWARD_LIGHT;
    } else {
        ONISHIMA(task)->owner->speed = HARD_SLIDE_SPEED;
        ONISHIMA(task)->owner->vertical_speed =
            ONISHIMA(task)->direction.y * HARD_SLIDE_SPEED;
        ONISHIMA(task)->state = ONISHIMA_SLIDE_FORWARD_HARD;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_SLIDE_FORWARD_HARD;
    }
}

void knock_onishima_back(Task *task, PairHit *hit)
{
    int *yaw;
    int half_turn;

    ONISHIMA(task)->direction = enemy_hit_response(hit, 0.5F);
    if (ONISHIMA(task)->direction.x != 0 || ONISHIMA(task)->direction.y != 0 ||
        ONISHIMA(task)->direction.z != 0) {
        njUnitVector(&ONISHIMA(task)->direction);
    }
    yaw = &ONISHIMA(task)->owner->rotation.y;
    half_turn = ANGLE_HALF_TURN;
    ONISHIMA(task)->owner->rotation.y = *yaw + half_turn;
    aim_toward_vector(&ONISHIMA(task)->owner->rotation,
                      &ONISHIMA(task)->direction, ONISHIMA_SLIDE_TURN);
    ONISHIMA(task)->owner->rotation.y -= ANGLE_HALF_TURN;
    ONISHIMA(task)->slide_yaw = ONISHIMA(task)->owner->rotation.y;
    if (hit->other_speed - hit->speed < HARD_SLIDE_SPEED) {
        ONISHIMA(task)->state = ONISHIMA_SLIDE_REVERSE_LIGHT;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_SLIDE_REVERSE_LIGHT;
        ONISHIMA(task)->owner->speed = LIGHT_SLIDE_SPEED;
        ONISHIMA(task)->owner->vertical_speed =
            ONISHIMA(task)->direction.y * LIGHT_SLIDE_SPEED;
    } else {
        ONISHIMA(task)->state = ONISHIMA_SLIDE_REVERSE_HARD;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_SLIDE_REVERSE_HARD;
        ONISHIMA(task)->owner->speed = HARD_SLIDE_SPEED;
        ONISHIMA(task)->owner->vertical_speed =
            ONISHIMA(task)->direction.y * HARD_SLIDE_SPEED;
    }
}

int onishima_hit_direction(Task *task, PairHit *hit)
{
    Vec3 velocity, facing, delta;

    delta = hit->other_position;
    velocity = hit->other_position;

    njSubVector(&delta, &ONISHIMA(task)->owner->position);
    angles_to_vector(&ONISHIMA(task)->owner->rotation, &facing);
    njSubVector(&velocity, &hit->other_previous);
    if (vector_dot(&delta, &facing) >= 0) {
        if (vector_dot(&delta, &velocity) >= 0) {
            return AHEAD_LEAVING;
        }
        return AHEAD_CLOSING;
    }
    if (vector_dot(&delta, &velocity) >= 0) {
        return BEHIND_LEAVING;
    }
    return BEHIND_CLOSING;
}
