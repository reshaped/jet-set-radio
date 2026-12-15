#pragma opt_common_subs off
#include "archives/archives.h"
#include "hud/font3d.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

typedef struct {
    Task task;
    int requested;
    int loading;
} FontTextureTask;

void init_font3d_texture(Task *, void *);
void update_font3d_texture(Task *);
void draw_font3d_texture(Task *);
void destroy_font3d_texture(Task *);

/* a request while a load runs goes to requested, and the task loads it when
 * the load ends. the task ends once it has loaded the last request */
Task *create_font3d_texture(Task *parent, int index)
{
    FontTextureTask *task = (FontTextureTask *)find_task(TASK_FONT3D_TEXTURE);
    if (task) {
        task->requested = index;
    } else {
        task = (FontTextureTask *)create_task_with_arg(
            parent, update_font3d_texture, draw_font3d_texture,
            init_font3d_texture, destroy_font3d_texture,
            sizeof(FontTextureTask), TASK_FONT3D_TEXTURE,
#ifdef NONMATCHING
            (void *)(intptr_t)index,
#else
            (void *)index,
#endif
            0);
    }
    return (Task *)task;
}

void init_font3d_texture(Task *base, void *arg)
{
    FontTextureTask *task = (FontTextureTask *)base;
#ifdef NONMATCHING
    int index = (int)(intptr_t)arg;
#else
    int index = (int)arg;
#endif
    FontScript script = font3d_texture_script;
    task->requested = index;
    task->loading = index;
    script.steps[0].value = index;
    release_list_textures(TEXTURE_FONT3D);
    CREATE_TRANSITION(base, script.steps);
}

void update_font3d_texture(Task *base)
{
    FontTextureTask *task = (FontTextureTask *)base;
    if (!find_task(TASK_TRANSITION)) {
        if (task->requested == task->loading) {
            delete_task(base);
        } else {
#ifdef NONMATCHING
            init_font3d_texture(base, (void *)(intptr_t)task->requested);
#else
            init_font3d_texture(base, (void *)task->requested);
#endif
        }
    }
}

void draw_font3d_texture(Task *task)
{
}
void destroy_font3d_texture(Task *task)
{
}
