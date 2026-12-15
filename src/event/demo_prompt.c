#pragma opt_common_subs off
#include "task/transition.h"
#include "event/demo_sequence.h"
#include "game.h"
#include "text/text.h"

void draw_demo_sequence(DemoSequence *demo)
{
    switch (demo->state) {
    case DEMO_SAVE_PROMPT:
        draw_text(PROMPT_LEFT, PROMPT_QUESTION_Y, PROMPT_DEPTH,
                  (*save_text[0])[language], PROMPT_WHITE);
        if (demo->selected) {
            draw_text(PROMPT_LEFT, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[1])[language], PROMPT_WHITE);
            draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[2])[language], PROMPT_GRAY);
        } else {
            int yes_y = PROMPT_ANSWER_Y;
            draw_text(PROMPT_LEFT, yes_y, PROMPT_DEPTH,
                      (*save_text[1])[language], PROMPT_GRAY);
            draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[2])[language], PROMPT_WHITE);
        }
        break;
    }
}

#pragma opt_common_subs reset
void destroy_demo_sequence(DemoSequence *demo)
{
    set_queued_demo(-1);
    set_ended_demo(demo->id);
}

void prepare_demo_captures(DemoSequence *demo)
{
    DemoGroup **groups;
    DemoItem **items;
    int mask = 0;
    DemoGroup *group;
    DemoItem *item;

    groups = demo->data->groups;
    if (groups && (group = *groups)) {
        do {
            items = group->items;
            if (items && (item = *items)) {
                do {
                    if (item->flags & DEMO_ITEM_CAPTURE_C) {
                        mask |= TEXTURE_C;
                    }
                    if (item->flags & DEMO_ITEM_CAPTURE_B) {
                        mask |= TEXTURE_B;
                    }
                    if (item->flags & DEMO_ITEM_CAPTURE_A) {
                        mask |= TEXTURE_A;
                    }
                    ++items;
                    item = *items;
                } while (item);
            }
            ++groups;
            group = *groups;
        } while (group);
    }
    prepare_transition(mask);
    demo->mask = mask;
}
