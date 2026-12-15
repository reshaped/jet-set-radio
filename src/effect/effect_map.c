#include "effect/effect_camera.h"
#include "stages/maps.h"
#include "camera/camera.h"

EffectMap *camera_effect_map;
CameraPoint camera_position;
int effect_setting;

void init_effect_map(void)
{
    effect_setting = 0;
    camera_effect_map = 0;
    camera_position.valid = 0;
}

void reset_camera_position(void)
{
    camera_position.valid = 0;
}

void update_effect_setting(void)
{
    unsigned i;

    effect_setting = 0;
    if (camera_position.valid && camera_effect_map) {
        for (i = 0; i < camera_effect_map->count; ++i) {
            EffectVolume *effect = &camera_effect_map->volumes[i];
            if (in_bounds(&camera_position.point, &effect->bounds) &&
                in_volume(&camera_position.point, &effect->volume)) {
                effect_setting = effect->setting;
                return;
            }
        }
    }
}

void set_effect_map(EffectMap *map)
{
    camera_effect_map = map;
}

void clear_effect_map(void)
{
    camera_effect_map = 0;
    effect_setting = 0;
}
