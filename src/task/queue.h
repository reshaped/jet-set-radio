#ifndef JGR_QUEUE_H
#define JGR_QUEUE_H

#include "timing.h"
#include "task/task.h"

typedef struct Command Command;
typedef void (*CommandCallback)(Command *);
typedef void (*CommandInit)(Task *, Command *);

/* a task's drawing for one tick, kept to draw again while queue_paused is
 * set. matrix is the task's when create_command recorded it. destroy, if not
 * null, frees what the command owns */
struct Command {
    CommandCallback execute;
    CommandCallback destroy;
    Command *next;
    float matrix[4][4];
};

#ifdef NONMATCHING
/* in the port, an init calls this to cancel its command. create_command
 * then frees the command without calling destroy, and returns null. init
 * must free what it took first */
static inline void cancel_command(Command *cmd)
{
    cmd->execute = 0;
}
#endif

/* record a command for task in this tick's history, and return it. size
 * covers the whole command, Command first, and must fit a block of the pool.
 * the command's matrix is task's while task's flags hold TASK_MATRIX, and the
 * identity otherwise. init, if not null, then fills in the rest.
 *
 * it returns null for a null execute. it does the same while queue_tail is
 * null, or while queue_paused, queue_busy or queue_disabled is set. the port
 * also returns null for a null task or a size below sizeof(Command), where
 * allocate_block does, and where init cancels the command.
 *
 * a TASK_CAMERA command replaces camera_commands[0], and the port frees the
 * old command. any other command goes at the end of scene_commands[0]'s
 * list */
/* @bug the original leaks the command that a TASK_CAMERA command replaces in
 * camera_commands[0] */
Command *create_command(Task *task, CommandCallback execute, CommandInit init,
                        CommandCallback destroy, unsigned size);

/* camera_commands and scene_commands hold commands by tick, newest at index
 * 0. each tick with no gate set frees the oldest commands and moves the rest
 * up an index */
enum { QUEUE_COUNT = 3 * GAME_TICKS_PER_SECOND };
/* requests to set and clear the gates. update_game applies and clears them
 * at the start of each tick. of two opposing requests, request_enable,
 * request_resume and request_end_busy win */
extern int request_disable, request_enable;
extern int request_busy, request_end_busy;
extern int request_pause, request_resume;
/* the gates. while queue_disabled is set, only tasks with TASK_WHEN_DISABLED
 * update. otherwise queue_paused admits only TASK_WHEN_PAUSED tasks, and
 * queue_busy only TASK_WHEN_BUSY ones. while any gate is set, no command is
 * recorded and the histories don't shift. queue_disabled also keeps
 * queue_paused clear */
extern int queue_paused;
extern int queue_busy;
extern int queue_disabled;
/* where create_command links the next scene command: the null link that
 * ends scene_commands[0]'s list. it is null while a gate is set, and from
 * clear_queues to the next tick */
extern Command **queue_tail;
extern Command *camera_commands[QUEUE_COUNT];
extern Command *scene_commands[QUEUE_COUNT];

/* the index a paused tick draws in both histories: its camera command, then
 * its scene commands. the replay task sets it */
extern unsigned queue_frame;

/* free every command of both histories, then free_retired_trails. no
 * command is recorded until the next tick */
void clear_queues(void);
void free_commands(Command *cmd);
/* run each command of a list under its matrix, and keep the list */
void draw_commands(Command *cmd);

#endif
