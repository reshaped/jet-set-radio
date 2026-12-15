#include <assert.h>
#include <string.h>
#include "hud/message.h"
#include "text/text.h"

/* the ticks a $w command waits, half a second, which message.c keeps
 * private */
#define WAIT_TICKS 15

int language;
static char drawn[MESSAGE_CAPACITY];

char *__strcpy(char *dest, const char *src)
{
    return strcpy(dest, src);
}

void njMemCopy(void *dest, const void *src, int size)
{
    memcpy(dest, src, size);
}

void draw_plain_text(int x, int y, float z, const char *text)
{
    assert(x == 40 && y == 81 && z == -3.0F);
    strcpy(drawn, text);
}

int main(void)
{
    Message msg;
    int i;
    memset(&msg, 0xa5, sizeof(msg));
    init_message(&msg);
    assert(msg.text[0] == 0xa5 && msg.text[MESSAGE_CAPACITY - 1] == 0xa5);
    assert(msg.state == MESSAGE_INITIAL && msg.visible == 0 && msg.timer == 0);
    update_message(&msg);
    assert(msg.state == MESSAGE_HIDDEN);

    /* with language 0, Japanese, the first update and every third after it
     * reveal a glyph. msg.visible counts bytes. the first glyph takes two */
    set_message(&msg, "\x82\xa0!");
    update_message(&msg);
    assert(msg.visible == 2);
    update_message(&msg);
    update_message(&msg);
    assert(msg.visible == 2);
    update_message(&msg);
    assert(msg.visible == 3);
    update_message(&msg);
    assert(msg.state == MESSAGE_COMPLETE);

    /* with language 1, English, every update reveals a glyph and the commands
     * before it. $w waits and deletes itself, and $f deletes the text before
     * it */
    language = 1;
    position_message(&msg, 40, 81, -3.0F);
    set_message(&msg, "$c123$n$mA$wB$fCD");
    update_message(&msg);
    draw_message(&msg);
    assert(strcmp(drawn, "$c123$n$mA") == 0);
    update_message(&msg);
    assert(msg.state == MESSAGE_WAITING && msg.wait == WAIT_TICKS);
    assert(strcmp((char *)msg.text, "$c123$n$mAB$fCD") == 0);
    for (i = 0; i < WAIT_TICKS; ++i) {
        update_message(&msg);
    }
    assert(msg.state == MESSAGE_REVEALING && msg.visible == 10);
    update_message(&msg);
    assert(msg.visible == 11);
    update_message(&msg);
    assert(msg.visible == 0 && msg.length == 2);
    assert(strcmp((char *)msg.text, "CD") == 0);
    update_message(&msg);
    draw_message(&msg);
    assert(strcmp(drawn, "C") == 0);
    hide_message(&msg);
    assert(msg.state == MESSAGE_HIDDEN && msg.visible == 0);
    return 0;
}
