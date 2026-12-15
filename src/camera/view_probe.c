#include "system/member_offset.h"
#include "collision/segment_call.h"
#include "camera/view_commands.h"
#include "collision/contact.h"

/* the overhead eye stands VIEW_OVERHEAD_HEIGHT above player->position, and
 * its aim level with it. the eye lies VIEW_OVERHEAD_EYE_LEAD beyond the
 * skater, away from the desired eye, and the aim VIEW_OVERHEAD_AIM_LEAD */
#define VIEW_OVERHEAD_HEIGHT 30
#define VIEW_OVERHEAD_EYE_LEAD 5
#define VIEW_OVERHEAD_AIM_LEAD 7

#ifdef __MWERKS__

/* each reads a component of the local target, at R15, or of position, which
 * follows it */
/* clang-format off */
#define PROBE_COMPONENT(name, distance, field, reg) \
    static inline float name(void) \
    { \
        enum { index = (distance) + MEMBER_OFFSET(Vec3, field) }; \
        register float value; \
        asm { .set noreorder } \
        asm { MOV index, R0 } \
        asm { .set reorder } \
        asm { FMOV.S @(R0,R15), reg } \
        asm { FMOV reg, value } \
        return value; \
    }
/* clang-format on */

PROBE_COMPONENT(read_target_x, 0, x, FR1)
PROBE_COMPONENT(read_position_x, sizeof(Vec3), x, FR0)
PROBE_COMPONENT(read_target_y, 0, y, FR1)
#else
#define read_target_x() (target.x)
#define read_position_x() (position.x)
#define read_target_y() (target.y)
#endif

void update_view_probe(register PlayerView *view, Player *player)
{
    Vec3 direction, position, target;
    Vec3 *dir;
    float x;

    if (view->probe_active) {
        view->alternate.position.x = view->probe_position.x;
        view->alternate.position.y = view->probe_position.y;
        view->alternate.position.z = view->probe_position.z;
        if (view->probe_hits) {
            SegmentHit *hit = view->probe_hits->data;
            if (hit) {
                view->alternate.position.x = hit->point.x;
                view->alternate.position.y = hit->point.y;
                view->alternate.position.z = hit->point.z;
            }
        }
        view->alternate.direction.x = view->probe_direction.x;
        view->alternate.direction.y = view->probe_direction.y;
        view->alternate.direction.z = view->probe_direction.z;
        view->alternate.angle = VIEW_CHASE_FOV;
        view->alternate.roll = 0;
        view->use_alternate = 1;
    }

    direction.x = view->desired_position.x - player->upper_position.x;
    direction.y = 0;
    direction.z = view->desired_position.z - player->upper_position.z;
    njUnitVector(&direction);
    position.x = player->position.x - direction.x * VIEW_OVERHEAD_EYE_LEAD;
    position.y = player->position.y + VIEW_OVERHEAD_HEIGHT;
    position.z = player->position.z - direction.z * VIEW_OVERHEAD_EYE_LEAD;
    target.x = player->position.x - direction.x * VIEW_OVERHEAD_AIM_LEAD;
    target.y = player->position.y;
    target.z = player->position.z - direction.z * VIEW_OVERHEAD_AIM_LEAD;

#ifdef __MWERKS__
    push_int_argument(VIEW_PROBE_MASK);
    push_int_argument(view->task.id);
    {
        enum { offset = MEMBER_OFFSET(PlayerView, probe) };
        register PlayerView *owner;
        register char *from, *to;
        register Segment *line;

        /* CodeWarrior keeps view in R13. target lies SEGMENT_STACK_ARGUMENTS
         * words above R15, past the pushed ID and mask, and position follows
         * it */
        /* clang-format off */
        asm {
            .set noreorder
            MOV.L offset, R0
            MOV R15, R6
            MOV R6, to
            MOV R13, R7
            MOV R7, owner
            .set reorder
        }
        asm {
            MOV.L @(R0,view), line
            MOV R15, from
        }
        /* clang-format on */
        segment_call()(
            line, (Vec3 *)(from + SEGMENT_STACK_ARGUMENTS * sizeof(int)),
            (Vec3 *)(to + SEGMENT_STACK_ARGUMENTS * sizeof(int) + sizeof(Vec3)),
            &owner->probe_hits);
    }
    pop_argument_pair();
#else
    register_segment(view->probe, &target, &position, &view->probe_hits,
                     view->task.id, VIEW_PROBE_MASK);
#endif
    view->probe_active = 1;
    view->probe_position = position;
    dir = &view->probe_direction;
    x = read_target_x() - read_position_x();
    dir->x = x;
    view->probe_direction.y = read_target_y() - position.y;
    view->probe_direction.z = target.z - position.z;
    njUnitVector(dir);
}
