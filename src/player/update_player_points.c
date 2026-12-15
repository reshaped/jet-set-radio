#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "player/player_pose.h"
#include "collision/motion_call.h"
#include "draw/matrix.h"
#include "player/player.h"
#include "stages/stage_targets.h"

/* draw_player draws aux_model on this joint's matrix */
enum { AUX_MODEL_JOINT = 11 };

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

/* register_body_motion takes six arguments. the asm pushes the sixth,
 * player->points, and body_call passes the other five */
static inline void register_player_body(register Player *player)
{
#ifdef __MWERKS__
    enum {
        point_offset = MEMBER_OFFSET(Player, points),
        pose_offset = MEMBER_OFFSET(Player, current_pose)
    };
    register unsigned offset;
    register char *points;
    register Motion *pose;

    /* clang-format off */
    asm {
        MOV.L point_offset, R0
        MOV R0, offset
        MOV player, R2
        MOV R2, points
    }
    /* clang-format on */
    points += offset;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L pose_offset, R0
        MOV.L points, @-R15
        .set reorder
    }
    asm { MOV.L @(R0, player), pose }
    /* clang-format on */
    body_call()(player->body, pose, 0, &player->body_hits, player->task.id);
    pop_argument();
#else
    register_body_motion(player->body, player->current_pose, 0,
                         &player->body_hits, player->task.id, player->points);
#endif
}

void update_player_points(Player *player)
{
    Vec3 offset;
    JointMatrix joints[2];

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->body_angles.x);
    rotate_z(player->body_angles.z);
    rotate_y(player->body_angles.y + ANGLE_HALF_TURN);
    offset.x = 0;
    offset.y = 10;
    offset.z = 0;
    transform_point(&offset, &player->upper_position);
    register_player_body(player);
    if (player->stage_target) {
        transform_target(player->stage_target);
        update_target_instance(player->stage_target, 0);
    }

    joints[0].joint = AUX_MODEL_JOINT;
    joints[0].matrix = player->joint_matrix;
    joints[1].joint = -1;
    joints[1].matrix = 0;
    njPushMatrixEx();
    njUnitMatrix(0);
    motion_matrices(player->model, player->current_pose, 0, joints);
    njPopMatrixEx();
    njPopMatrixEx();

    /* the first copy spells out vec_at(points, indices[0]) */
    {
        int *indices = player_probe_indices;
        Vec3 *points = player->points;
        unsigned offset =
            ((indices[0] << 1) + (unsigned)indices[0]) * sizeof(float);
        player->probes[0] = *(Vec3 *)((char *)points + offset);
        player->probes[1] = *vec_at(points, indices[1]);
        player->probes[2] = *vec_at(points, indices[2]);
    }
    register_player_water_probe(player);
}
