#ifdef NDEBUG
#error "the vibration test requires assertions"
#endif
#include <assert.h>
#include "vmu/vibration.c"

/* the one pattern of more than one pulse, which alternates strong and weak */
#define ALTERNATING_PATTERN 10
#define ALTERNATING_PULSES 6

GameSettings game_settings;
static Task scene;
static VibrationTask motor;
static int active, starts, stops, power;

Task *find_task(int id)
{
    if (id == TASK_SCENE) {
        return &scene;
    }
    assert(id == VIBRATION_TASK);
    return active ? &motor.task : 0;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &scene && !active);
    assert(id == VIBRATION_TASK && size == sizeof(motor) && flags == 56);
    assert(update == update_vibration && init == init_vibration);
    assert(draw == draw_vibration && destroy == destroy_vibration);
    active = 1;
    motor = (VibrationTask){0};
    init(&motor.task);
    return &motor.task;
}

void delete_task(Task *task)
{
    assert(active && task == &motor.task);
    active = 0;
}

#ifdef NONMATCHING
static Sint32 start_status = PDD_VIBERR_OK;
static Sint32 stop_status_queue[4];
static int stop_status_index, stop_status_count;

Sint32 pdVibMxStart(Uint32 port, const PDS_VIBPARAM *params)
{
    assert(active && port == 2);
    assert(params->unit == 1 && params->flag == 1);
    assert(params->freq == (params->power < 0 ? 15 : 10));
    power = params->power;
    ++starts;
    return start_status;
}

Sint32 pdVibMxStop(Uint32 port)
{
    assert(active && port == 2);
    ++stops;
    if (stop_status_index < stop_status_count) {
        return stop_status_queue[stop_status_index++];
    }
    return PDD_VIBERR_OK;
}
#else
int pdVibMxStart(unsigned port, const Vibration *params)
{
    assert(active && port == 2);
    assert(params->unit == 1 && params->flag == 1);
    assert(params->freq == (params->power < 0 ? 15 : 10));
    power = params->power;
    ++starts;
    return 0;
}

int pdVibMxStop(unsigned port)
{
    assert(active && port == 2);
    ++stops;
    return 0;
}
#endif

static void check_pattern(int pattern, int first_power, int ticks)
{
    int pulses = pattern == ALTERNATING_PATTERN ? ALTERNATING_PULSES : 1;
    int pulse, remaining;
    starts = stops = 0;
    assert(start_vibration(pattern, 0.5F) == 1);
    assert(active && motor.strength == 0.5F && !starts);
    for (pulse = 0; pulse < pulses; ++pulse) {
        /* the first pulse starts on the next update. each later pulse
         * starts on the update after the one before it counts down to 0 */
        update_vibration(&motor.task);
        assert(active && starts == pulse + 1 && !stops);
        assert(power == (pulse % 2 ? 1 : first_power));
        for (remaining = ticks; remaining > 0; --remaining) {
            assert(motor.remaining == remaining);
            update_vibration(&motor.task);
            assert(active && starts == pulse + 1 && !stops);
        }
        assert(motor.remaining == 0);
    }
    update_vibration(&motor.task);
    assert(!active && stops == 1 && starts == pulses);
}

int main(void)
{
    static const struct {
        int power, ticks;
    } expected[] = {{-7, 10}, {7, 15}, {4, 15}, {1, 15}, {7, 5},  {4, 5},
                    {1, 5},   {7, 30}, {4, 30}, {1, 30}, {7, 10}, {1, 5},
                    {4, 5},   {7, 5},  {4, 5},  {4, 15}, {7, 15}, {7, 30},
                    {1, 30},  {1, 30}, {1, 30}, {4, 30}, {7, 5},  {7, 15}};
    int i;
    assert(!start_vibration(-1, 1) && !start_vibration(24, 1));
    assert(!active && !starts && !stops);
    game_settings.vibration_disabled = 1;
    assert(!start_vibration(0, 1) && !start_vibration(23, 1));
    assert(!active && !starts && !stops);
    game_settings.vibration_disabled = 0;
    for (i = 0; i < 24; ++i) {
        check_pattern(i, expected[i].power, expected[i].ticks);
    }
#ifdef NONMATCHING
    /* when pdVibMxStart answers PDD_VIBERR_BUSY, the next update retries the
     * start, and the pulse's countdown waits for it. the test makes the start
     * busy for a pattern's first pulse, a later pulse and a resumed pulse. a
     * start answered with PDD_VIBERR_NO_VIBRATOR deletes the task */
    starts = stops = 0;
    start_status = PDD_VIBERR_BUSY;
    assert(start_vibration(ALTERNATING_PATTERN, 1));
    update_vibration(&motor.task);
    assert(motor.state == VIB_START && motor.remaining == 10 &&
           !motor.motor_active);
    start_status = PDD_VIBERR_OK;
    update_vibration(&motor.task);
    assert(starts == 2 && motor.motor_active && power == 7);
    for (i = 0; i < 10; ++i) {
        update_vibration(&motor.task);
    }
    start_status = PDD_VIBERR_BUSY;
    update_vibration(&motor.task);
    assert(motor.state == VIB_START && motor.remaining == 10 &&
           motor.motor_active);
    start_status = PDD_VIBERR_OK;
    update_vibration(&motor.task);
    assert(starts == 4 && motor.state == VIB_PLAYING && power == 1);
    update_vibration(&motor.task);
    assert(stop_vibration() && resume_vibration());
    start_status = PDD_VIBERR_BUSY;
    update_vibration(&motor.task);
    assert(motor.state == VIB_START && !motor.motor_active &&
           motor.remaining == 9);
    start_status = PDD_VIBERR_NO_VIBRATOR;
    update_vibration(&motor.task);
    assert(!active && stops == 1 && !motor.motor_active);
    start_status = PDD_VIBERR_OK;

    /* a stop that pdVibMxStop answers with PDD_VIBERR_BUSY at the pattern's
     * end keeps the task. each later update retries the stop, and the first
     * that succeeds deletes the task. until then stop_vibration and
     * resume_vibration refuse each request and return 0 */
    starts = stops = 0;
    stop_status_queue[0] = PDD_VIBERR_BUSY;
    stop_status_queue[1] = PDD_VIBERR_OK;
    stop_status_index = 0;
    stop_status_count = 2;
    assert(start_vibration(4, 1.0F) == 1);
    update_vibration(&motor.task);
    assert(starts == 1 && motor.motor_active == 1);
    for (i = 0; i < 5; ++i) {
        update_vibration(&motor.task);
    }
    update_vibration(&motor.task);
    assert(active && stops == 1 && motor.motor_active == 1 &&
           motor.delete_after_stop == 1);
    assert(stop_vibration() == 0 && resume_vibration() == 0);
    update_vibration(&motor.task);
    destroy_vibration(&motor.task);
    assert(!active && stops == 2 && motor.motor_active == 0);

    /* no motor runs before a pattern's first pulse starts. stop_vibration and
     * destroy_vibration then call no pdVibMxStop */
    starts = stops = 0;
    stop_status_index = stop_status_count = 0;
    assert(start_vibration(4, 1.0F) == 1);
    assert(stop_vibration() == 1);
    assert(active && starts == 0 && stops == 0 && motor.state == VIB_STOPPED);
    destroy_vibration(&motor.task);
    delete_task(&motor.task);
    assert(!active && stops == 0);

    /* while the task is stopped, each update retries a stop that
     * pdVibMxStop answered with PDD_VIBERR_BUSY */
    starts = stops = 0;
    stop_status_queue[0] = PDD_VIBERR_BUSY;
    stop_status_queue[1] = PDD_VIBERR_OK;
    stop_status_index = 0;
    stop_status_count = 2;
    assert(start_vibration(4, 1.0F) == 1);
    update_vibration(&motor.task);
    assert(stop_vibration() == 1);
    assert(active && stops == 1 && motor.motor_active == 1 &&
           motor.state == VIB_STOPPED);
    update_vibration(&motor.task);
    assert(active && stops == 2 && motor.motor_active == 0 &&
           motor.state == VIB_STOPPED);
    destroy_vibration(&motor.task);
    delete_task(&motor.task);
    assert(!active && stops == 2);

    /* with vibration disabled, an update stops the motor as a pattern's end
     * does. pdVibMxStop answers PDD_VIBERR_BUSY, so the task stays.
     * resume_vibration and stop_vibration refuse until the stop succeeds, even
     * once vibration is enabled again. the retry gets PDD_VIBERR_NO_VIBRATOR,
     * which counts as a stop, so the task is deleted */
    starts = stops = 0;
    stop_status_queue[0] = PDD_VIBERR_BUSY;
    stop_status_queue[1] = PDD_VIBERR_NO_VIBRATOR;
    stop_status_index = 0;
    stop_status_count = 2;
    assert(start_vibration(4, 1.0F) == 1);
    update_vibration(&motor.task);
    game_settings.vibration_disabled = 1;
    update_vibration(&motor.task);
    assert(active && stops == 1 && motor.delete_after_stop == 1);
    game_settings.vibration_disabled = 0;
    assert(resume_vibration() == 0 && stop_vibration() == 0);
    update_vibration(&motor.task);
    destroy_vibration(&motor.task);
    assert(!active && stops == 2 && motor.motor_active == 0);
#endif
    return 0;
}
