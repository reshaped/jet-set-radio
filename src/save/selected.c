#include "save/scene.h"

int selected_drive(SaveTask *save)
{
    if (save->slots[0] == SELECTED) {
        return 0;
    }
    if (save->slots[1] == SELECTED) {
        return 1;
    }
    return -1;
}
