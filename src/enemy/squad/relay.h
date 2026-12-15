#ifndef JGR_ENEMY_SQUAD_RELAY_H
#define JGR_ENEMY_SQUAD_RELAY_H

#include "enemy/squad/enemy_squad.h"

enum CycleState { CYCLE_START, CYCLE_WAIT, CYCLE_TRIGGER, CYCLE_REPEAT };

enum RelayState {
    RELAY_START,
    RELAY_WAIT,
    RELAY_DELAY,
    RELAY_TRIGGER,
    RELAY_FINISH
};

typedef struct {
    unsigned interval, wait_ticks;
} RelayTiming;

typedef struct {
    Task task;
    EnemyTask *owner;
    int state, ticks;
    ChainPoint *member;
    RelayTiming *timing;
    SoundEffect *sound, *secondary;
} SquadRelay;

typedef struct {
    Task task;
    EnemyTask *owner;
    int state;
    unsigned ticks, delay;
    int cycles;
    ChainPoint *member;
    RelayTiming *timing;
    SoundEffect *sound, *secondary;
} SquadCycle;

/* a SquadCycle signals its owner's members to attack in passes. a squad with
 * no leader starts a pass every timing->interval + 1 ticks. it starts
 * count / 5 + 3 passes, for count members across it and its followers. a
 * pass signals up to five members, one every timing->wait_ticks + 1 ticks.
 * it goes on into the follower squad once the owner's chain runs out */
void init_squad_cycle(Task *);
void destroy_squad_cycle(Task *);
void update_squad_cycle(Task *);

/* a SquadRelay signals up to five members to attack, in one pass. it waits
 * timing->interval ticks, then signals its owner's members in chain order,
 * one every timing->wait_ticks ticks. it waits at a member until that member
 * can attack. once the chain runs out, the follower squad takes what is left
 * of the five */
void init_squad_relay(Task *);
void destroy_squad_relay(Task *);
void update_squad_relay(Task *);

#endif
