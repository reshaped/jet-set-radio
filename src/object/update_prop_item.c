#include "timing.h"
#include "runtime.h"
#include "collision/motion_call.h"
#include "draw/matrix.h"
#include "object/prop_items.h"
#include "motion/vector.h"

#define SPHERE_MASK 1
#define ITEM_RADIUS 2.0F
/* each tick, roll and yaw grow by a random share of these, in degrees */
#define ROLL_SPIN 40.0F
#define YAW_SPIN 20.0F
#define FULL_TURN_ANGLE 65536.0F
#define FULL_TURN_DEGREES 360.0F

#ifdef __MWERKS__
typedef void (*SphereCall)(Sphere *, BoundingSphere *, Hit **, int);

static inline SphereCall sphere_call(void)
{
    register SphereCall fn;
    /* clang-format off */
    asm { MOV.L register_sphere, fn }
    /* clang-format on */
    return fn;
}

/* the original's register_sphere call, which the port's arm spells plainly.
 * it reads its caller's frame. the caller keeps its bounds at R15, and its
 * task in R13, or R14 in PAL50 */
static inline void register_item_bounds(Task *task)
{
    enum {
        sphere = MEMBER_OFFSET(PropItem, sphere),
        hits = MEMBER_OFFSET(PropItem, sphere_hits)
    };
    register unsigned sphere_offset, hits_offset;
    register Task *item;
    register char *sp;

    /* register_sphere takes its fifth argument on the stack. the push moves
     * bounds from R15 to R15 + 4 */
    push_int_argument(SPHERE_MASK);
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L sphere, sphere_offset
        MOV R15, R5
        MOV R5, sp
        MOV.L hits, hits_offset
#ifdef JGR_PAL50
        MOV R14, R6
#else
        MOV R13, R6
#endif
        MOV R6, item
        .set reorder
    }
    /* clang-format on */
    sphere_call()(*(Sphere **)((char *)task + sphere_offset),
                  (BoundingSphere *)(sp + sizeof(int)),
                  (Hit **)((char *)item + hits_offset), task->id);
    pop_argument();
}
#endif

void update_prop_item(Task *task)
{
    Hit *hit;
    Vec3 *point;
    Vec3 offset;
    BoundingSphere bounds;

    switch (ITEM(task)->state) {
    case PROP_ITEM_START:
        ITEM(task)->state = PROP_ITEM_MOVE;
        /* fall through */
    case PROP_ITEM_MOVE:
        point = 0;
        ++ITEM(task)->ticks;
        if (!(ITEM(task)->ticks % (GAME_TICKS_PER_SECOND / 6))) {
            hit = ITEM(task)->sphere_hits;
            if (hit) {
                do {
                    if (hit->id == ITEM(task)->owner_id) {
                        point = hit->data;
                    }
                    hit = hit->next;
                } while (hit);
            }
            if (point) {
                create_prop_item(ITEM(task)->group, point->x, point->y,
                                 point->z);
            }
        }
        ITEM(task)->roll += rand() / RAND_RANGE * ROLL_SPIN;
        ITEM(task)->yaw += rand() / RAND_RANGE * YAW_SPIN;
        /* the sphere registers one tick before each check above, which reads
         * the hits this registration finds */
        if (!((ITEM(task)->ticks + 1) % (GAME_TICKS_PER_SECOND / 6))) {
            offset = prop_item_offset;
            njPushMatrixEx();
            njUnitMatrix(0);
            njTranslateEx(&ITEM(task)->position);
            njRotateY(0, ITEM(task)->yaw * FULL_TURN_ANGLE / FULL_TURN_DEGREES);
            njRotateZ(0,
                      ITEM(task)->roll * FULL_TURN_ANGLE / FULL_TURN_DEGREES);
            njCalcPoint(0, &offset, &bounds.center);
            njPopMatrixEx();
            bounds.radius = ITEM_RADIUS;
#ifdef __MWERKS__
            register_item_bounds(task);
#else
            register_sphere(ITEM(task)->sphere, &bounds,
                            &ITEM(task)->sphere_hits, task->id, SPHERE_MASK);
#endif
            njPushMatrixEx();
            njTranslateEx(&bounds.center);
            REGISTER_MOTION(body_track_call, ITEM(task)->body, 0, 0.0F,
                            &ITEM(task)->body_hits, task->id);
            njPopMatrixEx();
        }
        if (ITEM(task)->ticks > 4 * GAME_TICKS_PER_SECOND) {
            ITEM(task)->state = PROP_ITEM_STOP;
        }
        prepare_prop_item(task);
        break;
    case PROP_ITEM_STOP:
        ITEM(task)->state = PROP_ITEM_REMOVE;
        /* fall through */
    case PROP_ITEM_REMOVE:
        delete_task(task);
        break;
    }
    if (ITEM(task)->sound) {
        if (ITEM(task)->sound->finished) {
            delete_task(&ITEM(task)->sound->task);
            ITEM(task)->sound = 0;
        } else {
            position_effect(ITEM(task)->sound, &ITEM(task)->position);
        }
    }
}
