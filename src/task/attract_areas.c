/* a district's area textures load while play goes on, one area at a time.
 * a loader task runs each load */
#include "object/area_spawns.h"
#include "stages/stage_time.h"
#include "task/attract_readiness.h"
#include "task/stage.h"
#include "task/pool.h"
#include "task/transition_private.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

enum { TASK_AREA_LOADER_A = 2205, TASK_AREA_LOADER_B };
enum {
    AREA_TASK_FLAGS = TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY
};
enum { LOADER_INITIAL, LOADER_OPEN, LOADER_WAIT, LOADER_CANCEL = 4 };
/* Shibuya, Kogane and Benten, StageGroup values 0 to 2, have area textures */
enum { AREA_DISTRICTS = 3 };
/* option_buffer's address, where an area loads without a heap buffer */
#define AREA_FIXED_BUFFER 0x8cf00000

typedef struct {
    Task task;
    int state;
    Task *transition;
    int area;
    void *buffer;
    int allocation_failed;
} AreaLoader;

int area_loader_id = TASK_AREA_LOADER_A;
/* the six areas' names. nothing reads them */
char *area_labels[] = {"1", "2", "3", "4", "5", "Passage"};

TransitionStep area_script[2];
ArchiveRead **area_reads;
#ifdef NONMATCHING
static int area_read_count;
#endif
int area_status[ATTRACT_COUNT];
int area_texture_groups[ATTRACT_COUNT];
int use_heap_buffer;
int areas_active;

void area_loader_update(Task *task);
void area_loader_init(Task *task, void *arg);
void area_loader_destroy(Task *task);

#if defined(DREAMCAST) && SHINE_SCENERY
/* The loader and cache share the lower RAM arena. Only one transition can
 * own the area buffer. Retain its allocation between loads while playing. */
static void *area_spare;
static unsigned area_users;

int reserve_area_buffer(void)
{
    if (!areas_active || !use_heap_buffer || area_users) {
        return 1;
    }
    if (!area_spare) {
        area_spare = syMalloc(AREA_BUFFER_BYTES);
    }
    return area_spare != NULL;
}

static void release_spare(void)
{
    if (area_spare) {
        syFree(area_spare);
        area_spare = NULL;
    }
}

static void release_loader_buffer(void *p)
{
    --area_users;
    if (areas_active && use_heap_buffer && !area_spare) {
        area_spare = p;
    } else {
        syFree(p);
    }
}
#else
#define release_loader_buffer syFree
#endif

void use_area_heap_buffers(int use_heap)
{
#if defined(DREAMCAST) && SHINE_SCENERY
    if (!use_heap) {
        release_spare();
    }
#endif
    use_heap_buffer = use_heap;
}

/* point every read of the list at address. every TextureBatch's image moves
 * by the distance from the first read's first image to address. the
 * original never returns for a null list. the port returns for one, and for
 * a first read without batches */
void relocate_area_textures(ArchiveRead *reads, void *address)
{
    TextureBatch *batch;
    void *base;
    if (reads
#ifdef NONMATCHING
        && reads->textures.batches
#endif
    ) {
        base = reads->textures.batches->image;
        for (; reads->partition != PARTITION_COUNT; ++reads) {
            reads->destination.bytes = address;
            for (batch = reads->textures.batches; batch->refs; ++batch) {
#ifdef NONMATCHING
                batch->image =
                    (void *)((uintptr_t)address +
                             ((uintptr_t)batch->image - (uintptr_t)base));
#else
                batch->image =
                    (void *)((unsigned)address + (unsigned)batch->image -
                             (unsigned)base);
#endif
            }
        }
    } else {
#ifdef NONMATCHING
        return;
#else
        for (;;) {
        }
#endif
    }
}

void start_area_loading(int group)
{
    int commands[ATTRACT_COUNT] = {LOAD_STAGE1_AREA, LOAD_STAGE2_AREA,
                                   LOAD_STAGE3_ZONE};
    ArchiveRead **tables[ATTRACT_COUNT] = {stage1_area_loads, stage2_area_loads,
                                           stage3_zone_loads};
#ifdef NONMATCHING
    /* the read tables' lengths: Shibuya's and Kogane's four areas, and
     * Benten's two zones */
    static const int counts[ATTRACT_COUNT] = {4, 4, 2, 0, 0, 0};
#endif
    unsigned i;

    if (areas_active != 1 &&
#ifdef NONMATCHING
        group >= 0 && group < ATTRACT_COUNT &&
#endif
        commands[group]) {
        area_script[0].command = commands[group];
        area_script[0].value = 0;
        area_script[1].command = TRANSITION_END;
        area_script[1].value = 0;
        area_reads = tables[group];
#ifdef NONMATCHING
        area_read_count = counts[group];
#endif
        area_loader_id = TASK_AREA_LOADER_A;
        for (i = 0; i < ATTRACT_COUNT; ++i) {
            area_status[i] = AREA_UNLOADED;
        }
        for (i = 0; i < ATTRACT_COUNT; ++i) {
            area_texture_groups[i] = i + BATCH_AREA_1;
            release_batch_textures(area_texture_groups[i]);
        }
        areas_active = 1;
    }
}

void stop_area_loading(void)
{
    unsigned i;
    if (areas_active) {
        for (i = 0; i < ATTRACT_COUNT; ++i) {
            release_area_textures(i);
        }
#ifdef NONMATCHING
        area_read_count = 0;
#endif
        areas_active = 0;
#if defined(DREAMCAST) && SHINE_SCENERY
        release_spare();
#endif
    }
}

void load_area_textures(Task *parent, int area)
{
    AreaLoader *current;
    if (!areas_active) {
        return;
    }
#ifdef NONMATCHING
    if (area < 0 || area >= area_read_count || !area_reads ||
        !area_reads[area]) {
        return;
    }
#endif
    current = (AreaLoader *)find_task(area_loader_id);
    if (current) {
        release_area_textures(current->area);
    }
    if (area_status[area]) {
        return;
    }
    /* a list that opens with its terminator has nothing to load */
    if (area_reads &&
#ifdef NONMATCHING
        area_reads[area] &&
#endif
        area_reads[area]->partition == PARTITION_COUNT) {
        area_status[area] = AREA_READY;
        return;
    }
    area_script[0].value = area;
    area_loader_id = (unsigned short)(area_loader_id == TASK_AREA_LOADER_A
                                          ? TASK_AREA_LOADER_B
                                          : TASK_AREA_LOADER_A);
    create_task_with_arg(parent, area_loader_update, 0, area_loader_init,
                         area_loader_destroy, sizeof(AreaLoader),
                         area_loader_id,
#ifdef NONMATCHING
                         (void *)(intptr_t)area,
#else
                         (void *)area,
#endif
                         AREA_TASK_FLAGS);
}

void release_area_textures(int area)
{
    AreaLoader *current;
    if (!areas_active) {
        return;
    }
#ifdef NONMATCHING
    if (area < 0 || area >= ATTRACT_COUNT) {
        return;
    }
#endif
    current = (AreaLoader *)find_task(area_loader_id);
    if (current && current->area == area) {
        current->state = LOADER_CANCEL;
        delete_task(&current->task);
        release_batch_textures(area_texture_groups[area]);
        area_status[area] = AREA_UNLOADED;
    } else {
        release_batch_textures(area_texture_groups[area]);
        area_status[area] = AREA_UNLOADED;
    }
}

int area_texture_status(int area)
{
#ifdef NONMATCHING
    if (area < 0 || area >= ATTRACT_COUNT) {
        return AREA_UNLOADED;
    }
#endif
    return area_status[area];
}

void area_loader_init(Task *task, void *arg)
{
    AreaLoader *loader = (AreaLoader *)task;
#ifdef NONMATCHING
    loader->area = (int)(intptr_t)arg;
#else
    loader->area = (int)arg;
#endif
    loader->buffer = 0;
    loader->allocation_failed = 0;
    area_status[loader->area] = AREA_LOADING;
}

void area_loader_destroy(Task *task)
{
    if (use_heap_buffer) {
        if (((AreaLoader *)task)->buffer
#ifdef NONMATCHING
            &&
            ((AreaLoader *)task)->buffer != (void *)(uintptr_t)AREA_FIXED_BUFFER
#endif
        ) {
            release_loader_buffer(((AreaLoader *)task)->buffer);
            ((AreaLoader *)task)->buffer = 0;
        }
        restore_spray_slots();
        restore_health_slots();
        restore_graffiti_slots();
    }
}

void area_loader_update(Task *task)
{
    AreaLoader *loader = (AreaLoader *)task;
    switch (loader->state) {
    case LOADER_INITIAL:
        loader->state = LOADER_OPEN;
        /* fall through */
    case LOADER_OPEN:
        loader->transition = find_task(TASK_TRANSITION);
        if (loader->transition) {
            break;
        }
        if (use_heap_buffer) {
            if (!loader->buffer) {
#if defined(DREAMCAST) && SHINE_SCENERY
                loader->buffer =
                    area_spare ? area_spare : syMalloc(AREA_BUFFER_BYTES);
                area_spare = NULL;
                area_users += loader->buffer != NULL;
#else
                loader->buffer = syMalloc(AREA_BUFFER_BYTES);
#endif
                if (!loader->buffer) {
                    if (!loader->allocation_failed) {
                        loader->allocation_failed = 1;
                    }
                    /* deleting the pickups' slot tasks frees memory for the
                     * next update's attempt. area_loader_destroy starts the
                     * slots again */
                    release_spray_slots();
                    release_health_slots();
                    release_graffiti_slots();
                }
            }
        } else {
            loader->buffer = (void *)AREA_FIXED_BUFFER;
        }
        if (loader->buffer) {
            relocate_area_textures(area_reads[loader->area], loader->buffer);
            create_task_with_arg(task, transition_update, transition_draw,
                                 transition_init, transition_destroy,
                                 sizeof(Transition), TASK_TRANSITION,
                                 area_script, AREA_TASK_FLAGS);
            loader->state = LOADER_WAIT;
        }
        break;
    case LOADER_WAIT:
        loader->transition = find_task(TASK_TRANSITION);
        if (loader->transition) {
            break;
        }
        if (use_heap_buffer && loader->buffer
#ifdef NONMATCHING
            && loader->buffer != (void *)(uintptr_t)AREA_FIXED_BUFFER
#endif
        ) {
            release_loader_buffer(loader->buffer);
            loader->buffer = 0;
        }
        area_status[loader->area] = AREA_READY;
#ifdef NONMATCHING
        loader->state = LOADER_CANCEL;
#endif
        delete_task(task);
        break;
    case LOADER_CANCEL:
        break;
    }

    switch (loader->state) {
    case LOADER_OPEN:
    case LOADER_WAIT:
        /* in play, while the camera's area isn't ready, the loader creates
         * the loading task. that task disables the queue until no loader is
         * left */
        if (find_task(TASK_PLAY)) {
            int (*checks[])(int) = {stage1_area_status, stage2_area_status,
                                    stage3_area_status, 0};
            int group = stage_group();
            int camera_area = get_stage_area();
            if (
#ifdef NONMATCHING
                group >= 0 && group < AREA_DISTRICTS &&
#endif
                checks[group] && checks[group](camera_area) != AREA_READY &&
                !find_task(TASK_AREA_LOADING)) {
                create_loading_task(task, 0);
            }
        }
        break;
    }
}
