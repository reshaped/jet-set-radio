#include <assert.h>
#include "player/player_reflection.h"
#include "collision/query.h"
#include "motion/allocate.h"
#include "motion/mix.h"

static Player player;
static Reflection effect;
static ReflectionCommand capture;
static Segment ray;
static Hit contact;
static TextureList textures;
static Model model;
static Motion pose, snapshot;
static int visible, phase;

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(phase++ == 0);
    assert(segment == &ray && start == &player.previous_probe_position &&
           end != start);
    assert(end->x == 8.5F && end->y == -70.0F && end->z == -11.0F);
    assert(start->y == 30.0F && hits == &effect.hits);
    assert(id == 89 && mask == 8);
    *hits = &contact;
}

Motion *allocate_motion(Model *object, Motion *source, unsigned frames)
{
    assert(phase++ == 1);
    assert(capture.textures == &textures && capture.model == &model);
    assert(object == &model && source == &pose && frames == 1);
    return &snapshot;
}

int copy_motion_frame(Model *object, Motion *out, int frame, Motion *source,
                      unsigned index)
{
    assert(phase++ == 2 && capture.pose == &snapshot);
    assert(object == &model && out == &snapshot && source == &pose);
    assert(frame == 0 && index == 0);
    return 0;
}

int origin_visible(float radius, float distance)
{
    assert(phase++ == 3 && radius == 25 && distance == 500);
    return visible;
}

void njControl3D(unsigned flags)
{
    assert(phase++ == 4 && visible && flags == 0x80000000);
}

int njSetTexture(TextureList *list)
{
    assert(phase++ == 5 && list == &textures);
    return 0;
}

int draw_motion(Model *object, Motion *motion, float frame, int mode)
{
    assert(phase++ == 6 && object == &model && motion == &snapshot);
    assert(frame == 0 && mode == 2);
    return 0;
}

void syFree(void *ptr)
{
    assert(phase++ == 7 && ptr == &snapshot);
}

int main(void)
{
    player.previous_probe_position = (Vec3){8.5F, 30, -11};
    effect.task.id = 89;
    effect.probe = &ray;
    probe_reflection(&effect, &player);
    assert(effect.hits == &contact && player.previous_probe_position.y == 30);

    effect.textures = &textures;
    effect.model = &model;
    effect.pose = &pose;
    init_reflection_command(&effect.task, &capture.command);
    assert(phase == 3 && effect.pose == &pose);
    /* the command keeps the effect's textures and model, and its own snapshot
     * of the pose. clearing the effect's fields changes nothing it draws */
    effect.textures = 0;
    effect.model = 0;
    effect.pose = 0;
    draw_reflection_command(&capture.command);
    assert(phase == 4);
    phase = 3;
    visible = 1;
    draw_reflection_command(&capture.command);
    free_reflection_command(&capture.command);
    assert(phase == 8);
    return 0;
}
