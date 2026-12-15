#include "timing.h"
#include "motion/aim.h"
#include "enemy/denki/child.h"
#include "collision/segment_call.h"
#include "collision/motion_call.h"

/* the ground probe runs from PROBE_HEIGHT above the wave to PROBE_HEIGHT
 * below a point ahead. the point ahead is the wave's position plus its heading.
 * the heading's x and z are scaled by PROBE_REACH, and its y by PROBE_CLIMB */
#define PROBE_HEIGHT 5.0F
/* 60 km/h and 30 km/h as units a tick, at either tick rate */
#define PROBE_REACH (5.555556F * MOTION_STEP)
#define PROBE_CLIMB (2.777778F * MOTION_STEP)

#ifdef __MWERKS__
#pragma opt_common_subs off

/* pop the argument push_points pushed, as pop_argument does. unlike
 * pop_argument, it leaves the move to R15 outside .set noreorder */
static inline void pop_points(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}
#endif

void register_denki_wave_contacts(DenkiWave *wave)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    Vec3 start, end, direction, position;
    float distance;

    angles_to_vector(&wave->rotation, &direction);
    position = wave->position;
    end = position;
    start = position;
    start.y += PROBE_HEIGHT;
    end.y += direction.y * PROBE_CLIMB + (-PROBE_HEIGHT);
    end.x += direction.x * PROBE_REACH;
    end.z += direction.z * PROBE_REACH;
    REGISTER_LOCAL_SEGMENT(wave->segment, LOCAL_POINT(start, 3),
                           LOCAL_POINT(end, 2), &wave->ground, wave->task.id,
                           4);

    distance = njDistanceP2P(&wave->position, &player->position);
    if (distance < DENKI_CONTACT_DISTANCE) {
        /* both arms make one call. CodeWarrior's arm pushes points, the one
         * argument passed on the stack, by hand */
#ifdef __MWERKS__
        push_points(0);
        body_call()(wave->body, 0, 0, &wave->hits, wave->task.id);
        pop_points();
#else
        register_body_motion(wave->body, 0, 0, &wave->hits, wave->task.id, 0);
#endif
    } else if (distance < DENKI_REFRESH_DISTANCE) {
        refresh_body_position(wave->body);
    }
}
