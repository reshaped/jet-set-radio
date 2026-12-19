#include "task/queue.h"
#include "task/trail.h"
#include "camera/camera.h"
#include "effect/effect_camera.h"
#include "draw/ninja_state.h"
#include "task/draw.h"
#include "collision/query.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "midpoint.h"
#endif

RootTask root_task;
Task *camera_task, *alternate_camera;
Command *scene_commands[QUEUE_COUNT];
Command *camera_commands[QUEUE_COUNT];
Command **queue_tail;
unsigned queue_frame;
int queue_disabled, queue_busy, queue_paused;
int request_disable, request_enable;
int request_busy, request_end_busy;
int request_pause, request_resume;
int queue_reserved_a, queue_reserved_b;

enum { SHADOW_INTENSITY = 128 };

void njSetCheapShadowMode(int mode);

void init_task_system(void)
{
    int i;
    clear_bytes(&root_task, sizeof(root_task));
    root_task.task.id = 0;
    camera_task = 0;
    alternate_camera = 0;
    queue_disabled = 0;
    queue_busy = 0;
    queue_paused = 0;
    request_disable = 0;
    request_enable = 0;
    request_busy = 0;
    request_end_busy = 0;
    request_pause = 0;
    request_resume = 0;
    queue_frame = 0;
    queue_reserved_a = 0;
    queue_reserved_b = 0;
    /* long is as wide as int on the SH-4, so the cast changes no value */
    for (i = 0; i < (long)QUEUE_COUNT; ++i) {
        scene_commands[i] = 0;
        camera_commands[i] = 0;
    }
#if defined(DREAMCAST) && SHINE_SCENERY
    port_task_count = 0;
#endif
    for (i = 0; i < TASK_COUNT; ++i) {
        tasks[i] = 0;
    }
    init_collisions();
    init_trail_queue();
    init_camera_cells();
    init_effect_map();
    njInitCamera(&current_camera);
    njSetCheapShadowMode(SHADOW_INTENSITY);
}
