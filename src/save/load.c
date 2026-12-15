#include "save/scene.h"
#include "save/settings.h"

void destroy_save(SaveTask *save)
{
#ifdef NONMATCHING
    release_save_transfer_buffers();
#endif
    clear_graffiti();
}

void init_load(SaveTask *save)
{
    save->state = CARD_OPENING;
    save->confirm_choice = CARD_NO_CHOICE;
    save->focus = 0;
    save->slots[0] = SELECTED;
    save->slots[1] = AVAILABLE;
    save->alternate_index = 3;
    save->scale = 1;
    save->x = 0;
    save->y = 0;
    save->z = -44;
    save->frame = 10;
    save->mode = MODE_LOAD;
#ifdef NONMATCHING
    save->message = CARD_NO_MESSAGE;
#endif
    /* a load replaces game_settings. destroy_load puts this sound mode back */
    saved_sound_mode = game_settings.sound_mode;
    /* the next scene, unless the player backs out: update_load then requests
     * SCENE_TITLE_LOAD */
    request_scene(SCENE_GARAGE);
}
