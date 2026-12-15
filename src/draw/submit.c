#include "draw/ninja_state.h"
#include "draw/screen.h"
#include "draw/matrix.h"
#include "task/task.h"

/* njRenderStart renders what has been drawn since the last render into the
 * frame buffer. njRenderTextureNum renders it into texture index of the current
 * list instead. the port's arm takes Ninja's type */
void njRenderStart(void);
#ifdef NONMATCHING
void njRenderTextureNum(Uint32 index);
#else
void njRenderTextureNum(unsigned index);
#endif

/* render the frame drawn so far. then draw render_tasks' tasks, and render
 * them into texture 0 of render_target's list, which the call leaves current.
 * they draw with the angle of view of a screen 640 pixels wide at distance 500.
 * the call ends on a centered 640 by 480 screen at that distance. it doesn't
 * restore the screen it began with */
void submit_frame(void)
{
    RenderScreen screen;
    RenderTarget *target = &render_target;
    RenderTask *node = &render_tasks;

    njRenderStart();
    screen.dist = (target->width / 640.0F) * 500.0F;
    screen.w = target->width;
    screen.h = target->height;
    screen.cx = target->width / 2;
    screen.cy = target->height / 2;
    njSetScreen(&screen);
    njPushMatrix(0);
    if (!render_has_camera_task()) {
        njSetCamera(&target->camera);
    }
    do {
        if (node->id >= 0) {
            Task *task = find_task(node->id);
            if (task->draw) {
                task->draw(task);
            }
        }
        node = node->next;
    } while (node);
    njPopMatrix(1);
    njSetTexture(&target->textures);
    njRenderTextureNum(0);
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}
