#include "event/demo_sequence.h"
#include "task/scene.h"

#define AFTER_TITLE_DEMO_ID 29

/* queue the next demo's load and request the scene after it. it returns
 * 1 once it queues a demo, and 0 when there is none. after the title the
 * stage follows. after any other scene choose_demo picks the demo, and the
 * garage follows even with no demo. group and mask go unread */
int prepare_demo(int group, int mask)
{
    int id;
    if (previous_scene() == SCENE_TITLE) {
        request_scene(SCENE_STAGE);
        id = AFTER_TITLE_DEMO_ID;
    } else {
        request_scene(SCENE_GARAGE);
        id = choose_demo();
    }
    if (id != -1) {
        play_next_demo(id);
        return 1;
    }
    return 0;
}

int demo_playing(void)
{
    return find_task(TASK_DEMO_SEQUENCE) != 0;
}

int find_free_demo_task_id(void)
{
    return find_free_task_id(TASK_DEMO_FIRST, TASK_DEMO_LAST);
}
