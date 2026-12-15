#ifndef JGR_PLAYER_REFLECTION_H
#define JGR_PLAYER_REFLECTION_H

#include "effect/effect_skate.h"

typedef struct {
    Task task;
    int visible;
    TextureList *textures;
    Model *model;
    Motion *pose;
    Segment *probe;
    Hit *hits;
} Reflection;

typedef struct {
    Command command;
    TextureList *textures;
    Model *model;
    Motion *pose;
} ReflectionCommand;

/* a Reflection task, a child of the skater's task, which owns probe and
 * pose. each update mirrors the skater in the last probe's first hit, if its
 * contact tag is 7. the task deletes itself once the skater is in
 * PLAYER_STATE_FINISH or PLAYER_STATE_STAGE_CLEAR */
void init_player_reflection(Task *task);
void update_player_reflection(Task *task);
void draw_player_reflection(Task *task);
void destroy_player_reflection(Task *task);

/* probe_reflection registers probe 100 decimetres down from the skater's
 * previous_probe_position, for the next update to read. a ReflectionCommand
 * draws its own copy of the pose, which init_reflection_command allocates and
 * free_reflection_command frees */
void probe_reflection(Reflection *effect, Player *player);
void init_reflection_command(Task *task, Command *command);
void free_reflection_command(Command *command);
void draw_reflection_command(Command *command);

#define REFLECTION(task) ((Reflection *)(task))
#define REFLECTION_COMMAND(command) ((ReflectionCommand *)(command))

#endif
