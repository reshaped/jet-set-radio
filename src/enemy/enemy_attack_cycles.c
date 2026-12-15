/* the cycle, the relay and the action each ask one enemy's chain members to
 * attack in turn. an enemy can pass the actions its chain leaves to its
 * follower */
#include "enemy/squad/relay.h"
#include "player/player.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/enemy_squad.h"
#include "enemy/squad/squad_action.h"
#include "enemy/enemy_sound.h"
#include "sound/effect_ids.h"
#include "object/route_guide.h"

#define CYCLE(t) ((SquadCycle *)(t))
#define ACTION(t) ((SquadActionTask *)(t))
#define RELAY(t) ((SquadRelay *)(t))

/* RelayTiming has no action_count, so the cycle and the relay take this
 * count */
#define RELAY_ACTION_COUNT 5

#define UPDATE_SOUND(a, slot)                                                  \
    do {                                                                       \
        if ((a)->slot) {                                                       \
            if ((a)->slot->finished) {                                         \
                delete_task(&(a)->slot->task);                                 \
                (a)->slot = 0;                                                 \
            } else {                                                           \
                position_effect((a)->slot, &(a)->owner->position);             \
            }                                                                  \
        }                                                                      \
    } while (0)

#define CLEAR_SOUND(a, slot)                                                   \
    do {                                                                       \
        if ((a)->slot) {                                                       \
            delete_task(&(a)->slot->task);                                     \
            (a)->slot = 0;                                                     \
        }                                                                      \
    } while (0)

void init_squad_cycle(Task *task)
{
    SquadCycle *c = CYCLE(task);

    c->state = CYCLE_START;
    c->sound = 0;
    c->secondary = 0;
}

void destroy_squad_cycle(Task *task)
{
    free_effect_id(task->id);
}

void update_squad_cycle(Task *task)
{
    SquadCycle *c = CYCLE(task);

    UPDATE_SOUND(c, sound);
    UPDATE_SOUND(c, secondary);
    squad_cycle_states[c->state](task);
}

void squad_cycle_start(Task *task)
{
    SquadCycle *c = CYCLE(task);

    c->state = CYCLE_WAIT;
    c->ticks = 0;
    c->member = c->owner->chain;
    CLEAR_SOUND(c, sound);
    CLEAR_SOUND(c, secondary);
}

void squad_cycle_wait(Task *task)
{
    SquadCycle *c = CYCLE(task);
    EnemyLink *link;
    EnemyTask *enemy = c->owner;

    if (!enemy->leader && (enemy->flags & ENEMY_ATTACK_REQUEST)) {
        for (link = enemy_lists[enemy->type]; link; link = link->next) {
            if (link->enemy != enemy &&
                (link->enemy->flags & ENEMY_ATTACK_REQUEST)) {
                enemy->flags &= ~ENEMY_ATTACK_REQUEST;
                return;
            }
        }
    }
    if (enemy->flags & ENEMY_ATTACK_REQUEST) {
        c->state = CYCLE_TRIGGER;
    }
}

void squad_cycle_trigger(Task *task)
{
    SquadCycle *c = CYCLE(task);
    EnemyTask *follower;
    unsigned count;

    if (!c->owner->leader) {
        follower = c->owner->follower;
        count = c->owner->count;
        c->owner->remaining_actions = RELAY_ACTION_COUNT;
        for (; follower; follower = follower->follower) {
            count += follower->count;
        }
        c->cycles = count / RELAY_ACTION_COUNT + 3;
        c->delay = c->timing->wait_ticks;
        if (!c->sound) {
            c->sound = play_enemy_cue_sound(task, &c->owner->position,
                                            c->owner->type, ENEMY_CUE_AIM, 1);
        }
    } else {
        c->ticks = c->timing->interval;
        c->delay = 0;
    }
    c->state = CYCLE_REPEAT;
}

void squad_cycle_repeat(Task *task)
{
    EnemyTask *other;

    if ((CYCLE(task)->owner->flags & ENEMY_STOP_REQUEST) ||
        !(CYCLE(task)->owner->flags & ENEMY_ATTACK_REQUEST)) {
        CYCLE(task)->state = CYCLE_START;
        /* the port clears ENEMY_ATTACK_PENDING with the request, as
         * squad_relay_finish does. the original leaves it set */
#ifdef NONMATCHING
        CYCLE(task)->owner->flags &=
            ~(ENEMY_ATTACK_REQUEST | ENEMY_ATTACK_PENDING);
#else
        CYCLE(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
#endif
        return;
    }
    if (!CYCLE(task)->owner->leader) {
        if (CYCLE(task)->cycles <= 0 &&
            !(CYCLE(task)->owner->flags & ENEMY_ATTACK_PENDING)) {
            for (other = CYCLE(task)->owner->follower; other;
                 other = other->follower) {
                if (other->flags & ENEMY_ATTACK_PENDING) {
                    return;
                }
            }
            for (other = CYCLE(task)->owner; other; other = other->follower) {
                other->flags &= ~ENEMY_ATTACK_REQUEST;
            }
            return;
        }
        if (CYCLE(task)->ticks++ >= CYCLE(task)->timing->interval) {
            CYCLE(task)->ticks = 0;
            --CYCLE(task)->cycles;
            CYCLE(task)->owner->flags |= ENEMY_ATTACK_PENDING;
            if (!CYCLE(task)->secondary) {
                CYCLE(task)->secondary = play_enemy_cue_sound(
                    task, &CYCLE(task)->owner->position,
                    CYCLE(task)->owner->type, ENEMY_CUE_DISPATCH, 1);
            }
        }
    }
    if (!(CYCLE(task)->owner->flags & ENEMY_ATTACK_PENDING)) {
        CYCLE(task)->member = CYCLE(task)->owner->chain;
        if (!CYCLE(task)->owner->leader) {
            CYCLE(task)->owner->remaining_actions = RELAY_ACTION_COUNT;
            CYCLE(task)->delay = CYCLE(task)->timing->wait_ticks;
            if (route_guide_active ||
                (player_region < 0 &&
                 CYCLE(task)->owner->type != ENEMY_RIOT_WIDE) ||
                (CYCLE(task)->owner->flags & ENEMY_TARGET_SIGNAL)) {
                CYCLE(task)->cycles = 0;
            }
        }
        return;
    }
    if (CYCLE(task)->owner->remaining_actions <= 0 || !CYCLE(task)->member ||
        route_guide_active) {
        CYCLE(task)->owner->flags &= ~ENEMY_ATTACK_PENDING;
        return;
    }
    if (CYCLE(task)->delay++ >= CYCLE(task)->timing->wait_ticks) {
        CYCLE(task)->delay = 0;
        if (CYCLE(task)->member) {
            CYCLE(task)->member->flags |=
                (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
            CYCLE(task)->member = CYCLE(task)->member->next;
            --CYCLE(task)->owner->remaining_actions;
        }
        if (!CYCLE(task)->member && CYCLE(task)->owner->follower &&
            CYCLE(task)->owner->remaining_actions > 0) {
            CYCLE(task)->owner->follower->remaining_actions =
                CYCLE(task)->owner->remaining_actions;
            CYCLE(task)->owner->follower->flags |=
                (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
        }
    }
}

void init_squad_relay(Task *task)
{
    SquadRelay *r = RELAY(task);

    r->state = RELAY_START;
    r->sound = 0;
    r->secondary = 0;
}

void destroy_squad_relay(Task *task)
{
    free_effect_id(task->id);
}

void update_squad_relay(Task *task)
{
    SquadRelay *r = RELAY(task);

    UPDATE_SOUND(r, sound);
    UPDATE_SOUND(r, secondary);
    squad_relay_states[r->state](task);
}

void squad_relay_start(Task *task)
{
    RELAY(task)->state = RELAY_WAIT;
    RELAY(task)->ticks = RELAY(task)->timing->interval;
    RELAY(task)->member = RELAY(task)->owner->chain;
    RELAY(task)->owner->remaining_actions = RELAY_ACTION_COUNT;
    CLEAR_SOUND(RELAY(task), sound);
    CLEAR_SOUND(RELAY(task), secondary);
}

void squad_relay_wait(Task *task)
{
    SquadRelay *r = RELAY(task);
    EnemyLink *link;
    EnemyTask *enemy = r->owner;

    if (!enemy->leader && (enemy->flags & ENEMY_ATTACK_REQUEST)) {
        for (link = enemy_lists[enemy->type]; link; link = link->next) {
            if (link->enemy != enemy &&
                (link->enemy->flags & ENEMY_ATTACK_REQUEST)) {
                enemy->flags &= ~ENEMY_ATTACK_REQUEST;
                return;
            }
        }
    }
    if (enemy->flags & ENEMY_ATTACK_REQUEST) {
        r->state = RELAY_DELAY;
        r->owner->flags |= ENEMY_ATTACK_DISPATCHED;
    }
}

void squad_relay_delay(Task *task)
{
    SquadRelay *r = RELAY(task);
    if (--r->ticks <= 0) {
        r->ticks = 0;
        r->state = RELAY_TRIGGER;
    }
}

void squad_relay_trigger(Task *task)
{
    SquadRelay *r = RELAY(task);
    if (r->owner->flags & ENEMY_STOP_REQUEST) {
        r->state = RELAY_FINISH;
        return;
    }
    if (route_guide_active || player_region < 0 ||
        (r->owner->flags & ENEMY_TARGET_SIGNAL)) {
        r->member = 0;
        r->ticks = 0;
    }
    if (--r->ticks <= 0) {
        r->ticks = r->timing->wait_ticks;
        if (r->member && (r->member->flags & MEMBER_CAN_ATTACK)) {
            r->member->flags |= (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
            r->member = r->member->next;
            --r->owner->remaining_actions;
#ifdef NONMATCHING
            /* the original asks every member of the chain, whatever
             * remaining_actions holds. it reads the count only once the chain
             * runs out, to pass what is left to the follower. the port stops
             * asking once the count reaches 0 */
            if (r->owner->remaining_actions <= 0) {
                r->member = 0;
            }
#endif
        }
        if (!r->member) {
            if (r->owner->follower && r->owner->remaining_actions > 0) {
                r->owner->follower->remaining_actions =
                    r->owner->remaining_actions;
                r->owner->remaining_actions = 0;
                r->owner->follower->flags |=
                    (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
            } else {
                r->state = RELAY_FINISH;
                r->ticks = 0;
            }
        }
    }
}

void squad_relay_finish(Task *task)
{
    SquadRelay *r = RELAY(task);
    ChainPoint *member;
    EnemyTask *other;

    if ((r->owner->flags & ENEMY_STOP_REQUEST) ||
        !(r->owner->flags & ENEMY_ATTACK_REQUEST)) {
        r->state = RELAY_START;
        r->owner->flags &= ~(ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
        return;
    }
    for (member = r->owner->chain; member; member = member->next) {
        if (member->flags & ENEMY_ATTACK_REQUEST) {
            return;
        }
    }
    r->owner->flags &= ~ENEMY_ATTACK_PENDING;
    if (!r->owner->leader) {
        for (other = r->owner->follower; other; other = other->follower) {
            if (other->flags & ENEMY_ATTACK_PENDING) {
                return;
            }
        }
        for (other = r->owner; other; other = other->follower) {
            other->flags &= ~ENEMY_ATTACK_REQUEST;
        }
    }
}

void init_squad_action(Task *task)
{
    SquadActionTask *a = ACTION(task);

    a->state = SQUAD_ACTION_START;
    a->sound = 0;
    a->secondary = 0;
    a->ticks = 0;
}

void destroy_squad_action(Task *task)
{
    free_effect_id(task->id);
}

void update_squad_action(Task *task)
{
    SquadActionTask *a = ACTION(task);

    UPDATE_SOUND(a, sound);
    UPDATE_SOUND(a, secondary);
    squad_action_states[a->state](task);
    ++a->ticks;
}

void squad_action_start(Task *task)
{
    ACTION(task)->state = SQUAD_ACTION_WAIT;
    ACTION(task)->member = ACTION(task)->owner->chain;
    CLEAR_SOUND(ACTION(task), secondary);
}

/* a lead enemy drops its request when another enemy of its type holds one.
 * it also drops it while one of its own members holds one. it then waits
 * interval / 2 ticks before it tests again */
void squad_action_wait(Task *task)
{
    SquadActionTask *a = ACTION(task);
    EnemyLink *link;
    ChainPoint *member;
    EnemyTask *enemy;

    if ((unsigned)a->ticks < a->action->interval) {
        return;
    }
    enemy = a->owner;
    if (!enemy->leader && (enemy->flags & ENEMY_ATTACK_REQUEST)) {
        link = enemy_lists[enemy->type];
        member = enemy->chain;
        for (; link; link = link->next) {
            if (link->enemy != enemy &&
                (link->enemy->flags & ENEMY_ATTACK_REQUEST)) {
                enemy->flags &= ~ENEMY_ATTACK_REQUEST;
                return;
            }
        }
        for (; member; member = member->next) {
            if (member->flags & ENEMY_ATTACK_REQUEST) {
                enemy->flags &= ~ENEMY_ATTACK_REQUEST;
                a->ticks = a->action->interval * 0.5F;
                return;
            }
        }
    }
    if (enemy->flags & ENEMY_ATTACK_REQUEST) {
        a->state = SQUAD_ACTION_TRIGGER;
    }
}

void squad_action_trigger(Task *task)
{
    if (!ACTION(task)->owner->leader) {
        ACTION(task)->owner->remaining_actions =
            ACTION(task)->action->action_count;
        ACTION(task)->owner->flags |= ENEMY_ATTACK_DISPATCHED;
        ACTION(task)->member = ACTION(task)->owner->chain;
        if (!ACTION(task)->sound) {
            ACTION(task)->sound = play_enemy_cue_sound(
                task, &ACTION(task)->owner->position, ACTION(task)->owner->type,
                ENEMY_CUE_AIM, 1);
        }
    }
    ACTION(task)->elapsed = 0;
    ACTION(task)->state = SQUAD_ACTION_REPEAT;
}

#define DELTA(t, v)                                                            \
    (ACTION(t)->owner->position.v - ACTION(t)->owner->player->position.v)
#define SQUARE(x) ((x) * (x))
#define OUT_OF_RANGE(t)                                                        \
    (SQUARE(DELTA(t, x)) + SQUARE(DELTA(t, z)) >                               \
     SQUARE(ACTION(t)->action->range))

void squad_action_repeat(Task *task)
{
    EnemyTask *other;

    if ((ACTION(task)->owner->flags & ENEMY_STOP_REQUEST) ||
        !(ACTION(task)->owner->flags & ENEMY_ATTACK_REQUEST)) {
        ACTION(task)->state = SQUAD_ACTION_START;
        /* the port clears ENEMY_ATTACK_PENDING with the request, as
         * squad_relay_finish does. the original leaves it set */
#ifdef NONMATCHING
        ACTION(task)->owner->flags &=
            ~(ENEMY_ATTACK_REQUEST | ENEMY_ATTACK_PENDING);
#else
        ACTION(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
#endif
        return;
    }
    if (!ACTION(task)->owner->leader) {
        if ((unsigned)ACTION(task)->ticks >= ACTION(task)->action->interval) {
            ACTION(task)->ticks = 0;
            ACTION(task)->owner->flags |= ENEMY_ATTACK_PENDING;
            ACTION(task)->owner->remaining_actions =
                ACTION(task)->action->action_count;
            if (!ACTION(task)->secondary) {
                ACTION(task)->secondary = play_enemy_cue_sound(
                    task, &ACTION(task)->owner->position,
                    ACTION(task)->owner->type, ENEMY_CUE_DISPATCH, 1);
            }
        }
        if (!(ACTION(task)->owner->flags & ENEMY_ATTACK_PENDING)) {
            for (other = ACTION(task)->owner->follower; other;
                 other = other->follower) {
                if (other->flags & ENEMY_ATTACK_PENDING) {
                    return;
                }
            }
            if (route_guide_active ||
                (player_region < 0 && ACTION(task)->owner->type != ENEMY_TANK &&
                 ACTION(task)->owner->type != ENEMY_RIOT_CAR_SQUAD &&
                 ACTION(task)->owner->type != ENEMY_ROCKET &&
                 ACTION(task)->owner->type != ENEMY_ROCKET_ALT) ||
                (ACTION(task)->owner->flags & ENEMY_TARGET_SIGNAL) ||
                OUT_OF_RANGE(task)) {
                for (other = ACTION(task)->owner; other;
                     other = other->follower) {
                    other->flags &= ~ENEMY_ATTACK_REQUEST;
                }
            }
            return;
        }
    }
    if (!(ACTION(task)->owner->flags & ENEMY_ATTACK_PENDING)) {
        ACTION(task)->member = ACTION(task)->owner->chain;
        if (!ACTION(task)->owner->leader) {
            ACTION(task)->owner->remaining_actions =
                ACTION(task)->action->action_count;
            ACTION(task)->elapsed = ACTION(task)->action->wait_ticks;
        }
        return;
    }
    if (ACTION(task)->owner->remaining_actions <= 0 || !ACTION(task)->member ||
        route_guide_active) {
        ACTION(task)->owner->flags &= ~ENEMY_ATTACK_PENDING;
        ACTION(task)->member = ACTION(task)->owner->chain;
        return;
    }
    if (++ACTION(task)->elapsed >= ACTION(task)->action->wait_ticks) {
        ACTION(task)->elapsed = 0;
        if (ACTION(task)->member) {
            if (ACTION(task)->member->flags & MEMBER_CAN_ATTACK) {
                ACTION(task)->member->flags |=
                    (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
                --ACTION(task)->owner->remaining_actions;
            }
            ACTION(task)->member = ACTION(task)->member->next;
        }
        if (!ACTION(task)->member && ACTION(task)->owner->follower &&
            (ACTION(task)->owner->follower->flags & ENEMY_MATCH_LEADER) &&
            ACTION(task)->owner->remaining_actions > 0) {
            ACTION(task)->owner->follower->remaining_actions =
                ACTION(task)->owner->remaining_actions;
            ACTION(task)->owner->follower->flags |=
                (ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST |
                 ENEMY_ATTACK_DISPATCHED);
        }
    }
}
