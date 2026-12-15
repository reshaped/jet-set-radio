#include "timing.h"
#include "event/script_motion.h"
#include "draw/sprites.h"
#include "draw/ninja_state.h"
#include "event/script_partner.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "task/draw.h"
#include "task/pool.h"

void destroy_script_partner(ScriptPartner *partner)
{
    syFree(partner->pose);
    script_partner = 0;
}

#pragma opt_common_subs off
#pragma opt_propagation off
void update_script_partner(ScriptPartner *partner)
{
    JointMatrix joints[2];
    njPushMatrix(0);
    if (partner->path) {
        sample_script_position(partner->path, &partner->position,
                               partner->path_frame);
        sample_script_rotation(partner->path, &partner->rotation,
                               partner->path_frame);
        sample_script_scale(partner->path, &partner->scale,
                            partner->path_frame);
        if (partner->flags & PARTNER_PING_PONG_PATH) {
            if (partner->forward) {
                float last;
                partner->path_frame += MOTION_STEP;
                last = partner->path->frames + -MOTION_STEP;
                if (partner->path_frame >= last) {
                    partner->path_frame = last;
                    partner->forward = 0;
                }
            } else {
                partner->path_frame -= MOTION_STEP;
                if (partner->path_frame <= 0.0F) {
                    partner->path_frame = 0.0F;
                    partner->forward = 1;
                }
            }
        } else {
            partner->path_frame += MOTION_STEP;
            if (partner->path_frame > partner->path->frames + -MOTION_STEP) {
                partner->path_frame = 0.0F;
                partner->path = 0;
            }
        }
    }
    partner->frame += MOTION_STEP;
    if (partner->sound) {
        --partner->sound_ticks;
        if (partner->sound_ticks < 0) {
            delete_task(&partner->sound->task);
            partner->sound = 0;
        } else {
            position_effect(partner->sound, &partner->position);
        }
    }
    partner->extra_frame += MOTION_STEP;
    if (partner->extra_frame >= partner->extra_motion->frames + -MOTION_STEP) {
        partner->accessory = ACCESSORY_LOOP;
        set_partner_accessory(partner, partner->accessory);
        partner->extra_frame = 0.0F;
    }
    switch (partner->state) {
    case SKATER_NEW:
        partner->state = SKATER_LOOP;
        break;
    case SKATER_LOOP:
        if (partner->frame >= partner->motion->frames + -MOTION_STEP) {
            partner->frame = 0.0F;
        }
        break;
    case SKATER_HOLD:
        /* @bug frame goes to 0 before select_partner_motion copies it into
         * previous_frame. the blend back to SCRIPT_IDLE_CLIP then starts from
         * the held clip's first frame, not the frame it ended on */
        if (partner->frame >= partner->motion->frames + -MOTION_STEP) {
            partner->frame = 0.0F;
            select_partner_motion(partner, SCRIPT_IDLE_CLIP);
            blend_script_partner(partner, SKATER_LOOP);
        }
        break;
    case SKATER_BLEND:
        if (partner->frame >= partner->blend_frames) {
            partner->frame = 0.0F;
            partner->state = partner->next_state;
        }
        break;
    }
    sample_script_partner(partner);
    joints[0].joint = ACCESSORY_JOINT;
    joints[0].matrix = partner->accessory_matrix;
    joints[1].joint = -1;
    joints[1].matrix = 0;
    motion_matrices(partner->model, partner->pose, 0.0F, joints);
    njTranslateEx(&partner->position);
    njRotateEx(&partner->rotation, 0);
    njScaleEx(&partner->scale);
    partner->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(partner->task.matrix));
    njPopMatrix(1);
}

void draw_script_partner(ScriptPartner *partner)
{
    apply_camera_lighting();
    njPushMatrix(0);
    njSetTexture(partner->texture);
    draw_motion(partner->model, partner->pose, 0.0F, MESH_TOON);
    njControl3D(0);
    njMultiMatrix(0, MATRIX_ARG(partner->accessory_matrix));
    njSetTexture(partner->extra_texture);
    draw_motion(partner->extra_model, partner->extra_motion,
                partner->extra_frame, MESH_TOON);
    njPopMatrix(1);
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
}

#pragma opt_common_subs reset
#pragma opt_propagation reset

DEFINE_ALTERNATE_CLIP_TEST(partner_clip_is_alternate, ScriptPartner)

void select_partner_motion(ScriptPartner *partner, int id)
{
    partner->previous = partner->motion;
    if (partner->state == SKATER_BLEND) {
        partner->previous_frame = 0.0F;
    } else {
        partner->previous_frame = partner->frame;
    }
    partner->motion_id = id;
    lookup_player_motion(partner->skater, id, &partner->motion);
}

void select_partner_clip(ScriptPartner *partner, Motion *motion)
{
    partner->previous = partner->motion;
    partner->previous_frame = partner->frame;
    partner->motion = motion;
}
