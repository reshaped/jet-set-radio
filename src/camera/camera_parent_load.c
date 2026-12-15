/* an event loads in two transitions. the first reads its scripts, and the
 * setup script names the texture lists that the second reads */
#include "timing.h"
#include "camera/camera_parent.h"
#include "task/transition_private.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

static ArchiveRead *event_reads;

void load_event_script(CameraParent *parent, int id)
{
    TransitionStep *steps = get_event_script(id);
    create_task_with_arg(
        &parent->task, transition_update, transition_draw, transition_init,
        transition_destroy, sizeof(Transition), TASK_TRANSITION, steps,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}

#ifdef NONMATCHING
#define OPTION_BUFFER_SIZE 0x100000U

static int validate_texture_bindings(TextureBinding *binding)
{
    uintptr_t origin;
    if (!binding || !binding->list || !binding->images ||
        binding->list->count == 0) {
        return 0;
    }
    origin = (uintptr_t)binding->images[0];
    while (binding->list) {
        unsigned i;
        if (binding->list->count > 0 && !binding->images) {
            return 0;
        }
        for (i = 0; i < binding->list->count; ++i) {
            uintptr_t addr = (uintptr_t)binding->images[i];
            if (addr < origin || addr - origin >= OPTION_BUFFER_SIZE) {
                return 0;
            }
        }
        ++binding;
    }
    return 1;
}

static int validate_event_textures(ArchiveRead *reads, TextureBinding *override)
{
    ArchiveRead *cur = reads;
    if (!cur) {
        return 0;
    }
    while (cur->partition != PARTITION_COUNT) {
        if (cur->mode == READ_TEXTURES) {
            TextureBinding *binding =
                (cur == reads) ? override : cur->textures.bindings;
            if (!validate_texture_bindings(binding)) {
                return 0;
            }
        }
        ++cur;
    }
    return 1;
}
#endif

void load_event_textures(CameraParent *parent, int id)
{
    TextureBinding *textures = parent->textures;
    if (textures) {
        event_reads = get_event_texture_reads(id);
#ifdef NONMATCHING
        if (!parent->buffer ||
            !validate_event_textures(event_reads, textures)) {
            return;
        }
#endif
        event_reads->textures.bindings = textures;
        rebase_event_textures(event_reads, parent->buffer);
        create_task_with_arg(&parent->task, transition_update, transition_draw,
                             transition_list_init, transition_destroy,
                             sizeof(Transition), TASK_TRANSITION, event_reads,
                             TASK_WHEN_DISABLED | TASK_WHEN_PAUSED |
                                 TASK_WHEN_BUSY);
    }
}

/* every delay ends this many ticks early */
#define WAIT_EARLY_TICKS 3.0F

void wait_for_script(CameraParent *parent, ScriptCommand *cmd)
{
    const float adjustment = -WAIT_EARLY_TICKS * (float)MOTION_STEP;
    if (cmd->opcode == SCRIPT_WAIT) {
        parent->resume_state = parent->state;
        parent->delay = cmd->a.value + adjustment;
        parent->wait_frame = 0;
        parent->state = CAM_EVENT_DELAY;
    } else {
        parent->resume_state = parent->state;
        parent->delay = cmd->a.value - parent->elapsed + adjustment;
        parent->wait_frame = 0;
        parent->state = CAM_EVENT_DELAY;
    }
}

void rebase_event_textures(ArchiveRead *reads, unsigned char *buffer)
{
    TextureBinding *binding;
    void **images;
#ifdef NONMATCHING
    unsigned i;
    while (reads->partition != PARTITION_COUNT) {
        if (reads->mode == READ_TEXTURES) {
            reads->destination.bytes = buffer;
            binding = reads->textures.bindings;
            if (binding && binding->list && binding->images) {
                uintptr_t origin = (uintptr_t)binding->images[0];
                while (binding->list) {
                    images = binding->images;
                    for (i = 0; i < binding->list->count; ++i) {
                        uintptr_t rel = (uintptr_t)*images - origin;
                        *images = buffer + rel;
                        ++images;
                    }
                    ++binding;
                }
            }
        }
        ++reads;
    }
#else
    unsigned offset, i;
    while (reads->partition != PARTITION_COUNT) {
        if (reads->mode == READ_TEXTURES) {
            reads->destination.bytes = buffer;
            binding = reads->textures.bindings;
            offset = (unsigned)buffer - (unsigned)binding->images[0];
            while (binding->list) {
                images = binding->images;
                for (i = 0; i < binding->list->count; ++i) {
                    *images = (unsigned char *)*images + offset;
                    ++images;
                }
                ++binding;
            }
        }
        ++reads;
    }
#endif
}

int should_cancel_event(void)
{
    if (find_task(TASK_RETRY_MENU) || find_task(TASK_RESULTS) ||
        !find_task(TASK_PLAY)) {
        return 1;
    }
    return 0;
}

int events_enabled(void)
{
    return event_enabled;
}

int event_in_progress(void)
{
    return find_task(TASK_CAMERA_PARENT) != 0;
}
