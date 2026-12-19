#ifndef JGR_ATTRACT_READINESS_H
#define JGR_ATTRACT_READINESS_H

#include "task/task.h"

/* a district's areas, 0 through 5. area 5 is the passage */
enum { ATTRACT_COUNT = 6, ATTRACT_PASSAGE = 5 };
/* The heap buffer used while loading one area's textures. */
enum { AREA_BUFFER_BYTES = 0x40000 };
/* the states of an area's textures */
enum { AREA_UNLOADED = 0, AREA_LOADING = 1, AREA_READY = 2 };

/* start area loading for a district, with every area unloaded. group is a
 * StageGroup. the original indexes tables of ATTRACT_COUNT entries by it,
 * unchecked. only Shibuya, Kogane and Benten have area textures. the call
 * does nothing for any other group, or while area loading is on */
void start_area_loading(int group);
/* with use_heap nonzero, each area loads through a heap buffer of its own.
 * with 0, it loads through option_buffer. a loader frees its heap buffer as
 * it ends only while use_heap is set. so keep use_heap as it is while a
 * loader exists */
void use_area_heap_buffers(int use_heap);
#if SHINE_SCENERY && (defined(DREAMCAST) || defined(SHINE_WORLD_TEST))
int reserve_area_buffer(void);
#endif
/* release every area and turn area loading off */
void stop_area_loading(void);

/* the ID of the latest loader task, one of two. a canceled loader keeps its
 * ID until update_tasks unlinks it, later this tick or in the next. until
 * then find_task still returns it */
extern int area_loader_id;
/* load an area's textures with a loader task created under parent. a load
 * already running is canceled first, whichever area it is for. an area that
 * is ready stays as it is. one with an empty read list is ready at once. the
 * call does nothing while area loading is off.
 *
 * area indexes the district's read table, unchecked in the original. Shibuya
 * and Kogane have areas 0 to 3 there, and Benten zones 0 and 1.
 *
 * the new loader takes the ID the latest loader doesn't hold. if a canceled
 * loader still holds that ID, register_task never returns. a call that
 * cancels a load and starts another leaves such a loader. a later call that
 * starts a loader before update_tasks unlinks the canceled one then never
 * returns */
void load_area_textures(Task *parent, int area);
/* cancel the area's load if it is running, release its textures and leave it
 * unloaded. the call does nothing while area loading is off */
void release_area_textures(int area);
/* the state of an area's textures: AREA_UNLOADED, AREA_LOADING or
 * AREA_READY. area must be below ATTRACT_COUNT, here and in
 * release_area_textures */
int area_texture_status(int area);

/* the state one of a district's areas counts as, the passage included.
 * AREA_READY means the area's cells can draw. any other status means they
 * can't yet. stage3_area_status takes an area index too, and finds its zone
 * with benten_area_zone */
int stage1_area_status(int area);
int stage2_area_status(int area);
int stage3_area_status(int area);
/* the zone that one of Benten's areas loads. areas 0, 3 and 4 load zone 1.
 * any other index loads zone 0 */
int benten_area_zone(int area);

/* the area loading screen. while a loader runs, it passes each camera of
 * replay_cameras to start_replay in turn. it waits for each replay to end.
 * then it disables the queue and draws a loading message until no loader is
 * left */
typedef struct {
    Task task;
    unsigned state;
    int *replay_cameras;
} AreaLoadingTask;

/* replay_cameras is a zero-terminated list of cameras, or null for none.
 * the task keeps the pointer, so the list must outlive it.
 * TASK_AREA_LOADING must be free */
Task *create_loading_task(Task *parent, int *replay_cameras);
void update_loading_task(Task *);
void draw_loading_task(Task *);
void init_loading_task(Task *, void *);
void destroy_loading_task(Task *);

#endif
