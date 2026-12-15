#include "task/task.h"

int find_free_script_task_id(void)
{
    return find_free_task_id(TASK_SCRIPT_FIRST, TASK_SCRIPT_LAST);
}
