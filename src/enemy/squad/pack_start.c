#include "timing.h"
#pragma opt_common_subs off
#include "enemy/enemy_movement.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "system/member_offset.h"
#include "enemy/squad/pack.h"

void pack_member_start(Task *task)
{
    Vec3 delta;
    EnemyMember *member;
    int index, offset;
    Vec3 *source;

    MEMBER(task)->point.position = MEMBER(task)->next_position =
        MEMBER(task)->previous = MEMBER(task)->point.goal;
    MEMBER(task)->hits = 0;
    MEMBER(task)->state = MEMBER_WAIT;
    MEMBER(task)->animation = MEMBER_ANIM_WAIT;
    MEMBER(task)->frame = 0;
    MEMBER(task)->overlay_frame = 0;
    MEMBER(task)->blend_frame = 0;
    MEMBER(task)->stride_frame = 0;
    MEMBER(task)->point.rotation.x = MEMBER(task)->point.rotation.z = 0;

    njPushMatrixEx();
    njTranslateEx(&(member = MEMBER(task))->point.position);
    rotate_y((member = MEMBER(task))->group->enemy->rotation.y);
    /* PackMember.pace_points gets the pair pack_pace_offsets[point.index],
     * relative to the dog's position and turned to its squad's heading.
     * source and transform_points's destination spell both through byte
     * offsets */
    index = (member = MEMBER(task))->point.index << 1;
    offset = MEMBER_OFFSET(PackMember, pace_points);
    source = (Vec3 *)((char *)pack_pace_offsets +
                      ((index << 1) + (unsigned)index) * sizeof(float));
    transform_points(source, (Vec3 *)((char *)task + offset), 2);
    njPopMatrixEx();
    PACK(task)->pace_index = 0;
    delta = PACK(task)->pace_points[0];
    njSubVector(&delta, &MEMBER(task)->point.position);
    aim_toward_vector(&MEMBER(task)->point.rotation, &delta, ANGLE_HALF_TURN);
    PACK(task)->angle = signed_angle_difference(
        MEMBER(task)->point.rotation.y, MEMBER(task)->group->enemy->rotation.y);
    MEMBER(task)->point.speed = PACE_SPEED;
}
