#ifndef JGR_ENEMY_CHAIN_H
#define JGR_ENEMY_CHAIN_H

enum ChainStep {
    CHAIN_WAIT_FOR_TRIGGER,
    CHAIN_COUNTDOWN,
    CHAIN_SPAWN_EFFECT,
    CHAIN_UNLINK
};

typedef struct ChainNode ChainNode;
typedef void (*ChainState)(ChainNode *);

/* indexed by ChainStep */
extern ChainState enemy_chain_states[];

void chain_wait_for_trigger(ChainNode *);
void chain_countdown(ChainNode *);
void chain_spawn_effect(ChainNode *);
/* the last node to leave marks its owner ENEMY_DEPARTED */
void chain_unlink_and_delete(ChainNode *);

#endif
