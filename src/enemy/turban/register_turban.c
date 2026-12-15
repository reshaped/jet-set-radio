#include "collision/body_model.h"
#include "motion/vector.h"
#include "enemy/turban/turban.h"
#include "player/player.h"
#include "collision/segment_call.h"
#include "collision/motion_call.h"
#include "motion/stack.h"

/* the ground probe starts PROBE_RISE above Turban and ends PROBE_DROP below
 * where he moves to */
#define PROBE_RISE 3.0F
#define PROBE_DROP 1.0F

/* how far along normal the probe's start moves while Turban has
 * ENEMY_OBSTACLE */
#define OBSTACLE_SHIFT 5.0F

/* register_body_motion's sixth argument, a null point list, goes on the
 * stack. the original pushes it there itself */
#ifdef __MWERKS__
#define REGISTER_BODY(body, motion, hits)                                      \
    {                                                                          \
        push_points(0);                                                        \
        body_call()(body, motion, 0.0F, hits, enemy->task.id);                 \
        pop_motion();                                                          \
    }
#else
#define REGISTER_BODY(body, motion, hits)                                      \
    register_body_motion(body, motion, 0.0F, hits, enemy->task.id, 0)
#endif

void register_turban_collision(Turban *enemy)
{
    Vec3 start, end, position, zero;
    unsigned i, j;
    char *cursor;
    unsigned offset;
    char *hit_cursor;
    unsigned sphere_base;
    float distance;
    EnemyTask *owner = enemy->owner;

    if (owner->flags & ENEMY_AIRBORNE || owner->speed != 0.0F ||
        owner->vertical_speed != 0.0F) {
        start = owner->position;
        end = enemy->position;
        start.y += PROBE_RISE;
        end.y -= PROBE_DROP;
        if (enemy->owner->flags & ENEMY_OBSTACLE) {
            start.x += enemy->normal.x * OBSTACLE_SHIFT;
            start.z += enemy->normal.z * OBSTACLE_SHIFT;
        }
#ifdef __MWERKS__
        /* LOCAL_POINT finds a Vec3 local by its slot above the two pushed
         * arguments. the locals lie in reverse order, so end is slot 2 and
         * start is slot 3 */
        push_int_argument(99);
        push_int_argument(enemy->task.id);
        {
            Hit **hits = &enemy->ground_hits;
            Vec3 *to = LOCAL_POINT(end, 2);
            segment_call()(enemy->segment, LOCAL_POINT(start, 3), to, hits);
        }
        pop_segment_arguments();
#else
        register_segment(enemy->segment, &start, &end, &enemy->ground_hits,
                         enemy->task.id, 99);
#endif
    } else {
        enemy->ground_hits = 0;
    }

    if (enemy->owner->distance < 50.0F) {
        REGISTER_BODY(enemy->capsule, enemy->pose, &enemy->body_hits);
    } else if (enemy->owner->distance < 70.0F) {
        refresh_body_position(enemy->capsule);
        enemy->body_hits = 0;
    } else {
        enemy->body_hits = 0;
    }

    if (enemy->state >= TURBAN_START_TRAIL &&
        enemy->state <= TURBAN_END_TRAIL) {
        i = 1;
        j = 0;
        cursor = (char *)enemy + ((i << 1) + (unsigned)i) * sizeof(float);
        offset = j;
        sphere_base = MEMBER_OFFSET(Turban, spheres);
        hit_cursor = (char *)enemy + j * sizeof(Hit *);
        for (; i < (unsigned)enemy->trail_length; cursor += sizeof(Vec3), ++i) {
            if (i % TURBAN_SAMPLES_PER_SPHERE == 1) {
                zero = turban_origin;
                njPushMatrixEx();
                njTranslateEx((Vec3 *)(cursor + MEMBER_OFFSET(Turban, trail)));
                transform_point(&zero, &position);
                distance =
                    njDistanceP2P(&enemy->owner->player->position, &position);
                *(Hit **)((char *)&enemy->sphere_hits + offset) = 0;
                if (distance < 50.0F) {
                    REGISTER_BODY(*(CollisionBody **)((char *)enemy +
                                                      sphere_base + offset),
                                  0,
                                  (Hit **)(hit_cursor +
                                           MEMBER_OFFSET(Turban, sphere_hits)));
                } else if (distance < 70.0F) {
                    refresh_body_position(*(CollisionBody **)((char *)enemy +
                                                              sphere_base +
                                                              offset));
                }
                njPopMatrixEx();
                offset += sizeof(CollisionBody *);
                hit_cursor += sizeof(Hit *);
                ++j;
            }
        }
    }
}
