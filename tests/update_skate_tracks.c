#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "effect/skate_tracks.h"

static SkateTracks tracks;
static Player player;
static FadingTrack fades[2];
static unsigned spawned[2], matrices, deletes, searches;
static int next_id = 300;

void delete_task(Task *task)
{
    assert(task == &tracks.task);
    ++deletes;
}

#ifdef NONMATCHING
void njGetMatrix(NJS_MATRIX *matrix)
#else
void njGetMatrix(float matrix[4][4])
#endif
{
    assert(matrix == MATRIX_ARG(tracks.task.matrix));
    assert(tracks.task.flags == (TASK_NEW | TASK_MATRIX));
    ++matrices;
}

void update_fading_track(Task *task)
{
    (void)task;
    assert(0);
}

void draw_fading_track(Task *task)
{
    (void)task;
    assert(0);
}

int find_free_task_id(int first, int last)
{
    assert(first == 295 && last == 441);
    ++searches;
    return next_id;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    uintptr_t side = (uintptr_t)arg;
    FadingTrack *f;
    assert(parent == &tracks.task && id >= 0 && id == next_id &&
           size == sizeof(FadingTrack));
    assert(update == update_fading_track && draw == draw_fading_track);
    assert(init == init_fading_track && !destroy && !flags && side < 2);
    ++spawned[side];
    f = &fades[side];
    f->task.parent = parent;
    init(&f->task, arg);
    assert(f->count == tracks.count[side] * 2 &&
           f->life == 3 * GAME_TICKS_PER_SECOND && f->player_id == 106);
    assert(
        !memcmp(f->positions, tracks.positions[side], f->count * sizeof(Vec3)));
    assert(!memcmp(f->alpha, tracks.alpha[side], f->count * sizeof(unsigned)));
    return &f->task;
}

static void step(int motion, float frame)
{
    unsigned old = matrices;
    player.motion = motion;
    player.motion_frame = frame;
    update_skate_tracks(&tracks.task);
    assert(matrices == old + 1);
}

int main(void)
{
    unsigned i, side;
    tracks.task.flags = TASK_NEW;
    tracks.task.parent = &player.task;
    player.task.id = 106;
    for (i = 0; i < 30; ++i) {
        player.points[i] = (Vec3){i, 2 * i, 3 * i};
    }
    player.state = 11;
    update_skate_tracks(&tracks.task);
    player.state = 10;
    update_skate_tracks(&tracks.task);
    assert(deletes == 2 && !matrices);
    player.state = 0;
    player.speed = SPEED_KMH(10);
    step(6, 1);
    assert(!tracks.count[0] && !tracks.count[1]);
    player.speed = 1;
    player.lean = -0.5F;
    player.position_delta = (Vec3){1, -2, 3};
    step(7, 1.5F);
    for (side = 0; side < 2; ++side) {
        assert(tracks.count[side] == 1);
        assert(!memcmp(tracks.corners[side], player.points + 8 + 4 * side,
                       4 * sizeof(Vec3)));
        assert(!memcmp(tracks.positions[side], &tracks.corners[side][1],
                       2 * sizeof(Vec3)));
        assert(!tracks.alpha[side][0] && !tracks.alpha[side][1]);
    }
    step(6, 2);
    assert(tracks.count[0] == 2 && tracks.count[1] == 2);
    assert(tracks.positions[0][1].x == 10 && tracks.positions[0][1].y == 16);
    assert(tracks.positions[0][1].z == 30 && tracks.positions[0][2].z == 33);
    assert(tracks.alpha[0][0] == 40 && tracks.alpha[0][3] == 40);
    player.lean = 10;
    step(6, 3);
    assert(tracks.count[0] == 3 && !tracks.count[1] && spawned[1] == 1);
    assert(tracks.alpha[0][0] == 255 && tracks.alpha[0][5] == 255);
    assert(tracks.alpha[0][1] == 40 && tracks.alpha[0][4] == 40);
    tracks.count[0] = 17;
    step(6, 4);
    assert(!tracks.count[0] && spawned[0] == 1 && fades[0].count == 34);
    step(7, 0);
    assert(!tracks.count[0] && tracks.count[1] == 1);
    step(0, 0);
    assert(!tracks.count[1] && searches == 2);
    tracks.count[0] = tracks.count[1] = 2;
    next_id = -1;
    step(0, 1);
    assert(!tracks.count[0] && !tracks.count[1] && searches == 4);
    assert(spawned[0] == 1 && spawned[1] == 1);
    tracks.count[0] = tracks.count[1] = 2;
    next_id = 302;
    step(0, 1);
    assert(spawned[0] == 2 && spawned[1] == 2 && searches == 6);
    /* skate 1 touches the ground on the cycle's last frame and on its first.
     * its strip grows across the wrap, while skate 0 leaves none */
    step(7, 27.75F);
    assert(!tracks.count[0] && tracks.count[1] == 1);
    step(7, 0);
    assert(!tracks.count[0] && tracks.count[1] == 2);
#ifdef NONMATCHING
    step(7, 28);
    assert(!tracks.count[0] && !tracks.count[1] && spawned[1] == 3);
    step(7, -1);
    assert(!tracks.count[0] && !tracks.count[1]);
    tracks.task.parent = 0;
    update_skate_tracks(&tracks.task);
    assert(deletes == 3);
#endif
    return 0;
}
