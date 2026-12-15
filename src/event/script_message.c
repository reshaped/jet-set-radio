#include "event/script.h"
#include "camera/camera_parent.h"
#include "task/factories.h"
#include "hud/message.h"
#include "game.h"

Message *script_message;

void create_script_message(void)
{
    script_message = (Message *)create_message(find_task(camera_parent_id()));
}

/* forget the message, which the US release also deletes. in JP and EU it
 * goes when the camera parent does */
void clear_script_message(void)
{
#ifdef NONMATCHING
    if (!script_message) {
        return;
    }
#endif
#if !defined(JGR_JP) && !defined(JGR_EU)
    delete_task(&script_message->task);
#endif
    script_message = 0;
}

void show_script_message(float x, float y, const char *text, int lang)
{
    if (language == lang) {
        position_message(script_message, x, y, -0.2F);
        set_message(script_message, text);
    }
}

void hide_script_message(void)
{
    hide_message(script_message);
}
