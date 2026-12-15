#include "timing.h"
#include "event/opening.h"
#include "textures/interface.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "input/input.h"
#include "save/card.h"
#include "event/opening_sprite.h"

enum OpeningState {
    OPENING_START = 0,
    OPENING_CHECK_CONTROLLER = 1,
    OPENING_WAIT_CONTROLLER = 2,
    OPENING_BEFORE_CARD = 3,
    OPENING_CHECK_CARD = 4,
    OPENING_WAIT_CARD = 5,
    OPENING_BEFORE_SPACE = 6,
    OPENING_CHECK_SPACE = 7,
    OPENING_WAIT_SPACE = 8,
    OPENING_FINISH = 9,
    OPENING_DELETE = 10
};

typedef struct {
    Task task;
    int state, ticks;
} CardWarning;

#define WARNING_TIMEOUT_TICKS 150

typedef struct {
    unsigned type;
} PeripheralInfo;

/* the type of a device whose only type bit is PDD_DEVTYPE_CONTROLLER */
#define CONTROLLER_ONLY 1

PeripheralInfo *pdGetPeripheralInfo(unsigned port);
int buGetDiskFree(int drive, int mode);

void init_controller_warning(Task *);
void destroy_controller_warning(Task *);
void update_controller_warning(Task *);
void draw_controller_warning(Task *);
int controller_ready(void);
void init_card_warning(Task *);
void destroy_card_warning(Task *);
void update_card_warning(Task *);
void draw_card_warning(Task *);
void init_space_warning(Task *);
void destroy_space_warning(Task *);
void update_space_warning(Task *);
void draw_space_warning(Task *);

static FadeTask *controller_fade;
static FadeTask *card_fade;
static FadeTask *space_fade;

void opening_init(Task *task)
{
}

void opening_destroy(Task *task)
{
}

#pragma opt_propagation off
void opening_update(Task *task)
{
    Opening *opening = (Opening *)task;

    switch (opening->state) {
    case OPENING_START:
        ++opening->state;
        break;
    case OPENING_CHECK_CONTROLLER:
        create_task(&opening->task, update_controller_warning,
                    draw_controller_warning, init_controller_warning,
                    destroy_controller_warning, sizeof(Opening),
                    TASK_CONTROLLER_WARNING, 0);
        ++opening->state;
        break;
    case OPENING_WAIT_CONTROLLER:
        if (!find_task(TASK_CONTROLLER_WARNING)) {
            ++opening->state;
        }
        break;
    case OPENING_BEFORE_CARD:
        ++opening->state;
        break;
    case OPENING_CHECK_CARD:
        create_task(&opening->task, update_card_warning, draw_card_warning,
                    init_card_warning, destroy_card_warning,
                    sizeof(CardWarning), TASK_CARD_WARNING, 0);
        ++opening->state;
        break;
    case OPENING_WAIT_CARD:
        if (!find_task(TASK_CARD_WARNING)) {
            if (opening_checks_space) {
                ++opening->state;
            } else {
                opening->state = OPENING_FINISH;
            }
        }
        break;
    case OPENING_BEFORE_SPACE:
        ++opening->state;
        break;
    case OPENING_CHECK_SPACE:
        create_task(&opening->task, update_space_warning, draw_space_warning,
                    init_space_warning, destroy_space_warning,
                    sizeof(CardWarning), TASK_SPACE_WARNING, 0);
        ++opening->state;
        break;
    case OPENING_WAIT_SPACE:
        if (!find_task(TASK_SPACE_WARNING)) {
            ++opening->state;
        }
        break;
    case OPENING_FINISH:
        ++opening->state;
        break;
    case OPENING_DELETE:
        delete_task(&opening->task);
        break;
    }
}

#pragma opt_propagation on

void opening_draw(Task *task)
{
}

enum WarningState {
    WARNING_START = 0,
    WARNING_CHECK = 1,
    WARNING_WAIT_LOGO = 2,
    WARNING_FADE_IN = 3,
    WARNING_HOLD = 4,
    WARNING_START_FADE_OUT = 5,
    WARNING_FADE_OUT = 6,
    WARNING_DELETE = 7
};

/* each warning's picture in segalogo_00_set_000 */
#define CONTROLLER_WARNING_TEXTURE 0
#define SPACE_WARNING_TEXTURE 1
#define CARD_WARNING_TEXTURE 2

static inline void draw_warning(int state, int texture)
{
    if (state == WARNING_HOLD || state == WARNING_FADE_IN ||
        (unsigned)(state - WARNING_START_FADE_OUT) <= 1) {
        draw_opening_sprite(&segalogo_00_set_000, texture);
    }
}

void init_controller_warning(Task *task)
{
}

void destroy_controller_warning(Task *task)
{
}

void update_controller_warning(Task *task)
{
    Opening *warning = (Opening *)task;

    switch (warning->state) {
    case WARNING_START:
        ++warning->state;
        break;
    case WARNING_CHECK:
        if (controller_ready()) {
            warning->state = WARNING_DELETE;
        } else {
            ++warning->state;
        }
        break;
    case WARNING_WAIT_LOGO:
        if (!find_task(TASK_OPENING_LOGO)) {
            controller_fade = (FadeTask *)create_fade_task(task);
            begin_fade(controller_fade, 0xff000000,
                       -(SCREEN_FADE_STEP * MOTION_STEP));
            ++warning->state;
        }
        break;
    case WARNING_FADE_IN:
        if (!get_fade_state(controller_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_HOLD:
        if (controller_ready()) {
            ++warning->state;
        }
        break;
    case WARNING_START_FADE_OUT:
        begin_fade(controller_fade, 0xffffffff,
                   (SCREEN_FADE_STEP * MOTION_STEP));
        ++warning->state;
        break;
    case WARNING_FADE_OUT:
        if (!get_fade_state(controller_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_DELETE:
        delete_task(task);
        break;
    }
}

void draw_controller_warning(Task *task)
{
    draw_warning(((Opening *)task)->state, CONTROLLER_WARNING_TEXTURE);
}

int controller_ready(void)
{
    return pdGetPeripheralInfo(0)->type == CONTROLLER_ONLY;
}

void init_card_warning(Task *task)
{
    ((CardWarning *)task)->ticks = 0;
}

void destroy_card_warning(Task *task)
{
}

void update_card_warning(Task *task)
{
    CardWarning *warning = (CardWarning *)task;
    DiskInfo first, second;

    switch (warning->state) {
    case WARNING_START:
        ++warning->state;
        break;
    case WARNING_CHECK:
#ifdef NONMATCHING
        if (!card_get_disk_info(0, &first) || !card_get_disk_info(1, &second)) {
#else
        if (!buGetDiskInfo(0, &first) || !buGetDiskInfo(1, &second)) {
#endif
            warning->state = WARNING_DELETE;
        } else {
            ++warning->state;
        }
        break;
    case WARNING_WAIT_LOGO:
        if (!find_task(TASK_OPENING_LOGO)) {
            card_fade = (FadeTask *)create_fade_task(task);
            begin_fade(card_fade, 0xff000000,
                       -(SCREEN_FADE_STEP * MOTION_STEP));
            ++warning->state;
        }
        break;
    case WARNING_FADE_IN:
        if (!get_fade_state(card_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_HOLD:
        if ((buttons[0].held & PAD_A) ||
            warning->ticks > WARNING_TIMEOUT_TICKS) {
            ++warning->state;
            opening_checks_space = 0;
        }
        ++warning->ticks;
        break;
    case WARNING_START_FADE_OUT:
        begin_fade(card_fade, 0xffffffff, (SCREEN_FADE_STEP * MOTION_STEP));
        ++warning->state;
        break;
    case WARNING_FADE_OUT:
        if (!get_fade_state(card_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_DELETE:
        delete_task(task);
        break;
    }
}

void draw_card_warning(Task *task)
{
    draw_warning(((CardWarning *)task)->state, CARD_WARNING_TEXTURE);
}

void init_space_warning(Task *task)
{
    ((CardWarning *)task)->ticks = 0;
}

void destroy_space_warning(Task *task)
{
}

#define FREE_BLOCKS_NEEDED 4

/* 1 when either card already holds opening_save_name, or has
 * FREE_BLOCKS_NEEDED blocks free */
static inline int room_to_save(void)
{
    FileInfo second, first;

#ifdef NONMATCHING
    if (!card_get_file_info(0, opening_save_name, &first)) {
        return 1;
    }
    if (!card_get_file_info(1, opening_save_name, &second)) {
        return 1;
    }
    if (card_get_disk_free(0, 0) >= FREE_BLOCKS_NEEDED) {
        return 1;
    }
    if (card_get_disk_free(1, 0) >= FREE_BLOCKS_NEEDED) {
        return 1;
    }
#else
    if (!buGetFileInfo(0, opening_save_name, &first)) {
        return 1;
    }
    if (!buGetFileInfo(1, opening_save_name, &second)) {
        return 1;
    }
    if (buGetDiskFree(0, 0) >= FREE_BLOCKS_NEEDED) {
        return 1;
    }
    if (buGetDiskFree(1, 0) >= FREE_BLOCKS_NEEDED) {
        return 1;
    }
#endif
    return 0;
}

void update_space_warning(Task *task)
{
    CardWarning *warning = (CardWarning *)task;
    switch (warning->state) {
    case WARNING_START:
        ++warning->state;
        break;
    case WARNING_CHECK:
        if (room_to_save()) {
            warning->state = WARNING_DELETE;
        } else {
            ++warning->state;
        }
        break;
    case WARNING_WAIT_LOGO:
        if (!find_task(TASK_OPENING_LOGO)) {
            space_fade = (FadeTask *)create_fade_task(task);
            begin_fade(space_fade, 0xff000000,
                       -(SCREEN_FADE_STEP * MOTION_STEP));
            ++warning->state;
        }
        break;
    case WARNING_FADE_IN:
        if (!get_fade_state(space_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_HOLD:
        if ((buttons[0].held & PAD_A) ||
            warning->ticks > WARNING_TIMEOUT_TICKS) {
            ++warning->state;
        }
        ++warning->ticks;
        break;
    case WARNING_START_FADE_OUT:
        begin_fade(space_fade, 0xffffffff, (SCREEN_FADE_STEP * MOTION_STEP));
        ++warning->state;
        break;
    case WARNING_FADE_OUT:
        if (!get_fade_state(space_fade)) {
            ++warning->state;
        }
        break;
    case WARNING_DELETE:
        delete_task(task);
        break;
    }
}

void draw_space_warning(Task *task)
{
    draw_warning(((CardWarning *)task)->state, SPACE_WARNING_TEXTURE);
}
