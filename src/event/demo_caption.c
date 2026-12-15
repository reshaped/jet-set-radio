#include "timing.h"
#include "event/demo_caption.h"
#include "ninja_memory.h"
#include "event/demo_sequence.h"
#include "draw/matrix.h"
#include "game.h"
#include "text/text.h"
#include "sound/stream.h"

typedef struct {
    Task task;
    int state;
    float x, y, depth;
    char text[256];
    float remaining, duration;
    union {
        struct {
            unsigned char blue, green, red, alpha;
        } channels;
        unsigned value;
    } color;
} DemoCaption;

DemoCaption *create_caption(void);
void init_caption(DemoCaption *caption);
void update_caption(DemoCaption *caption);
void draw_caption(DemoCaption *caption);
void destroy_caption(DemoCaption *caption);

#define SCREEN_WIDTH 640.0F
#define CAPTION_Y 394
#define LINE_SPACING 24.0F
#define CAPTION_DEPTH -0.19F
#define FADE_SECONDS 0.25F

void show_centered_caption(char *text, int frames, int lang)
{
    DemoCaption *caption;
    if (language != lang) {
        return;
    }
    caption = create_caption();
    if (caption) {
        caption->x = (SCREEN_WIDTH - line_width(text)) / 2.0F;
        caption->y = CAPTION_Y;
        caption->depth = CAPTION_DEPTH;
        njMemCopy(caption->text, text, 255);
        caption->remaining = frames;
        caption->duration = frames;
        caption->state = CAPTION_VISIBLE;
    }
}

void show_caption(float x, float y, char *text, int frames, int lang)
{
    DemoCaption *caption;
    if (language != lang) {
        return;
    }
    caption = create_caption();
    if (caption) {
        caption->x = x;
        caption->y = y;
        caption->depth = CAPTION_DEPTH;
        njMemCopy(caption->text, text, 255);
        caption->remaining = frames;
        caption->duration = frames;
        caption->state = CAPTION_VISIBLE;
    }
}

#define CAPTION_LANGUAGE(name, lang)                                           \
    void name(float x, float y, char *text, int frames)                        \
    {                                                                          \
        show_caption(x, y, text, frames, lang);                                \
    }

CAPTION_LANGUAGE(show_japanese_caption, LANGUAGE_JAPANESE)
CAPTION_LANGUAGE(show_english_caption, LANGUAGE_ENGLISH)
CAPTION_LANGUAGE(show_german_caption, LANGUAGE_GERMAN)
CAPTION_LANGUAGE(show_french_caption, LANGUAGE_FRENCH)
CAPTION_LANGUAGE(show_spanish_caption, LANGUAGE_SPANISH)
CAPTION_LANGUAGE(show_italian_caption, LANGUAGE_ITALIAN)

DemoCaption *create_caption(void)
{
    Task *parent = find_task(TASK_DEMO_SEQUENCE);
    int id = find_free_demo_task_id();
    if (id < 0) {
        return 0;
    }
    return (DemoCaption *)create_task(
        parent, (TaskCallback)update_caption, (TaskCallback)draw_caption,
        (TaskCallback)init_caption, (TaskCallback)destroy_caption,
        sizeof(DemoCaption), id, 0);
}

void init_caption(DemoCaption *caption)
{
    int i;
    caption->state = CAPTION_INIT;
    for (i = 0; i < 255L; ++i) {
        caption->text[i] = 0;
    }
    caption->x = 0;
    caption->y = 0;
    caption->depth = 0;
    caption->remaining = 0;
    caption->duration = 0;
    caption->color.value = 0xffffffff;
}

#pragma opt_common_subs off
void update_caption(DemoCaption *caption)
{
    const float fade = GAME_TICKS_PER_SECOND * FADE_SECONDS;
    switch (caption->state) {
    case CAPTION_INIT:
        caption->state = CAPTION_WAIT;
        break;
    case CAPTION_WAIT:
        break;
    case CAPTION_VISIBLE:
        if (caption->remaining > caption->duration + -fade) {
            caption->color.channels.alpha =
                (caption->duration - caption->remaining) / fade * 255;
        } else if (caption->remaining < fade) {
            caption->color.channels.alpha = caption->remaining / fade * 255;
        } else {
            caption->color.channels.alpha = 255;
        }
        caption->remaining -= MOTION_STEP;
        if (caption->remaining <= 0) {
            caption->state = CAPTION_DELETE;
        }
        break;
    case 3:
    case 4:
    case 5:
        break;
    case CAPTION_DELETE:
        delete_task(&caption->task);
        break;
    }
    caption->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(caption->task.matrix));
}

void draw_caption(DemoCaption *caption)
{
    char line[256];
    char *cursor = caption->text;
    int y = CAPTION_Y;
    int x;
    char c;
    int i = 0;
    line[i] = *cursor;
    while ((c = *cursor)) {
        if (c == '$' && cursor[1] == 'n') {
            line[i] = 0;
            x = (int)((SCREEN_WIDTH - line_width(line)) / 2.0F);
            draw_text(x, y, caption->depth, line, caption->color.value);
            y += LINE_SPACING;
            cursor += 2;
            i = 0;
            line[0] = *cursor;
        } else {
            ++cursor;
            ++i;
            line[i] = *cursor;
        }
    }
    if (!line[i]) {
        x = (int)((SCREEN_WIDTH - line_width(line)) / 2.0F);
        draw_text(x, y, caption->depth, line, caption->color.value);
    }
}

void destroy_caption(DemoCaption *caption)
{
}

Task *get_demo_sequence(int track)
{
    return find_task(TASK_DEMO_SEQUENCE);
}

void play_caption_track(int track)
{
    select_fixed_stream_track(track);
}
