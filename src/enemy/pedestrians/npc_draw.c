#include "timing.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "enemy/pedestrians/npc_route.h"
#include "draw/material.h"

/* update_npc records at most NPC_RECORD_LIMIT NPCs between draws, each within
 * NPC_RECORD_RANGE decimetres of the skater */
#define NPC_RECORD_LIMIT 30
#define NPC_RECORD_RANGE 200.0F

void update_npc(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->sound) {
        if (npc->sound->finished) {
            delete_task(&npc->sound->task);
            npc->sound = 0;
        } else {
            position_effect(npc->sound, &npc->position);
        }
    }
    npc->distance = njDistanceP2P(&npc->position, &npc->player->position);
    if (!(npc->flags & (NPC_CULLED | NPC_HIDDEN))) {
        if (npc->state >= NPC_REACT) {
            move_route_npc(task);
        }
        if (npc->state != NPC_REACT) {
            npc->yaw = npc->rotation.y;
        }
        if (npc->state > NPC_WAIT_SPAWN && npc->state != NPC_REACT &&
            (try_npc_player_dodge(task) || try_npc_group_dodge(task))) {
            npc->state = NPC_START_REACTION;
        }
    }
    npc_route_states[npc->state](task);
    update_npc_repeat_sound(task);
    njPushMatrixEx();
    njTranslateEx(&npc->position);
    rotate_y(npc->yaw);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
    if (npc_command_count < NPC_RECORD_LIMIT &&
        npc->distance < NPC_RECORD_RANGE) {
        create_command(task, draw_npc_command, init_npc_command, 0,
                       sizeof(NpcCommand));
        ++npc_command_count;
    }
}

void draw_npc(Task *task)
{
    int view = npc_visibility(task);
    if (!view) {
        NPC(task)->flags |= NPC_CULLED;
        return;
    }
    NPC(task)->flags &= ~NPC_CULLED;
    if (NPC(task)->flags & NPC_HIDDEN) {
        return;
    }
    njSetTexture(NPC(task)->texture);
    if (view == NPC_VIEW_FULL) {
        NinjaMaterial shadow = npc_route_shadow;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW);
        draw_motion_frame(NPC(task)->model, NPC(task)->motion, NPC(task)->frame,
                          MESH_TOON);
        njPushMatrixEx();
        rotate_y(enemy_shadow_angle - NPC(task)->yaw);
        shadow.alpha = -0.5F;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        set_constant_material(&shadow);
        njSetTexture(enemy_shared_extra_texture);
        njCnkEasyDrawObject(enemy_shared_extra_model);
        njPopMatrixEx();
    } else {
        NinjaMaterial color = npc_route_fade;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        if (view == NPC_VIEW_CLOSE) {
            color.alpha = 1 - NPC(task)->depth * npc_inv_fade;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            draw_motion_frame(NPC(task)->model, NPC(task)->motion,
                              NPC(task)->frame, MESH_TOON);
        } else {
            color.alpha = (NPC(task)->depth - npc_near) * npc_inv_range;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            draw_motion_frame(NPC(task)->model, NPC(task)->motion,
                              NPC(task)->frame, MESH_EASY);
        }
    }
}

void update_alt_npc(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->sound) {
        if (npc->sound->finished) {
            delete_task(&npc->sound->task);
            npc->sound = 0;
        } else {
            position_effect(npc->sound, &npc->position);
        }
    }
    npc->distance = njDistanceP2P(&npc->position, &npc->player->position);
    if (!(npc->flags & (NPC_CULLED | NPC_HIDDEN))) {
        if (npc->state > NPC_WAIT_SPAWN && npc->state != NPC_REACT &&
            (try_npc_player_dodge(task) || try_npc_group_dodge(task))) {
            npc->state = NPC_START_REACTION;
        }
    }
    npc_alt_route_states[npc->state](task);
    if ((npc->placement->model & 0xff) == NPC_ALT_MODEL_B &&
        npc->state == NPC_IDLE_LOOP && !npc->sound &&
        npc->timer++ > 20 * GAME_TICKS_PER_SECOND && npc->depth > 0 &&
        npc->depth < 100.0F) {
        npc->sound = play_npc_sound(task, &npc->position, -4);
        npc->timer = 0;
    }
    njPushMatrixEx();
    njTranslateEx(&npc->position);
    rotate_y(npc->yaw);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
}

void draw_alt_npc(Task *task)
{
    int view = npc_visibility(task);
    if (!view) {
        NPC(task)->flags |= NPC_CULLED;
        return;
    }
    NPC(task)->flags &= ~NPC_CULLED;
    if (NPC(task)->flags & NPC_HIDDEN) {
        return;
    }
    njSetTexture(NPC(task)->texture);
    if (view == NPC_VIEW_FULL) {
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW);
        draw_motion_frame(NPC(task)->model, NPC(task)->motion, NPC(task)->frame,
                          MESH_TOON);
    } else {
        NinjaMaterial color = npc_alt_route_fade;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        if (view == NPC_VIEW_CLOSE) {
            color.alpha = 1 - NPC(task)->depth * npc_inv_fade;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            draw_motion_frame(NPC(task)->model, NPC(task)->motion,
                              NPC(task)->frame, MESH_TOON);
        } else {
            color.alpha = (NPC(task)->depth - npc_near) * npc_inv_range;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            draw_motion_frame(NPC(task)->model, NPC(task)->motion,
                              NPC(task)->frame, MESH_EASY);
        }
    }
}

void init_npc_command(Task *task, Command *entry)
{
    RouteNpc *npc = (RouteNpc *)task;
    NpcCommand *cmd = (NpcCommand *)entry;
    cmd->model = npc->model;
    cmd->texture = npc->texture;
    cmd->motion = npc->motion;
    cmd->frame = npc->frame;
}

static inline void draw_queued_npc(NpcCommand *cmd)
{
    njControl3D(0);
    njSetTexture(cmd->texture);
    draw_motion_frame(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
}

void draw_npc_command(Command *entry)
{
    draw_queued_npc((NpcCommand *)entry);
}
