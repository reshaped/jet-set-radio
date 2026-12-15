#include <assert.h>
#include <string.h>
#include "archives/archives.h"
#include "task/transition_private.h"

int display_enabled = 1;
static int loading, processed, stop_after, released_lists, released_by_number;
static Task screen;
struct adxf_obj {
    int closed;
};
static ArchiveFile file_handle;
static TextureList textures[3], *current;

void njMemCopy(void *dst, const void *src, int length)
{
    memcpy(dst, src, length);
}

void setup_transition(Transition *task)
{
    assert(task->script == task->steps);
    assert(task->script[task->index].command == LOAD_MISSION_DATA);
}

Task *find_task(int id)
{
    assert(id == TASK_LOADING);
    return loading ? &screen : 0;
}

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

void process_transition(Transition *task)
{
    if (++processed == stop_after) {
        delete_task(&task->task);
    }
}

void ADXF_Close(ArchiveFile *file)
{
    assert(file == &file_handle);
    ++file->closed;
}

int njReleaseTexture(TextureList *list)
{
    released_lists |= 1 << (list - textures);
    return 0;
}

int njSetTexture(TextureList *list)
{
    current = list;
    return 0;
}

int njReleaseTextureNum(unsigned index)
{
    assert(current == textures + released_by_number);
    assert(index == 5 + released_by_number);
    ++released_by_number;
    return 0;
}

static void test_script(void)
{
    TransitionStep script[] = {
        {LOAD_MISSION_DATA, 5}, {LOAD_ENEMY, 4}, {TRANSITION_END, 0}};
    Transition first = {0}, next = {0}, empty = {0};
    transition_init(&empty.task, script + 2);
    assert(empty.task.flags & TASK_DELETE);
    transition_init(&first.task, script);
    assert(first.index == 1 && !memcmp(first.script, script, sizeof(script)));
    assert(first.slot && first.state == TRANSITION_OPEN);
    first.slot->handle = &file_handle;
    transition_init(&next.task, script);
    assert(!next.slot && next.state == TRANSITION_ACQUIRE);
    transition_destroy(&next.task);
    assert(!file_handle.closed);
    assert(!acquire_transition(&next));

    transition_update(&first.task);
    assert(processed == 1);
    display_enabled = 0;
    transition_update(&first.task);
    assert(processed == 21);
    display_enabled = loading = 1;
    stop_after = 26;
    transition_update(&first.task);
    assert(processed == 26 && (first.task.flags & TASK_DELETE));
    transition_destroy(&first.task);
    assert(!first.slot && first.state == TRANSITION_DELETE &&
           file_handle.closed == 1);
    transition_destroy(&first.task);
    assert(file_handle.closed == 1 && acquire_transition(&next));
    next.slot->handle = &file_handle;
    transition_destroy(&next.task);
    assert(file_handle.closed == 2);
}

static void test_cleanup(void)
{
    TextureBinding a[] = {{textures, 0}, {0, 0}};
    TextureBinding b[] = {{textures + 1, 0}, {textures + 2, 0}, {0, 0}};
    TextureRef refs[] = {{textures, 5}, {textures + 1, 6}, {0, 0}};
    TextureBatch batches[] = {{refs, 0}, {0, 0}};
    add_list_slot(a, TEXTURE_RIVAL);
    add_list_slot(b, TEXTURE_MENU);
    release_list_textures(TEXTURE_RELEASE_ENEMIES);
    assert(released_lists == 6 && list_slots[0].active &&
           !list_slots[1].active);
    released_lists = 0;
    release_list_textures(TEXTURE_RELEASE_ALL);
    assert(released_lists == 1 && !list_slots[0].active);
    add_batch_slot(batches, BATCH_AREA_2);
    add_batch_slot(batches, BATCH_AREA_1);
    release_batch_textures(BATCH_AREA_2);
    assert(released_by_number == 2 && !batch_slots[0].active &&
           batch_slots[1].active);
    released_by_number = 0;
    release_batch_textures(BATCH_RELEASE_ALL);
    assert(released_by_number == 2 && !batch_slots[1].active);
}

int main(void)
{
    test_script();
    test_cleanup();
    return 0;
}
