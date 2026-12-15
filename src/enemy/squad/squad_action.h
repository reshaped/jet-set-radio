#ifndef JGR_SQUAD_ACTION_H
#define JGR_SQUAD_ACTION_H

#include "enemy/action_timing.h"
#include "enemy/enemy_group.h"

enum SquadActionState {
    SQUAD_ACTION_START,
    SQUAD_ACTION_WAIT,
    SQUAD_ACTION_TRIGGER,
    SQUAD_ACTION_REPEAT
};

typedef struct {
    Task task;
    EnemyTask *owner;
    int state, ticks;
    unsigned elapsed;
    ChainPoint *member;
    EnemyActionTiming *action;
    struct SoundEffect *sound, *secondary;
} SquadActionTask;

/* a SquadActionTask signals its owner's members to attack in rounds. every
 * action->interval ticks a squad with no leader starts a round of
 * action->action_count signals, one every action->wait_ticks ticks. a round
 * passes over a member that can't attack. it goes on into a follower squad
 * with ENEMY_MATCH_LEADER once the owner's chain runs out. between rounds,
 * the attack ends once the skater is farther than action->range from the
 * squad */
void init_squad_action(Task *task);
void destroy_squad_action(Task *task);
void update_squad_action(Task *task);

#endif
