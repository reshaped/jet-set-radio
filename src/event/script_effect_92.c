#include "draw/ninja_state.h"
#include "timing.h"
#include "runtime.h"
#include "event/script_effects.h"
#include "enemy/enemy_group.h"
#include "effect/effect_code.h"

enum ImpactVariant { IMPACT_SHORT, IMPACT_LONG, IMPACT_LARGE };

typedef struct {
    Task task;
    int state, variant;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame, alpha;
    TextureList *overlay_textures;
    Model *overlay;
    Motion *overlay_motion;
    float overlay_frame, overlay_alpha, age;
    int reserved;
} ScriptImpactEffect;

void init_script_impact_effect(ScriptImpactEffect *effect, int variant);
void update_script_impact_effect(ScriptImpactEffect *effect);
void draw_script_impact_effect(ScriptImpactEffect *effect);
void destroy_script_impact_effect(ScriptImpactEffect *effect);
int script_impact_vibration(int variant);

void create_script_impact_effect(int variant, float x, float y, float z)
{
    Task *parent = find_task(TASK_CAMERA_PARENT);
    int id = find_free_script_task_id();
    ScriptImpactEffect *effect = (ScriptImpactEffect *)create_task_with_arg(
        parent, (TaskCallback)update_script_impact_effect,
        (TaskCallback)draw_script_impact_effect,
        (TaskInit)init_script_impact_effect,
        (TaskCallback)destroy_script_impact_effect, sizeof(ScriptImpactEffect),
        id, (void *)(unsigned long)variant, TASK_WHEN_BUSY);
    effect->position.x = x;
    effect->position.y = y;
    effect->position.z = z;
}

void init_script_impact_effect(ScriptImpactEffect *effect, int variant)
{
    EnemyResources *resources;
    EnemyPart *part, *overlay;
    effect->state = SCRIPT_FX_INIT;
    effect->variant = variant;
    effect->rotation.z = 0;
    effect->rotation.x = 0;
    effect->rotation.y = rand() / RAND_RANGE * 360.0F * 65536.0F / 360.0F;
    if (variant == IMPACT_LARGE) {
        effect->scale.x = effect->scale.y = effect->scale.z = 1.5F;
    } else {
        effect->scale.x = effect->scale.y = effect->scale.z = 1.0F;
    }
    resources = get_enemy_resources(ENEMY_CHAIN);
    if (resources) {
        if (variant == IMPACT_SHORT) {
            part = &resources->parts[2];
            overlay = &resources->parts[3];
        } else {
            part = &resources->parts[0];
            overlay = &resources->parts[1];
        }
        effect->model = *part->model;
        effect->textures = *part->textures;
        effect->motion = *part->motion;
        effect->alpha = 0;
        effect->overlay = *overlay->model;
        effect->overlay_textures = *overlay->textures;
        effect->overlay_motion = *overlay->motion;
        effect->overlay_alpha = 0;
    } else {
        delete_task(&effect->task);
    }
    effect->frame = 0;
    effect->overlay_frame = 0;
}

void update_script_impact_effect(ScriptImpactEffect *effect)
{
    float last;
    switch (effect->state) {
    case SCRIPT_FX_INIT:
        effect->state = SCRIPT_FX_START;
        break;
    case SCRIPT_FX_START:
        play_script_enemy_sound(&effect->task, &effect->position,
                                PACK_EFFECT(-1, 16));
        script_vibration(script_impact_vibration(effect->variant));
        effect->state = SCRIPT_FX_ANIMATE;
        break;
    case SCRIPT_FX_ANIMATE:
        /* alpha and overlay_alpha offset their models' material alpha. each
         * falls from 0 to -1 to fade its model out. IMPACT_SHORT fades
         * its model over frames 16 to 26 and its overlay over 4 to 11. the
         * others fade theirs over 50 to 76 and 5 to 12 */
        if (effect->variant == IMPACT_SHORT) {
            if (effect->frame >= 16 && effect->frame <= 26) {
                effect->alpha = -(effect->frame + -16.0F) / 10.0F;
            }
        } else {
            if (effect->frame >= 50 && effect->frame <= 76) {
                effect->alpha = -(effect->frame + -50.0F) / 26.0F;
            }
        }
        effect->frame += MOTION_STEP;
        last = effect->motion->frames + -1.0F;
        if (effect->frame >= last) {
            effect->frame = last;
        }
        if (effect->variant == IMPACT_SHORT) {
            if (effect->overlay_frame >= 4 && effect->overlay_frame <= 11) {
                effect->overlay_alpha = -(effect->overlay_frame + -4.0F) / 7.0F;
            }
        } else {
            if (effect->overlay_frame >= 5 && effect->overlay_frame <= 12) {
                effect->overlay_alpha = -(effect->overlay_frame + -5.0F) / 7.0F;
            }
        }
        effect->overlay_frame += MOTION_STEP;
        last = effect->overlay_motion->frames + -1.0F;
        if (effect->overlay_frame >= last) {
            effect->overlay_frame = last;
        }
        if (effect->variant == IMPACT_SHORT) {
            if (effect->age >= 28) {
                effect->state = SCRIPT_FX_DELETE;
            }
        } else {
            if (effect->age >= 77) {
                effect->state = SCRIPT_FX_DELETE;
            }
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

void draw_script_impact_effect(ScriptImpactEffect *effect)
{
    NinjaMaterial material = script_impact_fade_material;

    njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
    njSetConstantAttr(-1, NJD_FST_UA);
    apply_camera_lighting();
    material.alpha = effect->alpha;
    set_constant_material(&material);
    njPushMatrix(0);
    njTranslateEx(&effect->position);
    rotate_y(effect->rotation.y);
    njScaleEx(&effect->scale);
    njSetTexture(effect->textures);
    draw_motion(effect->model, effect->motion, effect->frame, MESH_TOON);
    njPopMatrix(1);

    material.alpha = effect->overlay_alpha;
    set_constant_material(&material);
    njPushMatrix(0);
    njTranslateEx(&effect->position);
    rotate_y(effect->rotation.y);
    njScaleEx(&effect->scale);
    njSetTexture(effect->overlay_textures);
    draw_motion(effect->overlay, effect->overlay_motion, effect->overlay_frame,
                MESH_TOON);
    njPopMatrix(1);
    njControl3D(0);
}

void destroy_script_impact_effect(ScriptImpactEffect *effect)
{
}

int script_impact_vibration(int variant)
{
    int pattern = 0;
    switch (variant) {
    case IMPACT_SHORT:
        pattern = SCRIPT_EFFECT_VIBRATION;
        break;
    case IMPACT_LONG:
        pattern = SCRIPT_EFFECT_VIBRATION;
        break;
    case IMPACT_LARGE:
        pattern = SCRIPT_EFFECT_VIBRATION;
        break;
    }
    return pattern;
}
