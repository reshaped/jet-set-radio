#include "textures/interface.h"
#include "ninja_memory.h"
#include "menu/garage_skaters.h"
#include "player/skater.h"
#include "motion/mesh.h"
#include "menu/garage_assets.h"
#include "runtime.h"
#include "menu/character_select_draw.h"

float skater_blend_frame;
float skater_menu_frame;

static inline void advance_idle(unsigned index, Motion *motion)
{
    if (advance_motion(motion, &garage_frames[index], MOTION_STEP,
                       MOTION_CLAMP)) {
        /* the port masks rand() to the 15 bits the original's rand()
         * returns */
#ifdef NONMATCHING
        if ((((unsigned)rand() & 0x7fffU) / RAND_RANGE) < 0.75F) {
#else
        if (rand() / RAND_RANGE < 0.75F) {
#endif
            garage_active_motions[index] = garage_idle_motions_a[index];
        } else {
            garage_active_motions[index] = garage_idle_motions_b[index];
        }
        garage_frames[index] = 0;
    }
}

static inline void position_skater(Model *origin)
{
    if (origin) {
        translate(origin->position.x, origin->position.y, origin->position.z);
        njRotateXYZ(0, origin->rotation.x, origin->rotation.y,
                    origin->rotation.z);
    }
}

static inline void interpolate(Vec3 *out, Vec3 *from, Vec3 *to, float t)
{
    out->x = (to->x - from->x) * t + from->x;
    out->y = (to->y - from->y) * t + from->y;
    out->z = (to->z - from->z) * t + from->z;
}

void draw_skater_menu(CharacterSelect *menu)
{
    Camera camera;
    Vec3 input, light, eye, target;
    Camera *view = &garage_camera;
    unsigned long current, left, right, moving, index;
    unsigned skater;
    unsigned i;

    if (menu->selected_slot == SKATER_SLOT_CANCELLED) {
        current = menu->previous_slot;
        moving = 0;
    } else if (menu->selected_slot == menu->previous_slot) {
        current = menu->selected_slot;
        moving = 0;
    } else {
        if (menu->camera_eye_frame < PAN_HALFWAY) {
            current = menu->previous_slot;
        } else {
            current = menu->selected_slot;
        }
        moving = 1;
    }
    skater = skater_by_slot[current];
    index = current;
#ifdef NONMATCHING
    {
        int steps = 0;
        do {
            if (--index == -1UL) {
                index = GARAGE_SKATERS - 1;
            }
            left = skater_by_slot[index];
        } while (skater_available[left] < 0 && ++steps < GARAGE_SKATERS);
        index = current;
        steps = 0;
        do {
            if (++index == GARAGE_SKATERS) {
                index = 0;
            }
            right = skater_by_slot[index];
        } while (skater_available[right] < 0 && ++steps < GARAGE_SKATERS);
    }
#else
    do {
        if (--index == -1) {
            index = GARAGE_SKATERS - 1;
        }
        left = skater_by_slot[index];
    } while (skater_available[left] < 0);
    index = current;
    do {
        if (++index == GARAGE_SKATERS) {
            index = 0;
        }
        right = skater_by_slot[index];
    } while (skater_available[right] < 0);
#endif

    if (moving) {
        {
            Vec3 *from, *to;
            float t;
            from = &(*character_camera_origins[menu->previous_slot])->position;
            to = &(*character_camera_origins[menu->selected_slot])->position;
            t = menu->camera_eye_frame * (1.0F / PAN_EYE_FRAMES);
            interpolate(&eye, from, to, t);
        }
        {
            Vec3 *from, *to;
            float t;
            from = &(*character_camera_targets[menu->previous_slot])->position;
            to = &(*character_camera_targets[menu->selected_slot])->position;
            t = menu->camera_target_frame * (1.0F / PAN_TARGET_FRAMES);
            interpolate(&target, from, to, t);
        }
    } else {
        njMemCopy(&eye, &(*character_camera_origins[current])->position,
                  sizeof(Vec3));
        njMemCopy(&target, &(*character_camera_targets[current])->position,
                  sizeof(Vec3));
        if (!menu->select_motion_state && menu->state < SKATER_SELECT_POSE) {
            draw_skater_stats(menu, current);
        }
    }

    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(&camera);
    njTranslateCameraPosition(&camera, eye.x, eye.y, eye.z);
    njPointCameraInterest(&camera, target.x, target.y, target.z);
    njSetCameraAngle(&camera, view->angle);
    njSetCameraDepth(&camera, view->near_clip, view->far_clip);
    njSetCamera(&camera);

    setup_view_cone(&camera);
    set_skater_lighting(&input, &light);
    draw_skater_room(&skater_menu_frame);

    if (*garage_character_models[skater]) {
        Motion *motion;
        Model *origin;

        motion = *garage_active_motions[skater];
        origin = *garage_origins[skater];
        if (menu->select_motion_state) {
            if (*garage_select_motions[skater]) {
                motion = *garage_select_motions[skater];
            } else {
                menu->select_motion_state = SKATER_POSE_DONE;
            }
        }
        njPushMatrixEx();
        position_skater(origin);
        njSetTexture(garage_character_textures[skater]);
        if (motion) {
            switch (menu->select_motion_state) {
            case SKATER_POSE_IDLE:
                advance_idle(skater, motion);
                break;
            case SKATER_POSE_START:
                skater_blend_frame = garage_frames[skater];
                garage_frames[skater] = 0;
                menu->select_motion_state = SKATER_POSE_BLEND;
                break;
            case SKATER_POSE_BLEND:
                garage_frames[skater] += MOTION_STEP;
                if (garage_frames[skater] > 15.0F) {
                    menu->select_motion_state = SKATER_POSE_PLAY;
                }
                break;
            case SKATER_POSE_PLAY:
                if (advance_motion(motion, &garage_frames[skater], MOTION_STEP,
                                   MOTION_CLAMP)) {
                    menu->select_motion_state = SKATER_POSE_DONE;
                }
                break;
            }
            if (*garage_active_motions[skater] == motion) {
                draw_garage_overlay(*garage_character_models[skater],
                                    *garage_overlay_models[skater], motion,
                                    garage_frames[skater]);
            } else if (menu->select_motion_state == SKATER_POSE_BLEND
#ifdef NONMATCHING
                       && *garage_active_motions[skater]
#endif
            ) {
                draw_garage_fade(
                    *garage_character_models[skater],
                    *garage_overlay_models[skater],
                    *garage_active_motions[skater], skater_blend_frame, motion,
                    garage_frames[skater], garage_frames[skater] / 15.0F);
            } else {
                draw_garage_overlay(*garage_character_models[skater],
                                    *garage_overlay_models[skater], motion,
                                    garage_frames[skater]);
            }
        } else {
            draw_toon_object(*garage_character_models[skater]);
        }
        njPopMatrixEx();
    }

    for (i = 0; i < GARAGE_SKATERS; ++i) {
        long before, after;
        int previous, next;
        Model *origin;

        /* every pass repeats the selection's neighbor search, and nothing
         * reads what it finds. the port stops each search after
         * GARAGE_SKATERS steps. the original's search ends only at an
         * available skater */
        next = previous = slot_by_skater[skater];
#ifdef NONMATCHING
        {
            int steps = 0;
            do {
                if (--previous == -1) {
                    previous = GARAGE_SKATERS - 1;
                }
                before = skater_by_slot[previous];
            } while (skater_available[before] < 0 && ++steps < GARAGE_SKATERS);
            steps = 0;
            do {
                if (++next == GARAGE_SKATERS) {
                    next = 0;
                }
                after = skater_by_slot[next];
            } while (skater_available[after] < 0 && ++steps < GARAGE_SKATERS);
            (void)before;
            (void)after;
        }
#else
        do {
            if (--previous == -1) {
                previous = GARAGE_SKATERS - 1;
            }
            before = skater_by_slot[previous];
        } while (skater_available[before] < 0);
        do {
            if (++next == GARAGE_SKATERS) {
                next = 0;
            }
            after = skater_by_slot[next];
        } while (skater_available[after] < 0);
#endif

        if (i == skater || !*garage_character_models[i]) {
            continue;
        }
        if (skater == SKATER_BEAT &&
            game_settings.characters[SKATER_MEW] == SKATER_AVAILABLE &&
            (i == SKATER_YOYO || i == SKATER_GARAM)) {
            continue;
        }
        if (skater == SKATER_GARAM && i == SKATER_COMBO) {
            continue;
        }
        if (skater_available[i] < 0) {
            continue;
        }
        origin = *garage_origins[i];
        njPushMatrixEx();
        position_skater(origin);
        njSetTexture(garage_character_textures[i]);
        if (*garage_active_motions[i]) {
            advance_idle(i, *garage_active_motions[i]);
            if (skater == SKATER_GARAM && i != SKATER_YOYO) {
                draw_garage_skater(*garage_character_models[i], 0,
                                   *garage_active_motions[i], garage_frames[i]);
            } else {
                draw_garage_skater(*garage_character_models[i],
                                   *garage_overlay_models[i],
                                   *garage_active_motions[i], garage_frames[i]);
            }
        } else {
            draw_toon_object(*garage_character_models[i]);
        }
        njPopMatrixEx();
    }
    draw_garage_display();
    draw_garage_alternate();
    if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED) {
        njSetTexture(&garage_02_set_007);
        njCnkEasyDrawObject(garage_furniture);
    }
    njPopMatrixEx();
    draw_skater_panels(menu, left, skater, right);
}
