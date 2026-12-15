#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* fade_time counts FADE_STEP_TIME to each step of a fade */
#define FADE_STEP_TIME 16

SDE_ERR sdUtilCalculationFade(Sint32 cur, Sint32 target, Sint32 fade_time,
                              Sint32 *step)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 diff;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    diff = target - cur;
    /* @bug a fade_time from -15 to 15 makes the count of steps 0. the
     * division below is then by 0. the callers refuse a fade_time below 0 and
     * handle 0 themselves, so 1 to 15 reach it. in the port the step is 0
     * instead */
#ifdef NONMATCHING
    *step =
        fade_time / FADE_STEP_TIME ? diff / (fade_time / FADE_STEP_TIME) : 0;
#else
    *step = diff / (fade_time / FADE_STEP_TIME);
#endif
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdUtilCalculationFade, result);
    }
    return result;
}
