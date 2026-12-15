#include "event/demo_sequence.h"

void bind_demo_textures(DemoSequence *demo, int id)
{
    TextureBinding *target, *source;
    source = demo_textures[id];
    target = demo->data->textures;

    if (!target) {
        return;
    }
    while (target->list && source->list) {
        target->list->count = source->list->count;
        target->list->textures = source->list->textures;
        ++source;
        ++target;
    }
}
