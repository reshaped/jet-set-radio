#include "camera/view_commands.h"
#include "system/member_offset.h"
#include "collision/segment_call.h"

/* the ground probe ends VIEW_GROUND_REACH beyond player->position, away from
 * the desired eye, and VIEW_GROUND_DEPTH below it */
#define VIEW_GROUND_REACH 30
#define VIEW_GROUND_DEPTH 5

#ifdef __MWERKS__
/* push_mask and push_probe_id push register_segment's last two arguments by
 * hand, the mask first. push_probe_id reads task->id. the ID ends at R15 */
static inline void push_mask(register int mask)
{
    /* clang-format off */
    asm { MOV.L mask, @-R15 }
    /* clang-format on */
}

static inline void push_probe_id(register Task *task)
{
    enum { id = MEMBER_OFFSET(Task, id) };
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L @(id,task), R0
        MOV.L R0, @-R15
        .set reorder
    }
    /* clang-format on */
}
#endif

void probe_view_ground(PlayerView *view, Player *player)
{
    Vec3 direction, end;

    if (view->active) {
        direction.x = player->upper_position.x - view->desired_position.x;
        direction.y = 0;
        direction.z = player->upper_position.z - view->desired_position.z;
        njUnitVector(&direction);
        end.x = player->position.x + direction.x * VIEW_GROUND_REACH;
        end.y = player->position.y - VIEW_GROUND_DEPTH;
        end.z = player->position.z + direction.z * VIEW_GROUND_REACH;
#ifdef __MWERKS__
        push_mask(VIEW_PROBE_MASK);
        push_probe_id(&view->task);
        {
            enum {
                segment = MEMBER_OFFSET(PlayerView, ground),
                position = MEMBER_OFFSET(Player, upper_position)
            };
            register unsigned line_offset, point_offset;
            register PlayerView *owner;
            register char *sp;

            /* CodeWarrior keeps view in R13. end lies SEGMENT_STACK_ARGUMENTS
             * words above R15, past the pushed mask and ID */
            /* clang-format off */
            asm {
                .set noreorder
                MOV.L segment, line_offset
                MOV R13, R7
                MOV R7, owner
                MOV.L position, point_offset
                MOV R15, R6
                MOV R6, sp
                .set reorder
            }
            /* clang-format on */
            segment_call()(*(Segment **)((char *)view + line_offset),
                           (Vec3 *)((char *)player + point_offset),
                           (Vec3 *)(sp + SEGMENT_STACK_ARGUMENTS * sizeof(int)),
                           &owner->ground_hits);
        }
        pop_segment_arguments();
#else
        register_segment(view->ground, &player->upper_position, &end,
                         &view->ground_hits, view->task.id, VIEW_PROBE_MASK);
#endif
    } else {
        view->ground_hits = 0;
    }
}
