#include "event/script.h"
#include "sound/music.h"
#include "event/script_effect_table.h"
#include "stages/stage_time.h"
#include "stages/benten/script_prop.h"
#include "camera/camera_parent.h"
#include "sound/playback.h"

void play_script_effect(int bank, int sample)
{
    play_effect(EFFECT_CAMERA, find_task(camera_parent_id()), 0, bank, sample,
                -1);
}

void select_script_stage_music(void)
{
    start_stage_music();
}

void script_stage_music_hook(void)
{
    stage_music_hook();
}

void script_control_noop(int value)
{
}

void restore_script_stage_cell(void)
{
    if (saved_stage_cell >= 0) {
        set_stage_cell(saved_stage_cell);
        saved_stage_cell = -1;
    }
}

/* enable Benten's script prop. value goes unread. for any mode but 0, the
 * original never returns and the port does nothing */
void signal_script_prop(int mode, int value)
{
    switch (mode) {
    case 0:
        enable_stage3_script_prop();
        break;
    default:
#ifdef NONMATCHING
        return;
#else
        for (;;) {
        }
#endif
    }
}

void set_script_textures(TextureBinding *textures)
{
    CameraParent *parent = (CameraParent *)find_task(camera_parent_id());
#ifdef NONMATCHING
    if (!parent) {
        return;
    }
#endif
    parent->textures = textures;
}

void script_texture_noop(void)
{
}
