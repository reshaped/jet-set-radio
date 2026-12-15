#include "save/scene.h"
#include "task/factories.h"

Task *create_save_prompt(Task *parent)
{
    return create_task(parent, update_save_prompt, draw_save_prompt,
                       init_save_prompt, destroy_save_prompt,
                       sizeof(SavePrompt), TASK_SAVE_PROMPT, 0);
}
