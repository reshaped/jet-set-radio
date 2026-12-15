#ifndef JGR_TRANSITION_H
#define JGR_TRANSITION_H

#include "task/scene.h"
#include "archives/adxf.h"
#include "archives/requests.h"

typedef struct TransitionStep {
    int command, value;
} TransitionStep;

/* the banks of images in the GRF archive. the graffiti banks load into the
 * rectangle buffers of captures C, B and A (demo_capture.h). the credits
 * banks load into their square buffers, and GRF_STAGE into the tile */
enum GraffitiBank {
    GRF_GRAFFITI_C,
    GRF_GRAFFITI_B,
    GRF_GRAFFITI_A,
    GRF_STAGE,
    GRF_CREDITS_C,
    GRF_CREDITS_B,
    GRF_CREDITS_A
};
enum { CREDITS_PANEL_COUNT = 20 };

enum CaptureMask {
    TEXTURE_C = 1,
    TEXTURE_B = 2,
    TEXTURE_A = 4,
    TEXTURE_ALL = TEXTURE_A | TEXTURE_B | TEXTURE_C,
    TEXTURE_SQUARE = 8
};
enum { TRANSITION_END = 34, TRANSITION_LIMIT = 20 };

/* the file slot every transition shares, transition_slot. a task holds it
 * from acquire_transition to release_transition. only the holder opens and
 * reads members through handle */
typedef struct {
    ArchiveFile *handle;
    int active, reserved;
} TransitionSlot;

typedef struct {
    Task task;
    TransitionSlot *slot;
    TextureBinding *groups, *group;
    TextureBatch *batches, *batch;
    unsigned state;
    struct SDS_MEMBLK *block;
    int sectors, sectors_read;
    int ticks;
    ArchiveRead *reads;
    TransitionStep *script;
    int index, override_bank, bank_slot;
    TransitionStep steps[TRANSITION_LIMIT];
} Transition;

/* load the captures that mask's TEXTURE_C, TEXTURE_B and TEXTURE_A name
 * as textures, from their buffers. with TEXTURE_SQUARE they load as
 * squares. otherwise they load as rectangles, which share the tile as their
 * second texture */
void prepare_transition(int mask);
void release_demo_textures(int mask);
void clear_texture_flags(int mask);
void set_texture_flags(int mask);
/* load image index of the GraffitiBank group from GRF. an index past the
 * bank's end loads its first image. a TASK_TEXTURE_TRANSITION task
 * under the scene task starts the load once no TASK_TRANSITION runs. it
 * deletes itself when the load ends. the ID must be free. without a scene
 * task nothing loads. either way it returns TASK_TEXTURE_TRANSITION.
 * for GRF_GRAFFITI_A, _B or _C, it clears texture_flag_a, _b or _c at once */
int start_texture_transition(int group, int index);

/* TASK_TRANSITION's callbacks. the task runs its script's steps in order,
 * and each step's reads in turn, then deletes itself. transition_destroy
 * gives up the file slot */
void transition_update(Task *);
void transition_draw(Task *);
void transition_init(Task *, void *);
void transition_destroy(Task *);
/* show_loading_screen shows the loading screen, a TASK_LOADING task under the
 * scene task, unless it is up. hide_loading_screen takes it down. neither
 * starts or ends a transition */
void show_loading_screen(void);
void hide_loading_screen(void);
/* the back color that the loading screen and the title's restart set */
#define LOADING_GREEN 0xff37640a
/* release the texture lists that list_slots holds under group, a
 * TextureGroup, or every list for TEXTURE_RELEASE_ALL.
 * TEXTURE_RELEASE_ENEMIES releases every group from TEXTURE_MENU up. enemy
 * slot n binds its lists under ENEMY_TEXTURE_GROUP + n. ENEMY_TEXTURE_GROUP
 * is TEXTURE_MENU, so the menu's lists go with them */
void release_list_textures(int group);
/* release the stage images that batch_slots holds under group, a
 * BatchGroup, or every image for BATCH_RELEASE_ALL */
void release_batch_textures(int group);

/* start TASK_TRANSITION under parent on script, which ends with
 * TRANSITION_END. the ID must be free. transition_init copies script during
 * the call, so script can be a local. up to 18 steps can come before
 * TRANSITION_END, and with more it never returns. a script of
 * TRANSITION_END alone deletes the task */
#define CREATE_TRANSITION(parent, script)                                      \
    create_task_with_arg((parent), transition_update, transition_draw,         \
                         transition_init, transition_destroy,                  \
                         sizeof(Transition), TASK_TRANSITION, (script), 0)

#endif
