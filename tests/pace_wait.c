/* Exercise pace.c's VBlank wait work scheduling on Shine's wait callback. */
#include <assert.h>
#define DREAMCAST
#include <dc/timing.h>
#undef DREAMCAST
#include "pace.c"

static ShineHwCallback callback;
static void *callback_arg;
static unsigned changes, captures, restores;
static int counting, scanned;
static unsigned timer;

Uint32 syTmrGetCount(void)
{
    return timer;
}

void cache_begin(enum CachePhase phase)
{
    assert(phase == CACHE_UPDATE_TAIL && !counting);
    counting = 1;
}

void check_collisions(void)
{
    assert(counting && restores == 2 && !scanned && !callback);
    scanned = 1;
    timer += 25;
}

void cache_end(enum CachePhase phase)
{
    assert(phase == CACHE_UPDATE_TAIL && counting && scanned);
    counting = 0;
}

void shine_hw_set_wait_callback(ShineHwCallback function, void *arg)
{
    ++changes;
    callback = function;
    callback_arg = arg;
}

void port_capture(void)
{
    ++captures;
}

void port_restore(void)
{
    ++restores;
}

int main(void)
{
    /* The midpoint must restore its poses before the final picture. */
    schedule_wait(WAIT_RESTORE);
    callback(callback_arg);
    assert(!callback && restores == 1 && !captures);

    /* Let Shine check the flip between restoring poses and scanning hits. */
    presentation.page = READOUT_CACHE;
    hits.pending = 1;
    timer = ~0U - 10;
    schedule_wait(WAIT_RESTORE);
    callback(callback_arg);
    assert(callback && restores == 2 && !scanned && !counting);
    callback(callback_arg);
    assert(!callback && scanned && !counting && !hits.pending);
    assert(hits.duration == 25);
    presentation.page = READOUT_OFF;

    /* The final flip captures poses and clears its wait callback. */
    captured_on_wait = 0;
    schedule_wait(WAIT_CAPTURE);
    callback(callback_arg);
    assert(!callback && captured_on_wait && captures == 1);

    /* If the flip ends before the callback fires, clear_wait drops it cleanly.
     */
    captured_on_wait = 0;
    schedule_wait(WAIT_CAPTURE);
    assert(callback != NULL);
    clear_wait();
    assert(!callback && !captured_on_wait && captures == 1);
    return 0;
}
