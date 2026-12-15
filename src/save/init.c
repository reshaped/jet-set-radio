#pragma opt_propagation off
#include "save/scene.h"
#include "save/models.h"

#ifdef JGR_JP
int save_skipped;
#endif

void init_save(SaveTask *save)
{
    save->state = CARD_OPENING;
    save->confirm_choice = CARD_NO_CHOICE;
    save->focus = 0;
    save->slots[0] = EMPTY;
    save->slots[1] = EMPTY;
    save->alternate_index = 3;
    save->scale = 1;
    save->x = 0;
    save->y = 0;
    save->z = -44;
    save->frame = 10;
    save->mode = MODE_SAVE;
    save->message = CARD_NO_MESSAGE;
#ifdef NONMATCHING
    save->timer = 0;
#endif
    if ((unsigned)save_work.active <= GRAFFITI_XLARGE) {
        Model **title = &graffiti_title;
        save_models[0] = title;
        save_motions[0] = &graffiti_motion;
        save_labels[0] = title;
    } else {
        Model **title = &save_title;
        save_models[0] = title;
        save_motions[0] = &save_motion;
        save_labels[0] = title;
    }
#ifdef JGR_JP
    save_skipped = 0;
#endif
}
