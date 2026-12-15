/* a view command is the camera of a recorded frame, which draw_frame draws
 * while the queue is paused. where replay_camera names a fixed or an animated
 * shot, that shot replaces the command's camera. the lighting carries the
 * skater's pose, which places the shot */
#include "task/demo.h"
#include "camera/view_call.h"
#ifndef __MWERKS__
#include <stdint.h>
#endif

typedef struct {
    float frame;
    Camera current;
} ViewSample;

void draw_view_command(ViewCommand *command)
{
    ViewSample args;
    ViewLighting *lighting;

    /* apply_view_camera advances the frame it is given. this copy takes the
     * advance, and replay_elapsed keeps its value */
    args.frame = replay_elapsed;
    lighting = command->lighting;
#ifdef __MWERKS__
    /* apply_view_camera's last three arguments are pushed by hand. args then
     * lies APPLY_STACK_ARGUMENTS words above R15, with current after frame */
    push_int_argument((int)&args.frame);
    push_int_argument((int)&lighting->target);
    push_int_argument((int)&lighting->rotation);
    {
        Vec3 *position = &lighting->position;
        apply_call()((Camera *)view_local(APPLY_STACK_ARGUMENTS * sizeof(int) +
                                          sizeof(float)),
                     command->camera, (ViewCamera *)replay_camera, position);
    }
    pop_camera_arguments();
    {
        register ViewLighting **slot = &command->lighting;
        register ViewLighting *value;
        register ViewSample *local = &args;

        /* apply_player_view takes command->lighting as read again here, not
         * the local lighting. .set noreorder bars the scheduler from moving
         * that load */
        /* clang-format off */
        asm {
            .set noreorder
            MOV.L @slot, value
            .set reorder
        }
        /* clang-format on */
        apply_player_view(&local->current, value);
    }
#else
    apply_view_camera(&args.current, command->camera,
                      (ViewCamera *)(uintptr_t)(unsigned)replay_camera,
                      &lighting->position, &lighting->rotation,
                      &lighting->target, &args.frame);
    apply_player_view(&args.current, command->lighting);
#endif
}
