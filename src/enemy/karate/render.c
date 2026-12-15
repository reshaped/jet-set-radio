#include "enemy/karate/karate.h"
#include "enemy/squad/guard_command.h"
#include "stages/draw.h"
#include "motion/discrete.h"
#include "motion/fade.h"
#include "motion/mesh.h"

/* draw_guard_command draws nothing while guard_bounds' center lies past
 * this camera depth */
#define GUARD_COMMAND_DEPTH 500.0F

#pragma opt_common_subs off
void draw_guard_extra(Task *task)
{
    if (GUARD(task)->first || GUARD(task)->second) {
        njSetTexture(karate_extra_texture);
    }
    if (GUARD(task)->first) {
        draw_motion(karate_extra_model, GUARD(task)->first,
                    GUARD(task)->first_frame, MESH_SIMPLE);
    }
    if (GUARD(task)->second) {
        draw_motion(karate_extra_model, GUARD(task)->second,
                    GUARD(task)->second_frame, MESH_SIMPLE);
    }
}

#pragma opt_common_subs reset
void init_guard_command(Task *task, Command *entry)
{
    GuardMember *g = (GuardMember *)task;
    GuardCommand *cmd = (GuardCommand *)entry;
    cmd->model = g->member.model;
    cmd->base = g->member.base;
    cmd->blend = g->member.blend;
    cmd->frame = g->member.frame;
    cmd->blend_frame = g->member.blend_frame;
    cmd->weight = g->member.weight;
    cmd->first = g->first;
    cmd->second = g->second;
    cmd->first_frame = g->first_frame;
    cmd->second_frame = g->second_frame;
    cmd->type = g->member.group->enemy->type;
    retain_enemy_bank(cmd->type);
}

void destroy_guard_command(Command *entry)
{
    GuardCommand *cmd = (GuardCommand *)entry;
    release_enemy_bank(cmd->type);
}

void draw_guard_command(Command *entry)
{
    GuardCommand *cmd = (GuardCommand *)entry;
    float depth;
    if (sphere_depth_visible(&guard_bounds.center, guard_bounds.radius,
                             GUARD_COMMAND_DEPTH, &depth)) {
        njControl3D(0);
        njSetTexture(karate_texture);
        if (cmd->blend) {
            draw_motion_fade(cmd->model, cmd->base, cmd->blend, cmd->frame,
                             cmd->blend_frame, cmd->weight, MESH_TOON);
        } else {
            draw_motion(cmd->model, cmd->base, cmd->frame, MESH_TOON);
        }

        if (cmd->first || cmd->second) {
            njSetTexture(karate_extra_texture);
        }
        if (cmd->first) {
            draw_motion_frame(karate_extra_model, cmd->first, cmd->first_frame,
                              MESH_SIMPLE);
        }
        if (cmd->second) {
            draw_motion_frame(karate_extra_model, cmd->second,
                              cmd->second_frame, MESH_SIMPLE);
        }
    }
}
