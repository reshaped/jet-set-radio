#ifndef JGR_TRANSITION_PRIVATE_H
#define JGR_TRANSITION_PRIVATE_H

#include "task/transition.h"

enum TransitionState {
    TRANSITION_RESET,
    TRANSITION_ACQUIRE,
    TRANSITION_OPEN,
    TRANSITION_READ,
    TRANSITION_POLL,
    TRANSITION_DISPATCH,
    TRANSITION_TEXTURES,
    TRANSITION_STAGE_TEXTURES,
    TRANSITION_BANK,
    TRANSITION_CLOSE,
    TRANSITION_NEXT,
    TRANSITION_RELEASE,
    TRANSITION_DELETE
};

/* add_list_slot records list under group in a free slot of
 * list_slots, for release_list_textures to release.
 * add_batch_slot does the same in batch_slots, for
 * release_batch_textures. the slot borrows list until then. with no slot
 * free, the call never returns. a TextureBinding list ends at a null list,
 * and a TextureBatch list at a null refs */
void add_list_slot(TextureBinding *list, unsigned group);
void add_batch_slot(TextureBatch *list, unsigned group);
/* inits for a transition task. transition_single_init's task loads
 * enemy_loads[arg], an index passed as a pointer. transition_list_init's
 * task runs the read list arg */
void transition_single_init(Task *task, void *arg);
void transition_list_init(Task *task, void *arg);
void setup_transition(Transition *task);
/* take transition_slot for task, if the slot is free and task holds none:
 * return 1 and set TRANSITION_OPEN. otherwise return 0 and set
 * TRANSITION_ACQUIRE, to try again in a later update.
 *
 * for a task that already holds the slot, the port returns 1 and changes
 * nothing */
/* @bug for a task that already holds the slot, the original returns 0 and
 * clears the task's slot pointer. the slot then stays taken, and no later
 * call takes it */
int acquire_transition(Transition *task);
#ifdef NONMATCHING
/* Close the current member without giving up the transition's slot. */
void close_transition_member(TransitionSlot *slot);
#endif
/* for a task that holds the slot, close its handle, free the slot and set
 * TRANSITION_DELETE */
void release_transition(Transition *task);
void process_transition(Transition *task);

#endif
