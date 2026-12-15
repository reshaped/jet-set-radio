#include "player/skater.h"
#include "menu/garage_skaters.h"
#include "timing.h"
/* common subexpression elimination and copy propagation are off for the whole
 * file */
#pragma opt_common_subs off
#pragma opt_propagation off
#include "motion/shadow.h"
#include "menu/garage_assets.h"
#include "textures/interface.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "menu/garage_challenge.h"
#include "draw/chunk_light.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "event/letterbox.h"
#include "draw/sprites.h"
#include "text/text.h"

/* draw_garage_challenge passes current << 2, a byte offset into these tables
 * of 4-byte entries. the port turns the offset back into an index, since its
 * pointers may be wider than 4 bytes */
#ifdef __MWERKS__
#define MODEL_AT(offset)                                                       \
    (**(Model ***)((char *)garage_challenge_models + (offset)))
#define TEXTURE_AT(offset)                                                     \
    (*(TextureList **)((char *)garage_challenge_textures + (offset)))
#define MOTION_AT(offset)                                                      \
    (**(Motion ***)((char *)garage_active_motions + (offset)))
#define FRAME_AT(offset) (*(float *)((char *)garage_frames + (offset)))
#else
#define MODEL_AT(offset) (*garage_challenge_models[(unsigned)(offset) / 4])
#define TEXTURE_AT(offset) garage_challenge_textures[(unsigned)(offset) / 4]
#define MOTION_AT(offset) (*garage_active_motions[(unsigned)(offset) / 4])
#define FRAME_AT(offset) garage_frames[(unsigned)(offset) / 4]
#endif

static inline void draw_challenge_pair(Model *origin, int i, float offset)
{
    njPushMatrixEx();
    translate(origin->position.x + offset, origin->position.y,
              origin->position.z);
    njRotateXYZ(0, origin->rotation.x, origin->rotation.y, origin->rotation.z);
    njSetTexture(garage_challenge_textures[i]);
    advance_motion(*garage_active_motions[i], &garage_frames[i], 1,
                   MOTION_LOOP);
    draw_motion(*garage_challenge_models[i], *garage_active_motions[i],
                garage_frames[i], MESH_TOON);
    njPopMatrixEx();
}

void draw_garage_challenge(Task *task)
{
    Vec3 input, light;
    NinjaMaterial material;
    Bar bar;
    Camera *camera = &garage_challenge_camera;
    KeyMotion *track = garage_challenge_track;
    Task *bars = find_task(TASK_LETTERBOX);
    int current = CHALLENGE(task)->selected;
    Model *origin = garage_challenge_origin;

#ifdef NONMATCHING
    if (!valid_challenge(current)) {
        return;
    }
#endif
    set_text_font(0);
    njPushMatrixEx();
    njUnitMatrix(0);
    njSetCamera(camera);
    njCameraMotion(camera, track, CHALLENGE(task)->camera_frame);
    /* the camera loops on its last frame. step holds the -1 for the
     * original's bytes, where the plain spelling is track->frames - 1 */
    {
        int step = -1;
        if (track->frames + step > CHALLENGE(task)->camera_frame) {
            CHALLENGE(task)->camera_frame += MOTION_STEP;
        } else {
            CHALLENGE(task)->camera_frame = 0;
        }
    }
    set_skater_lighting(&input, &light);
    njSetTexture(garage_texture);
    njCnkEasyDrawObject(*garage_room_model);
    if (current == SKATER_COMBO || current == SKATER_CUBE) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        draw_challenge_pair(origin, SKATER_COMBO, -5);
        draw_challenge_pair(origin, SKATER_CUBE, 5);
    } else {
        njPushMatrixEx();
        translate(origin->position.x, origin->position.y, origin->position.z);
        njRotateXYZ(0, origin->rotation.x, origin->rotation.y,
                    origin->rotation.z);
        current <<= 2;
        if (MODEL_AT(current)) {
            njSetTexture(TEXTURE_AT(current));
            advance_motion(MOTION_AT(current), &FRAME_AT(current), 1,
                           MOTION_LOOP);
            njControl3D(NJD_CONTROL_3D_SHADOW);
            draw_motion(MODEL_AT(current), MOTION_AT(current),
                        FRAME_AT(current), MESH_TOON);
        } else {
            njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
            material.alpha = 1;
            material.red = 0;
            material.green = 0;
            material.blue = 0;
            set_constant_material(&material);
            njCnkSimpleDrawObject(*garage_challenge_models[0]);
            draw_plain_text(192, 120, -2, editor_labels.question);
        }
        njPopMatrixEx();
    }
    njPopMatrixEx();
    njControl3D(0);
    if (bars) {
        int x, y;
        get_letterbox_bar(&bar, LETTERBOX_TOP);
        position_sprites(garage_borders, 0, bar.height - bar.limit, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 0);
        position_sprites(garage_borders, 0, bar.limit - bar.height, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 1);
        position_sprites(garage_challenge_heading, 0, bar.height - bar.limit,
                         -0.8F);
        draw_sprite(&garage_00_set_000, garage_challenge_heading, 0);
        x = (640 -
             plain_full_width(challenge_text[CHALLENGE(task)->previous])) /
            2;
        y = bar.limit + 409 - bar.height;
        draw_text(x, y, -0.5F, challenge_text[CHALLENGE(task)->previous],
                  0xfff0f0f0);
    }
    if (CHALLENGE(task)->state == CHALLENGE_CONFIRM) {
        position_sprites(garage_challenge_prompt, 0, 0, -4);
        draw_sprites(&garage_00_set_000, garage_challenge_prompt);
        if (CHALLENGE(task)->choice == CHALLENGE_ACCEPT) {
            position_sprites(garage_challenge_yes, 0, 0, -3);
            draw_sprites(&garage_00_set_000, garage_challenge_yes);
        } else {
            position_sprites(garage_challenge_no, 0, 0, -3);
            draw_sprites(&garage_00_set_000, garage_challenge_no);
        }
        position_sprites(garage_challenge_choice, 0, 0, -2);
        draw_sprites(&garage_00_set_000, garage_challenge_choice);
    }
}

void destroy_garage_challenge(Task *task)
{
}
