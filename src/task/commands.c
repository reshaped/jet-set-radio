#include "task/draw.h"
#include "collision/query.h"

int restore_command;

void draw_commands(Command *cmd)
{
    while (cmd) {
        restore_command = 0;
        njPushMatrixEx();
        njMultiMatrix(0, MATRIX_ARG(cmd->matrix));
        if (cmd->execute) {
            cmd->execute(cmd);
        }
        njPopMatrixEx();
        if (restore_command) {
            njUnitMatrix(0);
            if (queue_frame < QUEUE_COUNT && camera_commands[queue_frame]) {
                camera_commands[queue_frame]->execute(
                    camera_commands[queue_frame]);
            }
        }
        cmd = cmd->next;
    }
}

void shutdown_task_system(void)
{
    destroy_task_tree(root_task.task.child);
    root_task.task.child = 0;
    clear_queues();
    clear_collisions();
}
