#ifndef JGR_GUARD_COMMAND_H
#define JGR_GUARD_COMMAND_H

#include "enemy/karate/karate.h"
#include "task/queue.h"

typedef struct {
    Command command;
    Model *model;
    Motion *base, *blend, *first, *second;
    float frame, blend_frame;
    unsigned short first_frame, second_frame;
    float weight;
    unsigned type;
} GuardCommand;

/* a guard's pose, kept in the command histories. init_guard_command copies
 * it from a GuardMember and retains the bank of the guard's enemy type,
 * which destroy_guard_command releases */
void init_guard_command(Task *task, Command *entry);
void destroy_guard_command(Command *entry);
void draw_guard_command(Command *entry);

#endif
