#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "ninja_memory.h"
#include "system/member_offset.h"
#include "enemy/squad/enemy_member.h"
#include "task/draw.h"
#include "collision/contact.h"

/* m->field, addressed through its byte offset, which it stores in offset */
#define COMPONENT(m, field, offset)                                            \
    (*(float *)((char *)(m) + ((offset) = MEMBER_OFFSET(EnemyMember, field))))

#define DELTA(p, a, b)                                                         \
    do {                                                                       \
        (p).x = (a).x - (b).x;                                                 \
        (p).y = (a).y - (b).y;                                                 \
        (p).z = (a).z - (b).z;                                                 \
    } while (0)

#define MIDPOINT(a, b, c) (((a).c + (b).c) * 0.5F)

#define TILT                                                                   \
    do {                                                                       \
        njPushMatrixEx();                                                      \
        rotate_x(angles.x);                                                    \
        rotate_y(-angles.y);                                                   \
        transform_vector(&delta, &local);                                      \
        njPopMatrixEx();                                                       \
        aim_toward_vector(&angles, &local, ANGLE_HALF_TURN);                   \
        m->point.rotation.z = angles.x;                                        \
    } while (0)

#pragma opt_common_subs off
void resolve_member_probes(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Hit *hit;
    Vec3 probe[3];
    int grounded[3];
    Vec3 normal;
    unsigned i;
    int center;
    float limit, step;

    hit = m->hits;
    m->hits = 0;
    while (hit && hit->id == task->id) {
        hit = hit->next;
    }
    if (hit) {
        SegmentHit *floor = hit->data;
        m->next_position = floor->point;
        njMemCopy(&normal, &floor->plane.normal, sizeof(Vec3));
        m->vertical_speed = 0;
        center = 1;
    } else {
        m->next_position.y += m->vertical_speed;
        m->vertical_speed -= (step = m->group->movement->speed_step);
        if (m->vertical_speed < (limit = -m->group->movement->top_speed)) {
            m->vertical_speed = limit;
        }
        center = 0;
    }

    /* update_enemy_member places the probes at member_hold_grab_points. probes
     * 0 and 1 stand side by side at one end of the member. probe 2 stands on
     * its centerline at the other end */
    i = 0;
    do {
        probe[i] = m->probe_position[i];
        hit = m->probe_hits[i];
        while (hit && hit->id == task->id) {
            hit = hit->next;
        }
        if (hit) {
            probe[i].y = ((SegmentHit *)hit->data)->point.y;
            m->probe_speed[i] = 0;
            grounded[i] = 1;
        } else {
            probe[i].y += m->probe_speed[i];
            m->probe_speed[i] -= m->group->movement->speed_step;
            if (m->probe_speed[i] < (limit = -m->group->movement->top_speed)) {
                m->probe_speed[i] = limit;
            }
            grounded[i] = 0;
        }
        m->probe_position[i].y = probe[i].y;
        m->probe_hits[i] = 0;
    } while (++i < 3);

    if (center) {
        Vec3 delta, local;
        Angles angles;

        if (grounded[0] && grounded[1]) {
            float mx, my, mz;
            mx = MIDPOINT(m->probe_position[1], m->probe_position[0], x);
            my = MIDPOINT(m->probe_position[1], m->probe_position[0], y);
            mz = MIDPOINT(m->probe_position[0], m->probe_position[1], z);
            delta.x = m->next_position.x - mx;
            delta.y = m->next_position.y - my;
            delta.z = m->next_position.z - mz;
            aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
            m->point.rotation.x = angles.x;
            DELTA(delta, m->probe_position[0], m->probe_position[1]);
            TILT;
        } else if (grounded[2]) {
            DELTA(delta, m->probe_position[2], m->next_position);
            aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
            m->point.rotation.x = angles.x;
            if (grounded[0] || grounded[1]) {
                DELTA(delta, m->next_position, delta);
                if (grounded[0]) {
                    DELTA(delta, m->probe_position[0], delta);
                } else {
                    DELTA(delta, delta, m->probe_position[1]);
                }
                TILT;
            }
        } else {
            Vec3 transformed;
            njPushMatrixEx();
            rotate_y(m->point.yaw);
            transform_vector(&normal, &transformed);
            njPopMatrixEx();
            align_to_normal(&m->point.rotation, &transformed);
        }
    } else {
        Vec3 delta;
        Angles angles;
        float mx, my, mz;
        int max_angle;
        int first, second;

        /* with no center hit, the member stands midway between probe 2 and
         * probes 0 and 1's midpoint. that line sets its pitch, and the line
         * from probe 1 to probe 0 its roll */
        mx = (COMPONENT(m, probe_position[1].x, second) +
              COMPONENT(m, probe_position[0].x, first)) *
             0.5F;
        my = (COMPONENT(m, probe_position[1].y, second) +
              COMPONENT(m, probe_position[0].y, first)) *
             0.5F;
        mz = (COMPONENT(m, probe_position[0].z, first) +
              COMPONENT(m, probe_position[1].z, second)) *
             0.5F;
        COMPONENT(m, next_position.x, second) =
            (COMPONENT(m, probe_position[2].x, first) + mx) * 0.5F;
        COMPONENT(m, next_position.y, second) =
            (COMPONENT(m, probe_position[2].y, first) + my) * 0.5F;
        COMPONENT(m, next_position.z, second) =
            (COMPONENT(m, probe_position[2].z, first) + mz) * 0.5F;

        max_angle = ANGLE_HALF_TURN;
        delta.x = COMPONENT(m, probe_position[2].x, first) - mx;
        delta.y = COMPONENT(m, probe_position[2].y, first) - my;
        delta.z = COMPONENT(m, probe_position[2].z, first) - mz;
        aim_toward_vector(&angles, &delta, max_angle);
        m->point.rotation.x = angles.x;
        DELTA(delta, m->probe_position[0], m->probe_position[1]);
        aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
        m->point.rotation.z = angles.x;
    }
    m->point.position = m->next_position;
}
