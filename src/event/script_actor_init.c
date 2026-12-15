#include "task/stage.h"
#include "runtime.h"
#include "event/script_actor.h"
#include "player/player_assets.h"
#include "task/draw.h"

void set_script_actor_accessory(int slot, int index)
{
    ScriptActor *actor = script_actor_at(slot);
#ifdef NONMATCHING
    if ((unsigned)index >= PLAYER_EXTRA_MOTION_COUNT) {
        return;
    }
#endif
    if (actor && actor->skater >= 0) {
        actor->accessory = index;
        set_actor_accessory(actor, index);
        if (index == 1) {
            actor->extra_frame = 130.0F;
        } else {
            actor->extra_frame = 0.0F;
        }
    }
}

void clear_script_actor(int slot)
{
    if (script_actor_at(slot)) {
        delete_task(&script_actors[slot]->task);
        script_actors[slot] = 0;
    }
}

#pragma opt_common_subs off
void init_script_actor(ScriptActor *actor, unsigned type)
{
    actor->state = ACTOR_NEW;
    actor->motion = 0;
    actor->frame = 0.0F;
    actor->path = 0;
    actor->path_frame = 0.0F;
    actor->position.x = 0.0F;
    actor->position.y = 0.0F;
    actor->position.z = 0.0F;
    actor->rotation.x = 0;
    actor->rotation.y = 0;
    actor->rotation.z = 0;
    actor->scale.x = 1.0F;
    actor->scale.y = 1.0F;
    actor->scale.z = 1.0F;
    actor->type = type;
    actor->skater = -1;
    actor->variant = -1;

    if (is_rival_type(type) && stage_partner_id()) {
        int skater = actor_player_id(type);
        unsigned variant = type % PLAYER_ASSET_VARIANTS;
        actor->model = player_model_0_variant(skater, variant);
        actor->shadow = player_model_4_variant(skater, variant);
        actor->texture = player_texture_0_variant(skater, variant);
        actor->skater = skater;
        actor->variant = variant;
        actor->shadow_mode = MESH_SHADOW;
        njUnitMatrix(MATRIX_ARG(actor->accessory_matrix));
        actor->accessory = ACCESSORY_LOOP;
        set_actor_accessory(actor, actor->accessory);
#ifdef NONMATCHING
        if (actor->extra_motion)
#endif
            actor->extra_frame =
                (actor->extra_motion->frames + -1.0F) * (rand() / RAND_RANGE);
    } else {
        EnemyResources *resources = get_enemy_resources(type);
        if (resources) {
            actor->model = *resources->model;
            actor->shadow = *resources->shadow;
            if (is_rival_type(type)) {
                actor->texture =
                    resources->textures[type % PLAYER_ASSET_VARIANTS];
            } else {
                actor->texture = *resources->textures;
            }
        } else {
            actor->model = 0;
#ifdef NONMATCHING
            actor->shadow = 0;
#endif
            actor->texture = 0;
        }
        if (actor_extrudes_shadow(type)) {
            actor->shadow_mode = MESH_SHADOW;
        } else {
            actor->shadow_mode = MESH_ROTATED;
        }
    }
    actor->sound = 0;
    actor->sound_ticks = 0;
}

#pragma opt_common_subs reset
void destroy_script_actor(Task *task)
{
    ScriptActor *actor = (ScriptActor *)task;
#ifdef NONMATCHING
    if (script_actor_at(actor->slot) != actor) {
        return;
    }
#endif
    /* @bug the original never sets slot, which stays 0, so destroying any
     * actor empties slot 0 */
    script_actors[actor->slot] = 0;
}
