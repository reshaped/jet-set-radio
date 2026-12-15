#include "save/settings.h"
#include "task/factories.h"
#include "task/scene.h"
#include "vmu/vibration.h"
#ifdef NONMATCHING
#include <sg_pdvib.h>
typedef PDS_VIBPARAM Vibration;
#else
/* the original declares sg_pdvib.h's PDS_VIBPARAM and PDD_VIB_FLAG_CONTINUOUS
 * itself */
#define PDD_VIB_FLAG_CONTINUOUS (1 << 0)
typedef struct {
    unsigned char unit, flag;
    signed char power;
    unsigned char freq, inc, reserved[3];
} Vibration;
#endif

/* a pattern plays its pulses in turn, up to one with null params */
typedef struct {
    Vibration *params;
    int ticks;
} Pulse;

typedef struct {
    Task task;
    int state;
    unsigned age; /* nothing reads age */
    Pulse *pulse;
    int port;
    int remaining;
    float strength; /* nothing reads strength */
#ifdef NONMATCHING
    /* in the GCC port, motor_active marks a motor the pack started and hasn't
     * stopped since. delete_after_stop marks a task whose last stop found the
     * pack busy. each update sends that stop again, and deletes the task once
     * the pack takes it */
    int motor_active;
    int delete_after_stop;
#endif
} VibrationTask;

enum {
    VIBRATION_TASK = 2555,
    VIBRATION_NO_PORT = -1,
    VIBRATION_UNIT = 1, /* the pack's first unit, the one pdVibMxStop stops */
    VIBRATION_TASK_FLAGS =
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY
};
enum { VIB_INIT, VIB_IDLE, VIB_START, VIB_PLAYING, VIB_STOPPED, VIB_RESUME };

static Vibration reverse = {VIBRATION_UNIT, PDD_VIB_FLAG_CONTINUOUS, -7, 15};
static Vibration strong = {VIBRATION_UNIT, PDD_VIB_FLAG_CONTINUOUS, 7, 10};
static Vibration medium = {VIBRATION_UNIT, PDD_VIB_FLAG_CONTINUOUS, 4, 10};
static Vibration weak = {VIBRATION_UNIT, PDD_VIB_FLAG_CONTINUOUS, 1, 10};

static Pulse initial[] = {{&reverse, 10}, {0, 0}};
static Pulse strong15[] = {{&strong, 15}, {0, 0}};
static Pulse medium15[] = {{&medium, 15}, {0, 0}};
static Pulse weak15[] = {{&weak, 15}, {0, 0}};
static Pulse strong5[] = {{&strong, 5}, {0, 0}};
static Pulse medium5[] = {{&medium, 5}, {0, 0}};
static Pulse weak5[] = {{&weak, 5}, {0, 0}};
static Pulse strong30[] = {{&strong, 30}, {0, 0}};
static Pulse medium30[] = {{&medium, 30}, {0, 0}};
static Pulse weak30[] = {{&weak, 30}, {0, 0}};
static Pulse alternating[] = {{&strong, 10}, {&weak, 10},   {&strong, 10},
                              {&weak, 10},   {&strong, 10}, {&weak, 10},
                              {0, 0}};
static Pulse *patterns[] = {initial,     strong15, medium15, weak15,   strong5,
                            medium5,     weak5,    strong30, medium30, weak30,
                            alternating, weak5,    medium5,  strong5,  medium5,
                            medium15,    strong15, strong30, weak30,   weak30,
                            weak30,      medium30, strong5,  strong15, 0};
enum { PATTERN_COUNT = sizeof(patterns) / sizeof(patterns[0]) - 1 };

#ifndef NONMATCHING
int pdVibMxStart(unsigned port, const Vibration *params);
int pdVibMxStop(unsigned port);
#else
static void start_pulse(VibrationTask *vib)
{
    switch (pdVibMxStart(vib->port, vib->pulse->params)) {
    case PDD_VIBERR_OK:
        vib->motor_active = 1;
        vib->state = VIB_PLAYING;
        break;
    case PDD_VIBERR_BUSY:
        /* the GCC port tries the pulse again at the next update. its ticks wait
         * until the pack takes it. the original counts them down whatever
         * pdVibMxStart returns */
        vib->state = VIB_START;
        break;
    case PDD_VIBERR_NO_VIBRATOR:
        vib->motor_active = 0;
        delete_task(&vib->task);
        break;
    }
}

/* return 1 once the motor is off, and 0 while the pack is too busy to stop
 * it. the original ignores what pdVibMxStop returns */
static int stop_motor(VibrationTask *vib)
{
    Sint32 status;
    if (!vib->motor_active || vib->port == VIBRATION_NO_PORT) {
        vib->motor_active = 0;
        return 1;
    }
    status = pdVibMxStop(vib->port);
    if (status == PDD_VIBERR_OK || status == PDD_VIBERR_NO_VIBRATOR) {
        vib->motor_active = 0;
        return 1;
    }
    return 0;
}

static void finish_vibration(VibrationTask *vib)
{
    vib->delete_after_stop = !stop_motor(vib);
    if (!vib->delete_after_stop) {
        delete_task(&vib->task);
    }
}
#endif

void update_vibration(Task *task);
void draw_vibration(Task *task);
void init_vibration(Task *task);
void destroy_vibration(Task *task);
void init_vibration_port(VibrationTask *);

Task *create_vibration(Task *parent)
{
    return create_task(parent, update_vibration, draw_vibration, init_vibration,
                       destroy_vibration, sizeof(VibrationTask), VIBRATION_TASK,
                       VIBRATION_TASK_FLAGS);
}

#define VIBRATION(task) ((VibrationTask *)(task))

void init_vibration(Task *task)
{
    VIBRATION(task)->state = VIB_INIT;
    VIBRATION(task)->pulse = initial;
    VIBRATION(task)->remaining = initial[0].ticks;
    init_vibration_port(VIBRATION(task));
}

void update_vibration(Task *task)
{
#ifdef NONMATCHING
    /* the GCC port ends the pattern once vibration is switched off in the
     * settings. the original plays it out */
    if (VIBRATION(task)->delete_after_stop ||
        game_settings.vibration_disabled == 1) {
        finish_vibration(VIBRATION(task));
        ++VIBRATION(task)->age;
        return;
    }
#endif
    switch (VIBRATION(task)->state) {
    case VIB_INIT:
        VIBRATION(task)->state = VIB_IDLE;
        break;
    case VIB_IDLE:
        break;
    case VIB_START:
        if (VIBRATION(task)->port != VIBRATION_NO_PORT) {
#ifdef NONMATCHING
            start_pulse(VIBRATION(task));
#else
            pdVibMxStart(VIBRATION(task)->port, VIBRATION(task)->pulse->params);
            VIBRATION(task)->state = VIB_PLAYING;
#endif
        } else {
            VIBRATION(task)->state = VIB_IDLE;
        }
        break;
    case VIB_PLAYING:
        /* a pulse lasts ticks + 1 updates: the one that starts it, and ticks
         * more counting remaining down */
        if (VIBRATION(task)->remaining > 0) {
            --VIBRATION(task)->remaining;
        } else {
            ++VIBRATION(task)->pulse;
            if (!VIBRATION(task)->pulse->params) {
#ifdef NONMATCHING
                finish_vibration(VIBRATION(task));
#else
                pdVibMxStop(VIBRATION(task)->port);
                delete_task(task);
#endif
            } else {
                VIBRATION(task)->remaining = VIBRATION(task)->pulse->ticks;
#ifdef NONMATCHING
                start_pulse(VIBRATION(task));
#else
                pdVibMxStart(VIBRATION(task)->port,
                             VIBRATION(task)->pulse->params);
#endif
            }
        }
        break;
    case VIB_STOPPED:
#ifdef NONMATCHING
        /* the GCC port repeats a stop the pack was too busy for. the original
         * sends each stop once */
        stop_motor(VIBRATION(task));
#endif
        break;
    case VIB_RESUME:
        if (VIBRATION(task)->pulse->params) {
#ifdef NONMATCHING
            start_pulse(VIBRATION(task));
#else
            pdVibMxStart(VIBRATION(task)->port, VIBRATION(task)->pulse->params);
            VIBRATION(task)->state = VIB_PLAYING;
#endif
        } else {
            VIBRATION(task)->state = VIB_IDLE;
        }
        break;
    }
    /* delete_task takes effect once this callback returns, so the task
     * outlives a delete above */
    ++VIBRATION(task)->age;
}

void draw_vibration(Task *task)
{
}

void destroy_vibration(Task *task)
{
#ifdef NONMATCHING
    /* the GCC port stops a motor still running when the scene's end destroys
     * the task */
    stop_motor(VIBRATION(task));
#endif
}

void init_vibration_port(VibrationTask *vib)
{
    vib->port = VIBRATION_PORT;
}

int start_vibration(int pattern, float strength)
{
    VibrationTask *vib;
    if (game_settings.vibration_disabled == 1 || pattern >= PATTERN_COUNT ||
        pattern < 0) {
        return 0;
    }
    vib = (VibrationTask *)find_task(VIBRATION_TASK);
    if (!vib) {
        Task *parent = find_task(TASK_SCENE);
        if (!parent) {
            return 0;
        }
        vib = (VibrationTask *)create_vibration(parent);
    } else if (vib->state == VIB_STOPPED) {
        return 0;
    }

    vib->pulse = patterns[pattern];
    vib->remaining = patterns[pattern]->ticks;
    vib->state = VIB_START;
#ifdef NONMATCHING
    vib->delete_after_stop = 0;
#endif
    vib->strength = strength;
    return 1;
}

int stop_vibration(void)
{
    VibrationTask *vib;
    if (game_settings.vibration_disabled == 1) {
        return 0;
    }
    vib = (VibrationTask *)find_task(VIBRATION_TASK);
    if (!vib) {
        return 0;
    }
#ifdef NONMATCHING
    if (vib->delete_after_stop) {
        return 0;
    }
    stop_motor(vib);
#else
    pdVibMxStop(vib->port);
#endif
    vib->state = VIB_STOPPED;
    return 1;
}

int resume_vibration(void)
{
    VibrationTask *vib;
    if (game_settings.vibration_disabled == 1) {
        return 0;
    }
    vib = (VibrationTask *)find_task(VIBRATION_TASK);
    if (!vib) {
        return 0;
    }
#ifdef NONMATCHING
    if (vib->delete_after_stop) {
        return 0;
    }
#endif
    vib->state = VIB_RESUME;
    return 1;
}
