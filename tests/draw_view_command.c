#include <assert.h>
#include <stdint.h>
#include "camera/view_commands.h"

float replay_elapsed = 16.25F;
int replay_camera = 0x12345678;

static Camera fallback, *applied;
static ViewCommand command;
static ViewLighting initial, next;
static int step;

void draw_view_command(ViewCommand *);

void apply_view_camera(Camera *out, Camera *base, ViewCamera *key,
                       Vec3 *position, Angles *rotation, Vec3 *target,
                       float *frame)
{
    assert(step++ == 0);
    assert(out && out != &fallback && base == &fallback);
    assert((uintptr_t)key == (unsigned)replay_camera);
    assert(position == &initial.position && rotation == &initial.rotation);
    assert(target == &initial.target);
    assert(frame != &replay_elapsed && *frame == replay_elapsed);
    *frame += 1.0F;
    out->angle = 0x4567;
    applied = out;
    /* draw_view_command reads the lighting again after this call */
    command.lighting = &next;
}

void apply_player_view(Camera *camera, ViewLighting *lighting)
{
    assert(step++ == 1);
    assert(camera == applied && camera->angle == 0x4567);
    assert(lighting == &next);
}

int main(void)
{
    command.lighting = &initial;
    command.camera = &fallback;
    draw_view_command(&command);
    assert(step == 2 && replay_elapsed == 16.25F);
    return 0;
}
