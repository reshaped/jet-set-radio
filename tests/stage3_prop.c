#include <assert.h>
#include "stages/benten/script_prop.h"

/* the prop draws and collides only while its squared distance from the
 * reference point is below ACTIVE_DISTANCE_SQ */
#define ACTIVE_DISTANCE_SQ 40000

static Stage3ScriptProp prop;
static Model model;
static TextureList textures;
static CollisionGroup collision;
static int phase, deleted, queued, registered;
static float distance_squared;

void delete_task(Task *task)
{
    assert(task == &prop.task && phase == 0);
    ++deleted;
}

int njPushMatrixEx(void)
{
    assert(phase == 0);
    phase = 1;
    return 1;
}

void njTranslateEx(Vec3 *v)
{
    assert(phase == 1 && v == &prop.position);
    phase = 2;
}

void njRotateEx(Angles *v, int order)
{
    assert(phase == 2 && v == &prop.rotation && order == 0);
    phase = 3;
}

void njScaleEx(Vec3 *v)
{
    assert(phase == 3 && v == &prop.scale);
    phase = 4;
}

void njGetMatrix(float matrix[4][4])
{
    assert(phase == 4 && matrix == prop.task.matrix);
    assert(prop.task.flags == (TASK_WHEN_PAUSED | TASK_MATRIX));
    phase = 5;
}

float stage_reference_distance_sq(Vec3 *position)
{
    assert(phase == 5 && position == &prop.position);
    phase = 6;
    return distance_squared;
}

void queue_prop_draw(Task *task, TextureList *list, Model *m, Motion *motion,
                     float frame)
{
    assert(phase == 6 && task == &prop.task && list == &textures &&
           m == &model);
    assert(!motion && frame == 0);
    ++queued;
    phase = 7;
}

void register_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points)
{
    assert(phase == 7 && group == &collision && !track && frame == 0);
    assert(hits == &prop.hits && id == 27 && !points);
    /* the update never returns on a hit, so the stub reports none */
    *hits = 0;
    ++registered;
    phase = 8;
}

int njPopMatrixEx(void)
{
    assert(phase >= 6 && phase <= 8);
    phase = 9;
    return 1;
}

int main(void)
{
    int state, enabled, near;
    prop.model = &model;
    prop.textures = &textures;
    prop.collision = &collision;
    prop.task.id = 27;
    for (state = 0; state <= 4; ++state) {
        for (enabled = 0; enabled < 2; ++enabled) {
            for (near = 0; near < 2; ++near) {
                prop.state = state;
                prop.flags = enabled;
                prop.task.flags = TASK_WHEN_PAUSED;
                distance_squared =
                    near ? ACTIVE_DISTANCE_SQ - 1 : ACTIVE_DISTANCE_SQ;
                phase = deleted = queued = registered = 0;
                update_stage3_script_prop(&prop);
                assert(phase == 9 &&
                       prop.state == (state < 2 ? state + 1 : state));
                assert(deleted == (state == 3));
                assert(queued == near && registered == (enabled && near));
            }
        }
    }
    return 0;
}
