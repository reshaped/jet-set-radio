#include "event/demo_sequence.h"

void draw_demo_items(DemoItem **items, DemoLights *lights, float frame)
{
    DemoItem *item = *items;
    if (item) {
        while (item) {
            draw_demo_item(item, lights, frame);
            ++items;
            item = *items;
        }
    }
}

int demo_items_done(float frame, DemoItem **items)
{
    DemoItem *item = *items;
    if (item) {
        while (item) {
            if (!demo_item_done(frame, item)) {
                return 0;
            }
            ++items;
            item = *items;
        }
        return 1;
    }
    /* in the original, an empty list falls off the end with no return
     * value. DemoGroup.items rules that out */
#ifdef NONMATCHING
    return 1;
#endif
}
