#include "timing.h"
#include "runtime.h"
#include "ninja_memory.h"
#include "hud/message.h"
#include "task/factories.h"
#include "game.h"
#include "text/text.h"
#include "text/glyphs.h"
#ifdef NONMATCHING
#include <string.h>
#else
unsigned strlen(const char *text);
void *memset(void *dest, int value, unsigned size);
#endif

enum {
    TASK_MESSAGE_FIRST = 557,
    TASK_MESSAGE_LAST = 561,
    MESSAGE_TASK_FLAGS = TASK_WHEN_BUSY,
    MESSAGE_WAIT_TICKS = GAME_TICKS_PER_SECOND / 2,
    MESSAGE_REVEAL_PERIOD = 3
};

/* nothing reads a message's width or height */
#define MESSAGE_Z (-3.0F)
#define MESSAGE_WIDTH 312
#define MESSAGE_HEIGHT 96

#ifdef NONMATCHING
static void update_message_cb(Task *task)
{
    update_message((Message *)task);
}
static void draw_message_cb(Task *task)
{
    draw_message((Message *)task);
}
static void init_message_cb(Task *task)
{
    init_message((Message *)task);
}
static void destroy_message_cb(Task *task)
{
    destroy_message((Message *)task);
}
#endif

Task *create_message(Task *parent)
{
    int id = find_free_task_id(TASK_MESSAGE_FIRST, TASK_MESSAGE_LAST);
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
    return create_task(parent, update_message_cb, draw_message_cb,
                       init_message_cb, destroy_message_cb, sizeof(Message), id,
                       MESSAGE_TASK_FLAGS);
#else
    return create_task(parent, (TaskCallback)update_message,
                       (TaskCallback)draw_message, (TaskCallback)init_message,
                       (TaskCallback)destroy_message, sizeof(Message), id,
                       MESSAGE_TASK_FLAGS);
#endif
}

void position_message(Message *msg, float x, float y, float z)
{
    msg->x = x;
    msg->y = y;
    msg->z = z;
}

void set_message(Message *msg, const char *text)
{
#ifdef NONMATCHING
    size_t len;
    if (!msg || !text) {
        return;
    }
    len = strlen(text);
    if (len > MESSAGE_MAX_LENGTH) {
        len = MESSAGE_MAX_LENGTH;
    }
    memcpy(msg->text, text, len);
    msg->text[len] = 0;
    msg->length = (int)len;
    msg->visible = 0;
    msg->state = MESSAGE_REVEALING;
#else
    __strcpy((char *)msg->text, text);
    msg->length = strlen(text);
    msg->visible = 0;
    msg->state = MESSAGE_REVEALING;
#endif
}

void hide_message(Message *msg)
{
    msg->visible = 0;
    msg->state = MESSAGE_HIDDEN;
}

void init_message(Message *msg)
{
    msg->state = MESSAGE_INITIAL;
    msg->visible = 0;
    msg->timer = 0;
    msg->y = 0;
    msg->x = 0;
#ifdef NONMATCHING
    memset(msg->text, 0, sizeof(msg->text));
    msg->length = 0;
#else
    /* @bug the value and the size are swapped, so memset writes no byte.
     * text is zero anyway, as create_task allocates it */
    memset(msg->text, MESSAGE_CAPACITY, (0));
#endif
    msg->z = MESSAGE_Z;
    msg->width = MESSAGE_WIDTH;
    msg->height = MESSAGE_HEIGHT;
    msg->wait = MESSAGE_WAIT_TICKS;
    msg->elapsed = 0;
}

void update_message(Message *msg)
{
    switch (msg->state) {
    case MESSAGE_INITIAL:
        msg->state = MESSAGE_HIDDEN;
        break;
    case MESSAGE_HIDDEN:
        break;
    case MESSAGE_REVEALING:
#ifdef NONMATCHING
        if (msg->visible < msg->length) {
#else
        if (msg->visible != msg->length) {
#endif
            if (!language) {
                if (msg->timer++ % MESSAGE_REVEAL_PERIOD == 0) {
                    advance_message(msg);
                }
            } else {
                msg->timer++;
                advance_message(msg);
            }
        } else {
            msg->state = MESSAGE_COMPLETE;
        }
        break;
    case MESSAGE_COMPLETE:
        break;
    case MESSAGE_WAITING:
        msg->elapsed++;
        if (msg->elapsed >= msg->wait) {
            msg->elapsed = 0;
            msg->state = MESSAGE_REVEALING;
        }
        break;
    case MESSAGE_INACTIVE:
        break;
    }
}

void draw_message(Message *msg)
{
    char buffer[MESSAGE_CAPACITY];
    switch (msg->state) {
    case MESSAGE_REVEALING:
    case MESSAGE_COMPLETE:
    case MESSAGE_WAITING:
        if (msg->visible > 0) {
#ifdef NONMATCHING
            int count = msg->visible;
            if (count > msg->length) {
                count = msg->length;
            }
            if (count > MESSAGE_MAX_LENGTH) {
                count = MESSAGE_MAX_LENGTH;
            }
            memcpy(buffer, msg->text, (size_t)count);
            buffer[count] = 0;
#else
            njMemCopy(buffer, msg->text, msg->visible);
            buffer[msg->visible] = 0;
#endif
            draw_plain_text(msg->x, msg->y, msg->z, buffer);
        }
        break;
    }
}

void destroy_message(Message *msg)
{
}

void advance_message(Message *msg)
{
#ifdef NONMATCHING
    while (msg->visible >= 0 && msg->visible < msg->length) {
        int remaining = msg->length - msg->visible;
        unsigned char lead = msg->text[msg->visible];
        if (lead < TEXT_LEAD_MIN) {
            if (lead == '$') {
                if (remaining < TEXT_ESCAPE_BYTES) {
                    msg->text[msg->visible] = 0;
                    msg->length = msg->visible;
                    return;
                }
                switch (msg->text[msg->visible + 1]) {
                case 'c':
                    if (remaining < TEXT_COLOR_ESCAPE_BYTES) {
                        msg->text[msg->visible] = 0;
                        msg->length = msg->visible;
                        return;
                    }
                    msg->visible += TEXT_COLOR_ESCAPE_BYTES;
                    continue;
                case 'n':
                case 'm':
                    msg->visible += TEXT_ESCAPE_BYTES;
                    continue;
                case 'w': {
                    int tail = msg->length - (msg->visible + TEXT_ESCAPE_BYTES);
                    memmove(&msg->text[msg->visible],
                            &msg->text[msg->visible + TEXT_ESCAPE_BYTES],
                            (size_t)tail + 1U);
                    msg->length -= TEXT_ESCAPE_BYTES;
                    msg->wait = MESSAGE_WAIT_TICKS;
                    msg->elapsed = 0;
                    msg->state = MESSAGE_WAITING;
                    return;
                }
                case 'q':
                    msg->state = MESSAGE_WAITING;
                    return;
                case 'f': {
                    int tail = msg->length - (msg->visible + TEXT_ESCAPE_BYTES);
                    memmove(msg->text,
                            &msg->text[msg->visible + TEXT_ESCAPE_BYTES],
                            (size_t)tail + 1U);
                    msg->visible = 0;
                    msg->length = tail;
                    return;
                }
                default:
                    msg->visible += TEXT_ESCAPE_BYTES;
                    return;
                }
            } else {
                msg->visible++;
                return;
            }
        } else {
            if (remaining < 2) {
                msg->text[msg->visible] = 0;
                msg->length = msg->visible;
            } else {
                msg->visible += 2;
            }
            return;
        }
    }
#else
    char buffer[MESSAGE_CAPACITY];
    if (msg->text[msg->visible] < TEXT_LEAD_MIN) {
        if (msg->text[msg->visible] == '$') {
            switch (msg->text[msg->visible + 1]) {
            case 'c':
                msg->visible += TEXT_COLOR_ESCAPE_BYTES;
                advance_message(msg);
                break;
            case 'n':
                msg->visible += TEXT_ESCAPE_BYTES;
                advance_message(msg);
                break;
            case 'm':
                msg->visible += TEXT_ESCAPE_BYTES;
                advance_message(msg);
                break;
            case 'w':
                __strcpy(buffer,
                         (char *)&msg->text[msg->visible + TEXT_ESCAPE_BYTES]);
                __strcpy((char *)&msg->text[msg->visible], buffer);
                msg->length = strlen((char *)msg->text);
                msg->wait = MESSAGE_WAIT_TICKS;
                msg->elapsed = 0;
                msg->state = MESSAGE_WAITING;
                break;
            case 'q':
                msg->state = MESSAGE_WAITING;
                break;
            case 'f':
                __strcpy(buffer,
                         (char *)&msg->text[msg->visible + TEXT_ESCAPE_BYTES]);
                __strcpy((char *)msg->text, buffer);
                msg->visible = 0;
                msg->length = strlen((char *)msg->text);
                break;
            }
        } else {
            msg->visible++;
        }
    } else {
        msg->visible += 2;
    }
#endif
}
