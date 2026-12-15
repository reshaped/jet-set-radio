#include "task/factories.h"
#include "event/demo_caption.h"
#include "hud/message.h"
#include "text/text.h"

#define SCREEN_WIDTH 640.0F
#define MESSAGE_DEPTH -0.2F
#define CENTERED_MESSAGE_Y 400
#define CENTERED_MESSAGE_DEPTH -0.19F

Message *demo_message;

void show_demo_message(float x, float y, char *text)
{
    if (!demo_message) {
        demo_message = (Message *)create_message(find_task(TASK_DEMO_SEQUENCE));
    }
    position_message(demo_message, x, y, MESSAGE_DEPTH);
    set_message(demo_message, text);
}

void center_demo_message(char *text)
{
    int x, y;
    if (!demo_message) {
        demo_message = (Message *)create_message(find_task(TASK_DEMO_SEQUENCE));
    }
    x = (SCREEN_WIDTH - plain_full_width(text)) / 2.0F;
    y = CENTERED_MESSAGE_Y;
    position_message(demo_message, x, y, CENTERED_MESSAGE_DEPTH);
    set_message(demo_message, text);
}

void clear_demo_message(void)
{
    if (demo_message) {
        delete_task(&demo_message->task);
        demo_message = 0;
    }
}
