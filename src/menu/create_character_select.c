#include "menu/character_select.h"
#include "task/factories.h"

Task *create_character_select(Task *parent, int mode)
{
    return create_task_with_arg(parent, update_character_select,
                                draw_character_select, init_character_select,
                                destroy_character_select,
                                sizeof(CharacterSelect), TASK_CHARACTER_SELECT,
                                (void *)(unsigned long)mode, 0);
}
