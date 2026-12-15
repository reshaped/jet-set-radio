/* the idle dimmer: a black quad over the screen, whose alpha rises to a
 * half. the main task starts it after IDLE_TICKS, five minutes, without
 * input. input ends it, and so does any state in which idle_allowed
 * returns 0 */
#include "task/queue.h"
#include "draw/render.h"
#include "draw/ninja_state.h"
#include "task/scene.h"
#include "task/stage.h"
#include "input/input.h"

/* the dimmer stays off while the scene's step is one of these */
SceneStep no_idle_steps[] = {scene_enter_opening_logo,
                             scene_start_opening_logo,
                             scene_wait_opening_logo,
                             scene_finish_opening_logo,
                             scene_load_opening,
                             scene_start_opening,
                             scene_wait_opening,
                             scene_finish_opening,
                             scene_load_title,
                             scene_start_logo,
                             scene_wait_logo,
                             scene_load_replay,
                             scene_enter_title,
                             scene_wait_title_assets,
                             scene_begin_attract,
                             scene_leave_title,
                             scene_choose_attract_skater,
                             scene_load_attract_mission,
                             scene_load_attract_set,
                             scene_load_attract_area,
                             scene_load_attract_skater,
                             scene_wait_attract_skater,
                             scene_start_attract,
                             scene_wait_attract,
                             scene_leave_attract,
                             scene_load_garage,
                             scene_start_garage,
                             scene_wait_garage,
                             scene_leave_garage,
                             scene_start_editor,
                             scene_load_mission,
                             scene_load_mission_set,
                             scene_load_stage,
                             scene_load_skater,
                             scene_load_promo,
                             scene_start_stage,
                             scene_load_demo,
                             scene_start_demo,
                             scene_wait_demo,
                             scene_finish_demo,
                             scene_start_load,
                             scene_start_save,
                             scene_start_ending,
                             scene_wait_ending,
                             scene_leave_ending,
                             0};

enum { SCREEN_WIDTH = 640, SCREEN_HEIGHT = 480 };
#define IDLE_ALPHA_MAX 0.5F
/* the alpha the dimmer adds each tick. it reaches IDLE_ALPHA_MAX in 2.5
 * seconds, at 30 ticks a second or PAL50's 25 */
#ifdef JGR_PAL50
#define IDLE_ALPHA_STEP 0.00799999945F
#else
#define IDLE_ALPHA_STEP (1.0F / 150.0F)
#endif
enum { IDLE_DEPTH = 10 };

enum IdleState {
    IDLE_START = 0,
    IDLE_WAIT = 1,
    IDLE_DIM = 2,
    IDLE_WAKE = 3,
    IDLE_DELETE = 4
};

typedef struct {
    Task task;
    signed char state;
    float alpha, red, green, blue;
} IdleTask;

void idle_init(IdleTask *);
void idle_destroy(IdleTask *);
void idle_update(IdleTask *);
void idle_draw(IdleTask *);
int idle_input_active(void);

Task *start_idle(Task *parent)
{
    Task *idle = find_task(TASK_IDLE);
    if (idle) {
        return idle;
    }
    return create_task(parent, (TaskCallback)idle_update,
                       (TaskCallback)idle_draw, (TaskCallback)idle_init,
                       (TaskCallback)idle_destroy, sizeof(IdleTask), TASK_IDLE,
                       TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}

int idle_allowed(void)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        SceneStep step = scene->step;
        SceneStep *p;
        for (p = no_idle_steps; *p; ++p) {
            if (*p == step) {
                return 0;
            }
        }
    }
    if (queue_busy) {
        return 0;
    }
    if (find_task(TASK_PAUSE_MENU) || find_task(TASK_RETRY_MENU)) {
        return 0;
    }
    if (find_task(TASK_PLAY) && get_play_state() == PLAY_PREVIEW) {
        return 0;
    }
    return 1;
}

void idle_init(IdleTask *idle)
{
    idle->state = IDLE_START;
    idle->alpha = 0;
    idle->red = 0;
    idle->green = 0;
    idle->blue = 0;
}

void idle_destroy(IdleTask *idle)
{
}

void idle_update(IdleTask *idle)
{
    switch (idle->state) {
    case IDLE_START:
        idle->state = IDLE_WAIT;
        /* fall through */
    case IDLE_WAIT:
        idle->state = IDLE_DIM;
        break;
    case IDLE_DIM:
        idle->alpha += IDLE_ALPHA_STEP;
        if (idle->alpha > IDLE_ALPHA_MAX) {
            idle->alpha = IDLE_ALPHA_MAX;
        }
        if (idle_input_active() || !idle_allowed()) {
            idle->state = IDLE_WAKE;
        }
        break;
    case IDLE_WAKE:
        idle->state = IDLE_DELETE;
        /* fall through */
    case IDLE_DELETE:
        delete_task(&idle->task);
        break;
    default:
        for (;;) {
        }
    }
}

void idle_draw(IdleTask *idle)
{
    PolygonVertex quad[4];
    unsigned color;
    njControl3D(0);
    color = ((int)(idle->alpha * 255.0F) << 24) |
            ((int)(idle->red * 255.0F) << 16) |
            ((int)(idle->green * 255.0F) << 8) | (int)(idle->blue * 255.0F);
    quad[0].x = 0;
    quad[0].y = 0;
    quad[0].z = IDLE_DEPTH;
    quad[0].col = color;
    quad[1].x = 0;
    quad[1].y = SCREEN_HEIGHT;
    quad[1].z = IDLE_DEPTH;
    quad[1].col = color;
    quad[2].x = SCREEN_WIDTH;
    quad[2].y = 0;
    quad[2].z = IDLE_DEPTH;
    quad[2].col = color;
    quad[3].x = SCREEN_WIDTH;
    quad[3].y = SCREEN_HEIGHT;
    quad[3].z = IDLE_DEPTH;
    quad[3].col = color;
    njDrawPolygon(quad, 4, 1);
}

int idle_input_active(void)
{
    if (PORT_A_ACTIVE()) {
        return 1;
    }
    return 0;
}
