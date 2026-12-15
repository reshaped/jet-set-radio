#include "player/skater.h"
#include "menu/garage_assets.h"
#include "timing.h"
#include "textures/interface.h"
#include "draw/ninja_state.h"
#include "motion/mesh.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "motion/fade.h"
#include "textures/texture.h"
#include "save/settings.h"

static float display_frame, alternate_frame;

void draw_garage_skater(Model *model, Model *overlay, Motion *motion,
                        float frame)
{
    njControl3D(0);
    if (sphere_visible(&garage_culling_center, 13, 500)) {
        draw_motion(model, motion, frame, MESH_TOON);
    }
    if (overlay) {
        draw_motion(overlay, motion, frame, MESH_SHADOW);
    }
}

void draw_garage_overlay(Model *model, Model *overlay, Motion *motion,
                         float frame)
{
    njControl3D(0);
    if (sphere_visible(&garage_culling_center, 13, 500)) {
        draw_motion(model, motion, frame, MESH_TOON);
    }
    njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
    if (overlay) {
        draw_motion(overlay, motion, frame, MESH_SHADOW);
    }
}

void draw_garage_fade(Model *model, Model *overlay, Motion *base, float frame,
                      Motion *other, float other_frame, float weight)
{
    njControl3D(0);
    if (sphere_visible(&garage_culling_center, 13, 500)) {
        draw_motion_fade(model, base, other, frame, other_frame, weight,
                         MESH_TOON);
    }
    njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
    draw_motion_fade(overlay, base, other, frame, other_frame, weight,
                     MESH_SHADOW);
}

void draw_garage_display(void)
{
    Model *model = 0;
    Motion *motion = 0;
    TextureList *textures = 0;
    Model *origin;
    int route;

    if (game_settings.characters[SKATER_POTS] == SKATER_AVAILABLE) {
        return;
    }
    route = game_settings.story_route;
    if (route != 1) {
        model = garage_display_model_a;
        motion = garage_display_motion_a;
        textures = &garage_02_set_016;
    }
    if (route == 1 &&
        game_settings.progress[PROGRESS_BENTEN_3] == MISSION_CLEARED) {
        model = garage_display_model_b;
        motion = garage_display_motion_b;
        textures = &garage_02_set_018;
    }
    if (model) {
        origin = garage_display_origin;
        njPushMatrixEx();
        njTranslate(0, origin->position.x + 0.2F, origin->position.y,
                    origin->position.z - 4);
        njRotateXYZ(0, origin->rotation.x, origin->rotation.y + 0x444,
                    origin->rotation.z);
        njSetTexture(textures);
        advance_motion(motion, &display_frame, MOTION_STEP, MOTION_LOOP);
        njControl3D(NJD_CONTROL_3D_SHADOW | NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        draw_motion(model, motion, display_frame, MESH_TOON);
        njPopMatrixEx();
    }
}

void draw_garage_alternate(void)
{
    Model *model = 0;
    Motion *motion = 0;
    TextureList *textures = 0;

    if (game_settings.story_route == STORY_BENTEN_FIRST &&
        game_settings.progress[PROGRESS_KOGANE_2] != MISSION_CLEARED) {
        model = garage_display_model_c;
        motion = garage_display_motion_c;
        textures = &garage_02_set_005;
    }
    if (model) {
        njPushMatrixEx();
        njSetTexture(textures);
        advance_motion(motion, &alternate_frame, MOTION_STEP, MOTION_LOOP);
        njControl3D(NJD_CONTROL_3D_SHADOW | NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        draw_motion(model, motion, alternate_frame, MESH_EASY);
        njPopMatrixEx();
    }
}
