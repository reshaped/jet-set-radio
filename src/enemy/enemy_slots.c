#include "archives/buffers.h"
#include "enemy/enemy_loader.h"

/* list[off / sizeof(EnemySlot *)], spelled as a byte offset. cursor and index
 * below are i * sizeof(EnemySlot *) */
#define ORDERED_SLOT(list, off) (*(EnemySlot **)((off) + (unsigned long)(list)))

#pragma opt_strength_reduction off
#pragma opt_propagation off
int assign_enemy_slot(EnemyLoader *loader)
{
    unsigned i, cursor;
    TextureBinding *textures;
    void **images;
    unsigned j;

#ifdef NONMATCHING
    if (loader->type >= ENEMY_BANK_COUNT || !enemy_loads[loader->type]) {
        return 0;
    }
#endif
    i = 0;
    cursor = i;
    do {
#ifdef NONMATCHING
        EnemySlot *slot = enemy_slot_order[i];
        if (!slot || slot->index >= ENEMY_RESIDENT_SLOTS ||
            (slot->state == ENEMY_SLOT_UNUSED &&
             slot->type >= ENEMY_BANK_COUNT)) {
            continue;
        }
        if (!slot->state || slot->state == ENEMY_SLOT_UNUSED) {
#else
        if (!ORDERED_SLOT(enemy_slot_order, cursor)->state ||
            ORDERED_SLOT(enemy_slot_order, cursor)->state ==
                ENEMY_SLOT_UNUSED) {
#endif
            if (enemy_slot_order[i]->state == ENEMY_SLOT_UNUSED) {
                enemy_banks[enemy_slot_order[i]->type]->state = ENEMY_UNLOADED;
                release_list_textures((enemy_slot_order[i]->index & 0xff) +
                                      ENEMY_TEXTURE_GROUP);
            }
            enemy_slot_order[i]->type = loader->type;
            loader->slot = enemy_slot_order[i]->index & 0xff;
            if (loader->type < ENEMY_BANK_COUNT) {
                textures = enemy_loads[loader->type]->textures.bindings;
#ifdef NONMATCHING
                if ((unsigned)enemy_banks[loader->type]->slot >=
                    ENEMY_RESIDENT_SLOTS) {
#else
                if (enemy_banks[loader->type]->slot < 0) {
#endif
                    loader->old_offset = 0;
                } else {
                    loader->old_offset =
                        enemy_slots[enemy_banks[loader->type]->slot].offset;
                }
                loader->offset = enemy_slots[loader->slot].offset;

                for (; textures->list; textures++) {
                    images = textures->images;
                    for (j = 0; j < textures->list->count; j++, images++) {
                        *images = (unsigned char *)*images + loader->offset;
                    }
                }
                loader->images_adjusted = 1;
                {
                    unsigned char *buffer = enemy_buffer;
                    EnemySlot **slots = enemy_slot_order;
                    unsigned index = i * (unsigned)sizeof(*slots);

                    enemy_loads[loader->type][0].destination.bytes =
                        buffer + ORDERED_SLOT(slots, index)->offset;
                    enemy_loads[loader->type][0].group =
                        (enemy_slot_order[i]->index & 0xff) +
                        ENEMY_TEXTURE_GROUP;
                    enemy_loads[loader->type][1].destination.bytes =
                        enemy_buffer + enemy_slot_order[i]->offset;
                }
            }
            touch_enemy_slot(enemy_slot_order[i]->index & 0xff);
            return 1;
        }
        cursor += sizeof(EnemySlot *);
    } while (++i < ENEMY_RESIDENT_SLOTS);
    return 0;
}
