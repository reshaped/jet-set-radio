#include "task/transition_private.h"
#include "archives/adxf.h"
#include "draw/texture_buffer.h"
#include "archives/archives.h"

int njReleaseTextureNum(unsigned number);

ArchiveSlot list_slots[ARCHIVE_SLOTS];
ArchiveSlot batch_slots[ARCHIVE_SLOTS];
TransitionSlot transition_slot;

void transition_draw(Task *task)
{
}

/* SLOT_FIELD(slots, SLOT_OFFSET(i), name, type) is slots[i].name. it adds
 * i slots in bytes to the address of slots[0].name, as the original does.
 * an ArchiveSlot is 12 bytes on the SH-4. there SLOT_OFFSET spells i * 12 as
 * the original's shift and adds */
#define SLOT_OFFSET(i)                                                         \
    (sizeof(ArchiveSlot) == 12 ? (((i) << 1) + (unsigned)(i)) * 4              \
                               : (i) * sizeof(ArchiveSlot))
#define SLOT_FIELD(slots, offset, name, type)                                  \
    (*(type *)((char *)&(slots)[0].name + (offset)))

void add_list_slot(TextureBinding *list, unsigned group)
{
    unsigned i;
    for (i = 0; i < ARCHIVE_SLOTS; ++i) {
        if (!list_slots[i].active) {
#ifdef NONMATCHING
            list_slots[i].group = group;
            list_slots[i].textures.bindings = list;
            list_slots[i].active = 1;
#else
            unsigned offset = SLOT_OFFSET(i);
            SLOT_FIELD(list_slots, offset, group, unsigned) = group;
            SLOT_FIELD(list_slots, offset, textures.bindings,
                       TextureBinding *) = list;
            SLOT_FIELD(list_slots, offset, active, int) = 1;
#endif
            return;
        }
    }
    for (;;) {
    }
}

void release_list_textures(int group)
{
    ArchiveSlot *slot;
    unsigned i;
    TextureBinding *p;
    for (i = 0; i < ARCHIVE_SLOTS; ++i) {
        slot = &list_slots[i];
        if (slot->active &&
            (slot->group == group || group == TEXTURE_RELEASE_ALL ||
             (group == TEXTURE_RELEASE_ENEMIES &&
              slot->group >= TEXTURE_MENU))) {
            for (p = slot->textures.bindings; p->list; ++p) {
                njReleaseTexture(p->list);
            }
            slot->active = 0;
        }
    }
}

void add_batch_slot(TextureBatch *list, unsigned group)
{
    unsigned i;
    for (i = 0; i < ARCHIVE_SLOTS; ++i) {
        if (!batch_slots[i].active) {
#ifdef NONMATCHING
            batch_slots[i].group = group;
            batch_slots[i].textures.batches = list;
            batch_slots[i].active = 1;
#else
            unsigned offset = SLOT_OFFSET(i);
            SLOT_FIELD(batch_slots, offset, group, unsigned) = group;
            SLOT_FIELD(batch_slots, offset, textures.batches, TextureBatch *) =
                list;
            SLOT_FIELD(batch_slots, offset, active, int) = 1;
#endif
            return;
        }
    }
    for (;;) {
    }
}

void release_batch_textures(int group)
{
    ArchiveSlot *slot;
    TextureBatch *p;
    unsigned i;
    TextureRef *ref;
    for (i = 0; i < ARCHIVE_SLOTS; ++i) {
        slot = &batch_slots[i];
        if (slot->active &&
            (slot->group == group || group == BATCH_RELEASE_ALL)) {
            for (p = slot->textures.batches; p->refs; ++p) {
                for (ref = p->refs; ref->list; ++ref) {
                    njSetTexture(ref->list);
                    njReleaseTextureNum(ref->number);
                }
            }
            slot->active = 0;
        }
    }
}

int acquire_transition(Transition *task)
{
#ifdef NONMATCHING
    if (transition_slot.active && task->slot == &transition_slot) {
        return 1;
    }
#endif
    if (!transition_slot.active && !task->slot) {
        task->slot = &transition_slot;
        task->state = TRANSITION_OPEN;
#ifdef NONMATCHING
        transition_slot.retries = 0;
#endif
        transition_slot.active = 1;
        return 1;
    } else {
        task->slot = 0;
        task->state = TRANSITION_ACQUIRE;
        return 0;
    }
}

#ifdef NONMATCHING
void close_transition_member(TransitionSlot *slot)
{
    if (slot->handle) {
        ADXF_Close(slot->handle);
        slot->handle = 0;
    }
}
#endif

void release_transition(Transition *task)
{
    if (transition_slot.active && task->slot) {
#ifdef NONMATCHING
        close_transition_member(task->slot);
#else
        ADXF_Close(task->slot->handle);
#endif
        task->slot = 0;
        task->state = TRANSITION_DELETE;
        transition_slot.active = 0;
    }
}
