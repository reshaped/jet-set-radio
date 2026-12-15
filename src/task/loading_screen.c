#include "object/stage_play.h"
#include "game.h"
#include "task/attract_readiness.h"
#include "task/queue.h"
#include "text/text.h"

enum {
    CHECK_AREA,
    START_REPLAY,
    WAIT_REPLAY,
    BEGIN_LOADING,
    WAIT_AREA,
    FINISH_LOADING
};

#define MESSAGE_CENTER_X 320.0F
#define MESSAGE_DEPTH (-1.5F)
enum { MESSAGE_Y = 240 };
/* the message is hidden for one draw in every BLINK_PERIOD draws.
 * BLINK_PERIOD must be a power of two, since the draw masks loading_frame
 * with BLINK_PERIOD - 1 */
enum { BLINK_PERIOD = 32 };

int loading_frame;

void init_loading_task(Task *task, void *arg)
{
    AreaLoadingTask *loading = (AreaLoadingTask *)task;
    loading->replay_cameras = arg;
    if (loading->replay_cameras) {
        loading->state = CHECK_AREA;
    } else {
        loading->state = BEGIN_LOADING;
    }
}

void destroy_loading_task(Task *task)
{
    request_enable = 1;
}

void update_loading_task(Task *task)
{
    AreaLoadingTask *loading = (AreaLoadingTask *)task;
    switch (loading->state) {
    case CHECK_AREA:
        if (find_task(area_loader_id)) {
            loading->state = START_REPLAY;
        } else {
            loading->state = BEGIN_LOADING;
        }
        break;
    case START_REPLAY:
        if (find_task(area_loader_id)) {
            if (loading->replay_cameras) {
                if (*loading->replay_cameras) {
                    start_replay(task, *loading->replay_cameras);
                    loading->state = WAIT_REPLAY;
                } else {
                    loading->state = BEGIN_LOADING;
                }
            } else {
                loading->state = BEGIN_LOADING;
            }
        } else {
            loading->state = FINISH_LOADING;
        }
        break;
    case WAIT_REPLAY:
        if (!find_task(TASK_REPLAY)) {
            ++loading->replay_cameras;
            loading->state = START_REPLAY;
        }
        break;
    case BEGIN_LOADING:
        if (find_task(area_loader_id)) {
            request_disable = 1;
            loading->state = WAIT_AREA;
        } else {
            loading->state = FINISH_LOADING;
        }
        break;
    case WAIT_AREA:
        if (!find_task(area_loader_id)) {
            request_enable = 1;
            loading->state = FINISH_LOADING;
        }
        break;
    case FINISH_LOADING:
        delete_task(task);
        break;
    }
}

void draw_loading_task(Task *task)
{
    AreaLoadingTask *loading = (AreaLoadingTask *)task;
    if (loading->state == WAIT_AREA) {
        if (loading_frame & (BLINK_PERIOD - 1)) {
            draw_plain_text(MESSAGE_CENTER_X - loading_width[language] / 2.0F,
                            MESSAGE_Y, MESSAGE_DEPTH,
                            loading_messages[language]);
        }
        ++loading_frame;
    }
}
