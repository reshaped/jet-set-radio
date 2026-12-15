#ifndef JGR_GARAGE_SKATERS_H
#define JGR_GARAGE_SKATERS_H

#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "motion/shadow.h"
#include "timing.h"
#include "draw/chunk_light.h"
#include "menu/garage_assets.h"
#include "runtime.h"
#include "task/task.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "motion/motion.h"
#include "textures/texture.h"
#include "save/settings.h"

#define GARAGE_SHADOW_EXTRUSION 30

/* light the crew along (0, -0.4, 0.34) in world space. the caller sets its
 * camera first, so the current matrix turns that into camera space. world
 * holds the vector before the turn, and light the unit vector after it */
static inline void set_skater_lighting(Vec3 *world, Vec3 *light)
{
    world->x = 0;
    world->y = -0.4F;
    world->z = 0.34F;
    transform_vector(world, light);
    njUnitVector(light);
    njCnkSetSimpleLightColor(1, 1, 1);
    njCnkSetSimpleLight(light->x, light->y, light->z);
    njCnkSetSimpleLightIntensity(1, 0.5F);
    set_chunk_light_direction(light->x, light->y, light->z);
    set_chunk_light_intensity(1, 0);
    set_chunk_light_colors(-1, 0xff5f7597);
    njCnkSetEasyLightColor(1, 1, 1);
    njCnkSetEasyLight(light->x, light->y, light->z);
    njCnkSetEasyLightIntensity(0.45F, 0.4F);
    set_light_vector(light, GARAGE_SHADOW_EXTRUSION);
}

static inline void draw_skater_room(float *frame)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(garage_texture);
    if (*frame < (*garage_room_motion)->frames - 1UL) {
        *frame += MOTION_STEP;
    } else {
        *frame = 0;
    }
    njCnkEasyDrawMotion(*garage_room_model, *garage_room_motion, *frame);
    njControl3D(0);
}

static inline void draw_garage_lineup(int toon)
{
    Model *origin;
    Motion *motion;
    long i;
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        if (game_settings.characters[i] == SKATER_AVAILABLE &&
            *garage_character_models[i]) {
            motion = *garage_active_motions[i];
            origin = *garage_origins[i];
            njPushMatrixEx();
            if (*garage_origins[i]) {
                translate(origin->position.x, origin->position.y,
                          origin->position.z);
                njRotateXYZ(0, origin->rotation.x, origin->rotation.y,
                            origin->rotation.z);
            }
            njSetTexture(garage_character_textures[i]);
            if (motion) {
                if (advance_motion(motion, &garage_frames[i], MOTION_STEP, 1)) {
                    if (rand() / RAND_RANGE < 0.75F) {
                        garage_active_motions[i] = garage_idle_motions_a[i];
                    } else {
                        garage_active_motions[i] = garage_idle_motions_b[i];
                    }
                    garage_frames[i] = 0;
                }
                draw_garage_skater(*garage_character_models[i],
                                   *garage_overlay_models[i], motion,
                                   garage_frames[i]);
            } else if (toon) {
                draw_toon_object(*garage_character_models[i]);
            } else {
                njCnkSimpleDrawObject(*garage_character_models[i]);
            }
            njPopMatrixEx();
        }
    }
}

#endif
