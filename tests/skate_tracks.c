#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "draw/rectangle.h"
#include "effect/skate_tracks.h"

static Player player;
static SkateTracks tracks;
static FadingTrack trail;
static int draws, deleted;

Task *find_task(int id)
{
    assert(id == player.task.id);
    return &player.task;
}

void delete_task(Task *task)
{
    assert(task == &trail.task);
    ++deleted;
}

void njGetMatrix(float matrix[4][4])
{
    assert(matrix == trail.task.matrix);
}

int sphere_visible(Vec3 *center, float radius, float distance)
{
    assert(center == trail.positions && radius == 100 && distance == 500);
    return 1;
}

void njDrawPolygon3D(TrackPolygon *polygon, int count, unsigned flags)
{
    unsigned i;
    assert(count == (int)trail.count && polygon->count == trail.count);
    assert(polygon->positions == trail.positions && !polygon->uv &&
           flags == (NJD_FILL | NJD_TRANSPARENT));
    for (i = 0; i < trail.count; ++i) {
        assert(polygon->colors[i] ==
               ((trail.alpha[i] * trail.opacity / 256) << 24));
    }
    ++draws;
}

static void copy_strip(unsigned skate, unsigned samples)
{
    unsigned i;
    memset(&trail, 0, sizeof(trail));
    trail.task.parent = &tracks.task;
    tracks.count[skate] = samples;
    init_fading_track(&trail.task, (void *)(uintptr_t)skate);
    assert(trail.life == 3 * GAME_TICKS_PER_SECOND &&
           trail.player_id == player.task.id);
    assert(trail.count == samples * 2);
    for (i = 0; i < trail.count; ++i) {
        Vec3 point = tracks.positions[skate][i];
        assert(trail.positions[i].x == point.x);
        assert(trail.positions[i].y == point.y);
        assert(trail.positions[i].z == point.z);
        assert(trail.alpha[i] == tracks.alpha[skate][i]);
    }
    for (; i < 40; ++i) {
        assert(trail.positions[i].x == 0);
        assert(trail.alpha[i] == 0);
    }
}

int main(void)
{
    unsigned skate, i;
    int life;
    player.task.id = 301;
    tracks.task.parent = &player.task;
    for (skate = 0; skate < 2; ++skate) {
        for (i = 0; i < 40; ++i) {
            unsigned n = 1 + i + skate * 40;
            tracks.positions[skate][i] = (Vec3){n, n + 10, n + 20};
            tracks.alpha[skate][i] = 255 - n;
        }
    }
    copy_strip(0, 0);
    copy_strip(1, 17);
    copy_strip(0, 1);
    copy_strip(1, 3);

    player.position_delta = (Vec3){1, -2, 3};
    for (life = 3 * GAME_TICKS_PER_SECOND; life >= 0; --life) {
        assert(!deleted);
        update_fading_track(&trail.task);
        assert(trail.life == life - 1);
        assert(trail.opacity == (life >= GAME_TICKS_PER_SECOND
                                     ? 256
                                     : life * 256 / GAME_TICKS_PER_SECOND));
        for (i = 0; i < trail.count; ++i) {
            int age = 3 * GAME_TICKS_PER_SECOND + 1 - life;
            Vec3 start = tracks.positions[1][i];
            assert(trail.positions[i].x == start.x + age);
            assert(trail.positions[i].y == start.y - 2 * age);
            assert(trail.positions[i].z == start.z + 3 * age);
        }
        if (life) {
            draw_fading_track(&trail.task);
        }
    }
    assert(deleted == 1 && draws == 3 * GAME_TICKS_PER_SECOND);
    return 0;
}
