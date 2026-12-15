#include "task/queue.h"
#include "task/trail.h"
#include "draw/matrix.h"
#include "task/pool.h"

Command *create_command(Task *task, CommandCallback execute, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    Command *cmd;
    if (queue_paused || queue_disabled || queue_busy) {
        return 0;
    }
    if (!queue_tail || !execute) {
        return 0;
    }
#ifdef NONMATCHING
    if (!task || size < sizeof(Command)) {
        return 0;
    }
#endif

    cmd = allocate_block(size);
#ifdef NONMATCHING
    if (!cmd) {
        return 0;
    }
    /* the lines below set every field of Command, the matrix included. only
     * the bytes past it need clearing */
    clear_bytes(cmd + 1, size - sizeof(*cmd));
#else
    clear_bytes(cmd, size);
#endif
    cmd->execute = execute;
    cmd->destroy = destroy;
    cmd->next = 0;
    if (task->flags & TASK_MATRIX) {
        njSetMatrix(MATRIX_ARG(cmd->matrix), MATRIX_ARG(task->matrix));
    } else {
        njUnitMatrix(MATRIX_ARG(cmd->matrix));
    }
    if (init) {
        init(task, cmd);
#ifdef NONMATCHING
        if (!cmd->execute) {
            free_block(cmd);
            return 0;
        }
#endif
    }

    if (task->id == TASK_CAMERA) {
#ifdef NONMATCHING
        if (camera_commands[0]) {
            free_commands(camera_commands[0]);
        }
#endif
        camera_commands[0] = cmd;
    } else {
        *queue_tail = cmd;
        queue_tail = &cmd->next;
    }
    return cmd;
}

void clear_queues(void)
{
    unsigned i;
#ifdef NONMATCHING
    queue_tail = 0;
    for (i = 0; i < QUEUE_COUNT; ++i) {
        Command *cam = camera_commands[i];
        Command *scn = scene_commands[i];
        camera_commands[i] = 0;
        scene_commands[i] = 0;
        free_commands(cam);
        free_commands(scn);
    }
#else
    for (i = 0; i < QUEUE_COUNT; ++i) {
        free_commands(camera_commands[i]);
        free_commands(scene_commands[i]);
        camera_commands[i] = 0;
        scene_commands[i] = 0;
    }
    queue_tail = 0;
#endif
    free_retired_trails();
}

void free_commands(Command *cmd)
{
    while (cmd) {
        Command *next = cmd->next;
        if (cmd->destroy) {
            cmd->destroy(cmd);
        }
        free_block(cmd);
        cmd = next;
    }
}
