#ifndef JGR_MESSAGE_H
#define JGR_MESSAGE_H

#include "task/task.h"

enum {
    MESSAGE_INITIAL = 0,
    MESSAGE_HIDDEN = 1,
    MESSAGE_REVEALING = 2,
    MESSAGE_COMPLETE = 3,
    MESSAGE_WAITING = 4,
    MESSAGE_INACTIVE = 5,
    MESSAGE_CAPACITY = 512,
    MESSAGE_MAX_LENGTH = 511
};

/* the message shows the first visible bytes of text. a reveal step moves
 * visible past the next glyph, which takes one byte or two. the $c, $n and
 * $m commands before the glyph go with it */
typedef struct {
    Task task;
    int state, visible;
    unsigned char text[MESSAGE_CAPACITY];
    int length, timer;
    float x, y, z;
    int width, height, wait, elapsed;
} Message;

/* take one reveal step. $w is cut from text, and the reveal waits
 * GAME_TICKS_PER_SECOND / 2 ticks. $q stops the reveal there until the next
 * set_message. $f cuts text up to and including itself, and the reveal
 * starts over. the original's reveal stops at any other $ command too, and
 * the port skips it */
void advance_message(Message *msg);
void position_message(Message *msg, float x, float y, float z);
/* reveal text from its start, a step each tick, or each third tick in
 * Japanese. text must be at most MESSAGE_MAX_LENGTH bytes. the original
 * copies it whole, and the port cuts it there */
void set_message(Message *msg, const char *text);
/* hide the text until the next set_message */
void hide_message(Message *msg);
void init_message(Message *msg);
void update_message(Message *msg);
void draw_message(Message *msg);
void destroy_message(Message *msg);

#endif
