#include "motion/motion.h"
#include "event/script_effect_table.h"
#include "event/script_motion.h"
#include "event/script_player.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "task/draw.h"
#include "player/player_assets.h"
#include "effect/player_effect_assets.h"

Vec3 *script_player_curve(int id)
{
    return script_motion_curve(id, script_player_ease_in,
                               script_player_ease_out);
}

void draw_script_player_effects(ScriptPlayer *player)
{
    select_camera_cell_light();
    if (player->flags & SKATER_SHOW_EFFECT) {
        Vec3 position;
        njSetTexture(player->effect_texture);
        njPushMatrix(0);
        script_player_effect_position(&position, player);
        njTranslateEx(&position);
        njCnkEasyDrawObject(player->effect_model);
        njPopMatrix(1);
    }
    switch (player->motion_id) {
    case 97:
    case 98:
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
    case 111:
        select_camera_cell_light();
        player_effect_assets(EFFECT_SKATE_SPARK, &player->effect_model, 0,
                             &player->effect_motion);
        draw_motion(player->effect_model, player->effect_motion,
                    player->effect_frame, MESH_EASY);
        break;
    case 12:
        apply_camera_lighting();
        player_effect_assets(EFFECT_SKATE_TRAIL, &player->effect_model, 0,
                             &player->effect_motion);
        njPushMatrix(0);
        njScale(0, 1.5F, 1.5F, 1.5F);
        draw_motion(player->effect_model, player->effect_motion,
                    player->effect_frame, MESH_TOON);
        njPopMatrix(1);
        break;
    }
}

void set_player_accessory(ScriptPlayer *player, int index)
{
    player->extra_texture = player_texture_5(player->skater);
    player->extra_model = player_model_5(player->skater);
    player->extra_motion = player_extra_motions(player->skater)[index];
}
