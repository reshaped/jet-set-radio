#include "archives/requests.h"
#include "save/settings.h"
#include "task/transition.h"
#include "task/demo_capture.h"
#include "draw/texture_buffer.h"

enum { GRF_IDLE, GRF_REQUEST, GRF_WAIT };

/* the index in graffiti_loads of each GraffitiBank's first image, after
 * GRF_GRAFFITI_C's at 0 */
enum {
    GRF_STAGE_COUNT = 5,
    GRF_GRAFFITI_B_BASE = GRAFFITI_PER_SIZE,
    GRF_GRAFFITI_A_BASE = 2 * GRAFFITI_PER_SIZE,
    GRF_STAGE_BASE = 3 * GRAFFITI_PER_SIZE,
    GRF_CREDITS_C_BASE = GRF_STAGE_BASE + GRF_STAGE_COUNT,
    GRF_CREDITS_B_BASE = GRF_CREDITS_C_BASE + CREDITS_PANEL_COUNT,
    GRF_CREDITS_A_BASE = GRF_CREDITS_B_BASE + CREDITS_PANEL_COUNT
};

typedef struct {
    Task task;
    int state;
    unsigned group;
    unsigned index;
} TextureTransition;

/* the task's argument holds group shifted up by GRF_GROUP_SHIFT, and index
 * in the bits of GRF_INDEX_MASK */
enum { GRF_GROUP_SHIFT = 16, GRF_INDEX_MASK = 0xffff };

unsigned char texture_flag_a, texture_flag_b, texture_flag_c;

void init_texture_transition(TextureTransition *task, void *arg);
void update_texture_transition(TextureTransition *task);

void release_demo_textures(int mask)
{
    if ((mask & TEXTURE_C) && capture_c) {
        njReleaseTexture(capture_c);
        capture_c = 0;
    }
    if ((mask & TEXTURE_B) && capture_b) {
        njReleaseTexture(capture_b);
        capture_b = 0;
    }
    if ((mask & TEXTURE_A) && capture_a) {
        njReleaseTexture(capture_a);
        capture_a = 0;
    }
}

int start_texture_transition(int group, int index)
{
    unsigned arg =
        ((unsigned)group << GRF_GROUP_SHIFT) | (index & GRF_INDEX_MASK);
    Task *parent = find_task(TASK_SCENE);
#ifdef NONMATCHING
    if ((unsigned)group > GRF_CREDITS_A) {
        return TASK_TEXTURE_TRANSITION;
    }
#endif
    if (parent) {
        create_task_with_arg(parent, (TaskCallback)update_texture_transition, 0,
                             (TaskInit)init_texture_transition, 0,
                             sizeof(TextureTransition), TASK_TEXTURE_TRANSITION,
                             (void *)(unsigned long)arg, 0);
    }
    if (group == GRF_GRAFFITI_C) {
        texture_flag_c = 0;
    }
    if (group == GRF_GRAFFITI_B) {
        texture_flag_b = 0;
    }
    if (group == GRF_GRAFFITI_A) {
        texture_flag_a = 0;
    }
    return TASK_TEXTURE_TRANSITION;
}

void clear_texture_flags(int mask)
{
    if (mask & TEXTURE_C) {
        texture_flag_c = 0;
    }
    if (mask & TEXTURE_B) {
        texture_flag_b = 0;
    }
    if (mask & TEXTURE_A) {
        texture_flag_a = 0;
    }
}

void set_texture_flags(int mask)
{
    if (mask & TEXTURE_C) {
        texture_flag_c = 1;
    }
    if (mask & TEXTURE_B) {
        texture_flag_b = 1;
    }
    if (mask & TEXTURE_A) {
        texture_flag_a = 1;
    }
}

/* with copy propagation off, CodeWarrior reads mask where the code names it.
 * it doesn't substitute GRF_INDEX_MASK */
#pragma push
#pragma opt_propagation off
void init_texture_transition(TextureTransition *task, void *arg)
{
    unsigned value = (unsigned long)arg;
    unsigned mask = GRF_INDEX_MASK;
    task->group = (value >> GRF_GROUP_SHIFT) & mask;
    task->index = (unsigned short)value;
    task->state = GRF_IDLE;
}
#pragma pop

void update_texture_transition(TextureTransition *task)
{
    TransitionStep script[2] = {{LOAD_GRAFFITI, 0}, {TRANSITION_END, 0}};
    switch (task->state) {
    case GRF_IDLE:
        if (find_task(TASK_TRANSITION)) {
            break;
        }
        ++task->state;
        /* fall through */
    case GRF_REQUEST:
        switch (task->group) {
        case GRF_GRAFFITI_C:
            if (task->index < GRAFFITI_PER_SIZE) {
                script[0].value = task->index;
            } else {
                script[0].value = 0;
            }
            break;
        case GRF_GRAFFITI_B:
            if (task->index < GRAFFITI_PER_SIZE) {
                script[0].value = task->index + GRF_GRAFFITI_B_BASE;
            } else {
                script[0].value = GRF_GRAFFITI_B_BASE;
            }
            break;
        case GRF_GRAFFITI_A:
            if (task->index < GRAFFITI_PER_SIZE) {
                script[0].value = task->index + GRF_GRAFFITI_A_BASE;
            } else {
                script[0].value = GRF_GRAFFITI_A_BASE;
            }
            break;
        case GRF_STAGE:
            if (task->index < GRF_STAGE_COUNT) {
                script[0].value = task->index + GRF_STAGE_BASE;
            } else {
                script[0].value = GRF_STAGE_BASE;
            }
            break;
        case GRF_CREDITS_C:
            if (task->index < CREDITS_PANEL_COUNT) {
                script[0].value = task->index + GRF_CREDITS_C_BASE;
            } else {
                script[0].value = GRF_CREDITS_C_BASE;
            }
            break;
        case GRF_CREDITS_B:
            if (task->index < CREDITS_PANEL_COUNT) {
                script[0].value = task->index + GRF_CREDITS_B_BASE;
            } else {
                script[0].value = GRF_CREDITS_B_BASE;
            }
            break;
        case GRF_CREDITS_A:
            if (task->index < CREDITS_PANEL_COUNT) {
                script[0].value = task->index + GRF_CREDITS_A_BASE;
            } else {
                script[0].value = GRF_CREDITS_A_BASE;
            }
            break;
        }
        CREATE_TRANSITION(&task->task, script);
        ++task->state;
        /* fall through */
    case GRF_WAIT:
        if (!find_task(TASK_TRANSITION)) {
            delete_task(&task->task);
        }
        break;
    }
}
