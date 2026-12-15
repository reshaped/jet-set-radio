#include "camera/view_commands.h"

void draw_player_view(PlayerView *view)
{
    apply_player_view(&view->current, &view->lighting);
}

void init_view_command(PlayerView *view, ViewCommand *command)
{
    command->lighting = allocate_block(sizeof(ViewLighting));
    command->camera = allocate_block(sizeof(Camera));
#ifdef NONMATCHING
    if (!command->lighting || !command->camera) {
        free_view_command(command);
        cancel_command(&command->command);
        return;
    }
#endif
    *command->lighting = view->lighting;
    *command->camera = view->current;
}

void free_view_command(ViewCommand *command)
{
    free_block(command->lighting);
    free_block(command->camera);
}
