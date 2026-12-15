#include "textures/interface.h"
#include "ninja_memory.h"
#include "menu/garage_skaters.h"
#include "save/settings.h"
#include "menu/character_select_draw.h"

float skater_last_frame;
float skater_room_frame;

void draw_skater_animation(CharacterSelect *menu)
{
    Camera camera;
    Vec3 input, light;
    long left, right;
    int i, next;
    int current = skater_by_slot[menu->selected_slot];
    Motion *motion;
    Model *origin;
    float frame;

    i = next = menu->selected_slot;
#ifdef NONMATCHING
    {
        int steps = 0;
        do {
            if (--i == -1) {
                i = GARAGE_SKATERS - 1;
            }
            left = skater_by_slot[i];
        } while (skater_available[left] < 0 && ++steps < GARAGE_SKATERS);
        steps = 0;
        do {
            if (++next == GARAGE_SKATERS) {
                next = 0;
            }
            right = skater_by_slot[next];
        } while (skater_available[right] < 0 && ++steps < GARAGE_SKATERS);
    }
#else
    do {
        if (--i == -1) {
            i = GARAGE_SKATERS - 1;
        }
        left = skater_by_slot[i];
    } while (skater_available[left] < 0);
    do {
        if (++next == GARAGE_SKATERS) {
            next = 0;
        }
        right = skater_by_slot[next];
    } while (skater_available[right] < 0);
#endif

    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(&camera);
    njSetCameraAngle(&camera, garage_character_cameras[current]->angle);
    njSetCameraDepth(&camera, garage_character_cameras[current]->near_clip,
                     garage_character_cameras[current]->far_clip);
    njSetCamera(&camera);

    frame = garage_frames[current];
    frame = frame < (*garage_camera_tracks[current])->frames
                ? frame
                : (*garage_camera_tracks[current])->frames - 1;
    njCameraMotion(&camera, *garage_camera_tracks[current], frame);

    set_skater_lighting(&input, &light);
    draw_skater_room(&skater_room_frame);

    if (*garage_character_models[current]) {
        motion = *garage_active_motions[current];
        origin = *garage_origins[0];
        if (*garage_select_motions[current]) {
            motion = *garage_select_motions[current];
        } else {
            menu->select_motion_state = SKATER_POSE_DONE;
        }

        njPushMatrixEx();
        translate(origin->position.x, origin->position.y, origin->position.z);
        njRotateXYZ(0, origin->rotation.x, origin->rotation.y,
                    origin->rotation.z);
        njSetTexture(garage_character_textures[current]);
        if (motion) {
            switch (menu->select_motion_state) {
            case SKATER_POSE_START:
                skater_last_frame = garage_frames[current];
                advance_motion(motion, &garage_frames[current], 1,
                               MOTION_CLAMP);
                menu->select_motion_state = SKATER_POSE_PLAY;
                break;
            case SKATER_POSE_PLAY:
                if (advance_motion(motion, &garage_frames[current], 1,
                                   MOTION_CLAMP)) {
                    menu->select_motion_state = SKATER_POSE_DONE;
                }
                break;
            }
            draw_garage_overlay(*garage_character_models[current],
                                *garage_overlay_models[current], motion,
                                garage_frames[current]);
        } else {
            draw_toon_object(*garage_character_models[current]);
        }
        njPopMatrixEx();
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED) {
        njSetTexture(&garage_02_set_007);
        njCnkEasyDrawObject(garage_furniture);
    }
    njPopMatrixEx();
    draw_skater_panels(menu, left, current, right);
}
