#include "draw/ninja_state.h"
#include "timing.h"
#include "event/script_effects.h"
#include "enemy/enemy_group.h"
#include "stages/group.h"
#include "task/stage.h"
#include "effect/effect_code.h"

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame;
    Model *overlay;
    Motion *overlay_motion;
    float overlay_frame, alpha, age;
} ScriptOverlayEffect;

void init_script_overlay_effect(ScriptOverlayEffect *effect, Vec3 *position);
void update_script_overlay_effect(ScriptOverlayEffect *effect);
void draw_script_overlay_effect(ScriptOverlayEffect *effect);
void destroy_script_overlay_effect(ScriptOverlayEffect *effect);

void create_script_overlay_effect(float x, float y, float z)
{
    Vec3 position;
    Task *parent = find_task(TASK_CAMERA_PARENT);
    int id = find_free_script_task_id();
    position.x = x;
    position.y = y;
    position.z = z;
    create_task_with_arg(parent, (TaskCallback)update_script_overlay_effect,
                         (TaskCallback)draw_script_overlay_effect,
                         (TaskInit)init_script_overlay_effect,
                         (TaskCallback)destroy_script_overlay_effect,
                         sizeof(ScriptOverlayEffect), id, &position,
                         TASK_WHEN_BUSY);
}

void init_script_overlay_effect(ScriptOverlayEffect *effect, Vec3 *position)
{
    EnemyResources *resources;
    EnemyPart *part, *overlay;
    StageGroupTask *stage;
    effect->state = SCRIPT_FX_INIT;
    effect->position = *position;
    effect->rotation.x = effect->rotation.y = effect->rotation.z = 0;
    effect->scale.x = effect->scale.y = effect->scale.z = 1;
    resources = get_enemy_resources(ENEMY_RIOT_WIDE);
    if (resources) {
        stage = (StageGroupTask *)find_task(TASK_STAGE);
        if (stage) {
            if (stage->group == STAGE_BENTEN) {
                part = &resources->parts[3];
                overlay = &resources->parts[4];
            } else {
                part = &resources->parts[1];
                overlay = &resources->parts[2];
            }
        } else {
            for (;;) {
            }
        }
        effect->model = *part->model;
        effect->motion = *part->motion;
        effect->overlay = *overlay->model;
        effect->overlay_motion = *overlay->motion;
        effect->alpha = 0;
    } else {
        delete_task(&effect->task);
    }
    effect->frame = 0;
    effect->overlay_frame = 0;
}

void update_script_overlay_effect(ScriptOverlayEffect *effect)
{
    float last;
    switch (effect->state) {
    case SCRIPT_FX_INIT:
        effect->state = SCRIPT_FX_START;
        break;
    case SCRIPT_FX_START:
        play_script_enemy_sound(&effect->task, &effect->position,
                                PACK_EFFECT(1, 13));
        script_vibration(SCRIPT_EFFECT_VIBRATION);
        effect->state = SCRIPT_FX_ANIMATE;
        break;
    case SCRIPT_FX_ANIMATE:
        effect->frame += MOTION_STEP;
        last = effect->motion->frames + -1.0F;
        if (effect->frame >= last) {
            effect->frame = last;
        }
        /* alpha offsets the overlay's material alpha. it falls from 0 to -1
         * over frames 60 to 119, fading the overlay out */
        if (effect->overlay_frame >= 60 && effect->overlay_frame <= 119) {
            effect->alpha = -(effect->overlay_frame + -60.0F) / 59.0F;
        }
        effect->overlay_frame += MOTION_STEP;
        last = effect->overlay_motion->frames + -1.0F;
        if (effect->overlay_frame >= last) {
            effect->overlay_frame = last;
        }
        if (effect->age >= 119) {
            effect->state = SCRIPT_FX_DELETE;
        }
        break;
    case SCRIPT_FX_DELETE:
        delete_task(&effect->task);
        break;
    }
    effect->age += MOTION_STEP;
    effect->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(effect->task.matrix));
}

void draw_script_overlay_effect(ScriptOverlayEffect *effect)
{
    NinjaMaterial material = script_overlay_fade_material;
    Vec3 direction;

    njCnkSetSimpleLightColor(1, 1, 1);
    get_light_direction(&direction);
    effect->rotation.y = game_angle(direction.x, direction.z);
    njPushMatrix(0);
    njTranslateEx(&effect->position);
    rotate_y(effect->rotation.y);
    njScaleEx(&effect->scale);
    if (effect->frame < effect->motion->frames + -1.5F) {
        njSetTexture(effect->textures);
        draw_motion(effect->model, effect->motion, effect->frame, MESH_SIMPLE);
    }
    njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
    njSetConstantAttr(-1, NJD_FST_UA);
    material.alpha = effect->alpha;
    set_constant_material(&material);
    draw_motion(effect->overlay, effect->overlay_motion, effect->overlay_frame,
                MESH_SIMPLE);
    njControl3D(0);
    njPopMatrix(1);
}

void destroy_script_overlay_effect(ScriptOverlayEffect *effect)
{
}
