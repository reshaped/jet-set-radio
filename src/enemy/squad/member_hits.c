#include "timing.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "enemy/squad/enemy_member.h"
#include "player/player.h"
#include "player/player_contact_motion.h"
#include "motion/enemy_reaction.h"

#define TARGET(m) ((m)->group->enemy->player)

/* a taken slot of Player.attackers holds this mark. nothing reads a slot but
 * to test it for null */
#define GRAB_SLOT_TAKEN ((Task *)1)

/* a grab ends on the skater's tenth entry into PLAYER_STATE_AIR.
 * hold_player_grab counts them down in air_entries_left */
#define GRAB_AIR_ENTRIES 10

/* member_hit_direction's results. the skater lies ahead of the member's
 * heading or behind it. it is closing on the member or leaving it, and a
 * skater standing still counts as leaving */
#define HIT_AHEAD_CLOSING 0
#define HIT_BEHIND_LEAVING 1
#define HIT_AHEAD_LEAVING 2
#define HIT_BEHIND_CLOSING 3

void hit_member_by_body(Task *, PairHit *);
void hit_member_by_limb(Task *, PairHit *);
void slide_member_forward(Task *, PairHit *);
void slide_member_back(Task *, PairHit *);
int member_hit_direction(Task *, PairHit *);

#pragma opt_common_subs off
void member_action_hit_forward(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->next_position.y += m->vertical_speed;
    if (m->animation == MEMBER_ANIM_ENTER_ACTION ||
        m->animation == MEMBER_ANIM_LOOP_SELECTED_ACTION) {
        m->animation = MEMBER_ANIM_HIT_FORWARD;
    } else if (m->animation != MEMBER_ANIM_HIT_FORWARD) {
        m->state = MEMBER_RECOVER_FORWARD;
        m->animation = MEMBER_ANIM_RECOVER_FORWARD;
    }
    m->point.rotation.y = m->saved_yaw;
}

void member_action_hit_reverse(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->next_position.y += m->vertical_speed;
    if (m->animation == MEMBER_ANIM_ENTER_ACTION ||
        m->animation == MEMBER_ANIM_LOOP_SELECTED_ACTION) {
        m->animation = MEMBER_ANIM_HIT_REVERSE;
        /* @bug the store of saved_yaw below overwrites this turn by
         * turn_angle, so a member hit in reverse keeps saved_yaw */
        m->point.rotation.y += m->turn_angle;
    } else if (m->animation != MEMBER_ANIM_HIT_REVERSE) {
        m->state = MEMBER_RECOVER_REVERSE;
        m->animation = MEMBER_ANIM_RECOVER_REVERSE;
    }
    m->point.rotation.y = m->saved_yaw;
}
#pragma opt_common_subs reset

void handle_member_player_hits(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Hit *hit = m->body_hits;
    EnemyTask *enemy = m->group->enemy;

    if (enemy->type == ENEMY_STRONGMAN) {
        return;
    }
    switch (enemy->player->state) {
    case PLAYER_STATE_STAGGER:
    case PLAYER_STATE_KNOCKDOWN:
    case PLAYER_STATE_RECOVERY:
    case PLAYER_STATE_STAGE_CLEAR:
    case PLAYER_STATE_FINISH:
        return;
    }

    while (hit) {
        if (hit->id == TASK_PLAYER) {
            PairHit *pair = hit->data;
            if (enemy->flags & ENEMY_WAIT_PATH) {
                enemy->flags |= ENEMY_TRIGGERED;
            }
            switch (*(unsigned *)&pair->other_part) {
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
                hit_member_by_limb(task, pair);
                break;
            default:
                hit_member_by_body(task, pair);
                break;
            }
            break;
        }
        hit = hit->next;
    }
}

#pragma opt_common_subs off
int try_member_grab(Task *task, PairHit *pair)
{
    unsigned i;

    if (TARGET(MEMBER(task))->state != PLAYER_STATE_RECOVERY &&
        enemy_can_target_player()) {
        for (i = 0; i < 3; ++i) {
            Task **slots = TARGET(MEMBER(task))->attackers;
            if (!slots[i]) {
                MEMBER(task)->state = MEMBER_CHECK_GRAB;
                MEMBER(task)->animation = MEMBER_ANIM_ENTER_ACTION;
                MEMBER(task)->grab_distance = 0;
                MEMBER(task)->point.flags |= MEMBER_GRABBING;
                MEMBER(task)->point.flags &=
                    ~(ENEMY_PLAYER_CONTACT | ENEMY_ATTACK_REQUEST);
                slots = TARGET(MEMBER(task))->attackers;
                slots[i] = GRAB_SLOT_TAKEN;
                MEMBER(task)->grab_slot = i;
                MEMBER(task)->air_entries_left = GRAB_AIR_ENTRIES;
                MEMBER(task)->previous_player_state =
                    TARGET(MEMBER(task))->state;
                MEMBER(task)->vertical_speed = 0;
                MEMBER(task)->point.speed = 0;
                MEMBER(task)->point.rotation.x = 0;

                njPushMatrixEx();
                njTranslateEx(&MEMBER(task)->point.position);
                rotate_y(MEMBER(task)->point.rotation.y);
                if (MEMBER(task)->grab_slot == 0) {
                    transform_point(&MEMBER(task)->action_offsets[0],
                                    &MEMBER(task)->next_position);
                } else {
                    transform_point(&MEMBER(task)->action_offsets[1],
                                    &MEMBER(task)->next_position);
                }
                njPopMatrixEx();
                return 1;
            }
        }
    }
    return 0;
}

void hit_member_by_body(Task *task, PairHit *pair)
{
    switch (member_hit_direction(task, pair)) {
    case HIT_AHEAD_CLOSING:
        slide_member_back(task, pair);
        break;
    case HIT_BEHIND_LEAVING:
        slide_member_forward(task, pair);
        break;
    case HIT_AHEAD_LEAVING:
        if (MEMBER(task)->point.speed != 0) {
            try_member_grab(task, pair);
        }
        break;
    case HIT_BEHIND_CLOSING:
        break;
    }
}

void hit_member_by_limb(Task *task, PairHit *pair)
{
    if (MEMBER(task)->point.speed != 0) {
        if (member_hit_direction(task, pair) != HIT_BEHIND_CLOSING) {
            try_member_grab(task, pair);
        }
    } else {
        switch (member_hit_direction(task, pair)) {
        case HIT_AHEAD_CLOSING:
            slide_member_back(task, pair);
            break;
        case HIT_BEHIND_LEAVING:
            slide_member_forward(task, pair);
            break;
        case HIT_AHEAD_LEAVING:
        case HIT_BEHIND_CLOSING:
            break;
        }
    }
}

void slide_member_forward(Task *task, PairHit *pair)
{
    if (MEMBER(task)->group->enemy->type == ENEMY_DOG) {
        return;
    }
    MEMBER(task)->direction = enemy_hit_response(pair, 0.5F);
    if (MEMBER(task)->direction.x != 0 || MEMBER(task)->direction.y != 0 ||
        MEMBER(task)->direction.z != 0) {
        njUnitVector(&MEMBER(task)->direction);
    }
    aim_toward_vector(&MEMBER(task)->point.rotation, &MEMBER(task)->direction,
                      0x38e);
    MEMBER(task)->saved_yaw = MEMBER(task)->point.rotation.y;
    MEMBER(task)->point.flags |= MEMBER_RECOVERING;
    if (pair->other_speed - pair->speed < HARD_SLIDE_SPEED) {
        MEMBER(task)->point.speed = LIGHT_SLIDE_SPEED;
        MEMBER(task)->vertical_speed =
            MEMBER(task)->direction.y * LIGHT_SLIDE_SPEED;
        MEMBER(task)->state = MEMBER_SLIDE_FORWARD_A;
        MEMBER(task)->animation = MEMBER_ANIM_SLIDE_FORWARD_A;
    } else {
        MEMBER(task)->point.speed = HARD_SLIDE_SPEED;
        MEMBER(task)->vertical_speed =
            MEMBER(task)->direction.y * HARD_SLIDE_SPEED;
        MEMBER(task)->state = MEMBER_SLIDE_FORWARD_B;
        MEMBER(task)->animation = MEMBER_ANIM_SLIDE_FORWARD_B;
    }
}

void slide_member_back(Task *task, PairHit *pair)
{
    if (MEMBER(task)->group->enemy->type == ENEMY_DOG) {
        return;
    }
    MEMBER(task)->direction = enemy_hit_response(pair, 0.5F);
    if (MEMBER(task)->direction.x != 0 || MEMBER(task)->direction.y != 0 ||
        MEMBER(task)->direction.z != 0) {
        njUnitVector(&MEMBER(task)->direction);
    }
    MEMBER(task)->point.rotation.y += ANGLE_HALF_TURN;
    aim_toward_vector(&MEMBER(task)->point.rotation, &MEMBER(task)->direction,
                      0x38e);
    MEMBER(task)->point.rotation.y -= ANGLE_HALF_TURN;
    MEMBER(task)->saved_yaw = MEMBER(task)->point.rotation.y;
    MEMBER(task)->point.flags |= MEMBER_RECOVERING;
    if (pair->other_speed - pair->speed < HARD_SLIDE_SPEED) {
        MEMBER(task)->state = MEMBER_SLIDE_REVERSE_A;
        MEMBER(task)->animation = MEMBER_ANIM_SLIDE_REVERSE_A;
        MEMBER(task)->point.speed = LIGHT_SLIDE_SPEED;
        MEMBER(task)->vertical_speed =
            MEMBER(task)->direction.y * LIGHT_SLIDE_SPEED;
    } else {
        MEMBER(task)->state = MEMBER_SLIDE_REVERSE_B;
        MEMBER(task)->animation = MEMBER_ANIM_SLIDE_REVERSE_B;
        MEMBER(task)->point.speed = HARD_SLIDE_SPEED;
        MEMBER(task)->vertical_speed =
            MEMBER(task)->direction.y * HARD_SLIDE_SPEED;
    }
}

int member_hit_direction(Task *task, PairHit *pair)
{
    Vec3 movement, forward, delta;
    delta = pair->other_position;
    movement = pair->other_position;
    njSubVector(&delta, &MEMBER(task)->point.position);
    angles_to_vector(&MEMBER(task)->point.rotation, &forward);
    njSubVector(&movement, &pair->other_previous);
    if (vector_dot(&delta, &forward) >= 0) {
        if (vector_dot(&delta, &movement) >= 0) {
            return HIT_AHEAD_LEAVING;
        }
        return HIT_AHEAD_CLOSING;
    } else {
        if (vector_dot(&delta, &movement) >= 0) {
            return HIT_BEHIND_LEAVING;
        }
        return HIT_BEHIND_CLOSING;
    }
}
