#include "graffiti/graffiti_prompt.h"

#ifdef NONMATCHING
static void update_graffiti_prompt_cb(Task *task)
{
    update_graffiti_prompt((GraffitiPrompt *)task);
}

static void draw_graffiti_prompt_cb(Task *task)
{
    draw_graffiti_prompt((GraffitiPrompt *)task);
}

static void init_graffiti_prompt_cb(Task *task)
{
    init_graffiti_prompt((GraffitiPrompt *)task);
}
#endif

void create_graffiti_prompt(Player *player)
{
#ifdef NONMATCHING
    create_task(&player->task, update_graffiti_prompt_cb,
                draw_graffiti_prompt_cb, init_graffiti_prompt_cb, 0,
                sizeof(GraffitiPrompt), player->prompt_task, 0);
#else
    create_task(&player->task, (TaskCallback)update_graffiti_prompt,
                (TaskCallback)draw_graffiti_prompt,
                (TaskCallback)init_graffiti_prompt, 0, sizeof(GraffitiPrompt),
                player->prompt_task, 0);
#endif
}
