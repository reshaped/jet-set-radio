/* the frame meter's counts. a sample takes in whole ticks, each with zero,
 * one or two pictures */
#include <kamui.h>
#include "port.h"
#include "cache.h"
#include "meter.h"
#include "profile.h"

#ifdef DREAMCAST
#include "effect/skate_tracks.h"
#include "enemy/pedestrians/npc_route.h"
#include "stages/group.h"
#include "task/scene.h"

/* return a label for the callbacks the tasks page names, or null. the page
 * prints each callback's address too, which the build's game.sym resolves */
static const char *task_name(unsigned address)
{
    if (address == (unsigned)draw_stage_group ||
        address == (unsigned)update_stage_group) {
        return "STAGE";
    }
    if (address == (unsigned)draw_player ||
        address == (unsigned)update_player) {
        return "PLAYER";
    }
    if (address == (unsigned)draw_npc || address == (unsigned)update_npc) {
        return "NPC";
    }
    if (address == (unsigned)draw_fading_track) {
        return "TRAIL";
    }
    if (address == (unsigned)scene_update) {
        return "SCENE";
    }
    if (address == (unsigned)main_task_update) {
        return "MAIN";
    }
    return 0;
}
#endif

static enum ReadoutPage page;
static unsigned start, pictures, displayed, late;
static ReadoutSample totals, sample;
static int ready;

static void list_size(unsigned *total, unsigned *peak, unsigned words)
{
    *total += words;
    if (words > *peak) {
        *peak = words;
    }
}

void meter_lists(void)
{
    ReadoutLists *sum = &totals.lists, *peak = &totals.peak_lists;
    list_size(&sum->opaque, &peak->opaque,
              kmGetCurrentVertexOffset(KM_OPAQUE_POLYGON));
    list_size(&sum->translucent, &peak->translucent,
              kmGetCurrentVertexOffset(KM_TRANS_POLYGON));
    list_size(&sum->punch, &peak->punch,
              kmGetCurrentVertexOffset(KM_PUNCHTHROUGH_POLYGON));
    list_size(&sum->shadows, &peak->shadows,
              kmGetCurrentVertexOffset(KM_OPAQUE_MODIFIER) +
                  kmGetCurrentVertexOffset(KM_TRANS_MODIFIER));
}

static void add(ReadoutTime *time, unsigned elapsed)
{
    time->mean += elapsed;
    if (time->peak < elapsed) {
        time->peak = elapsed;
    }
}

void meter_step(unsigned elapsed, const char *hold, int split)
{
    add(&totals.update, elapsed);
    totals.ticks++;
    totals.splits += split;
    /* the sample's hold is the last reason a tick gave. until one gives a
     * reason, a tick that drew no midpoint gives WARMUP */
    if (hold) {
        totals.hold = hold;
    } else if (!split && !totals.hold) {
        totals.hold = "WARMUP";
    }
}

void meter_picture(unsigned draw, unsigned busy, unsigned ta, unsigned render,
                   unsigned wait)
{
    pictures++;
    add(&totals.draw, draw);
    add(&totals.busy, busy);
    add(&totals.ta, ta);
    add(&totals.render, render);
    add(&totals.wait, wait);
}

static unsigned rate(unsigned count, unsigned elapsed)
{
    return (count * COUNTS_PER_SECOND + elapsed / 2) / elapsed;
}

void meter_begin(unsigned now, unsigned shown)
{
    if (page != presentation.page || totals.smooth != presentation.smooth ||
        totals.wide != presentation.wide) {
        if (page == READOUT_CACHE) {
            cache_reset();
        }
        if (page == READOUT_TASKS || presentation.page == READOUT_TASKS) {
            profile_reset(presentation.page == READOUT_TASKS);
        }
        page = presentation.page;
        ready = 0;
    } else {
        unsigned elapsed = now - start;
        if (page == READOUT_OFF || elapsed < COUNTS_PER_SECOND / 2) {
            return;
        }
        sample = totals;
        sample.fps = rate(shown - displayed, elapsed);
        sample.tick_rate = rate(sample.ticks, elapsed);
        sample.late = presentation.late - late;
        sample.hold_ticks = presentation.hold_ticks;
        if (sample.ticks) {
            sample.update.mean /= sample.ticks;
        }
        if (pictures) {
            sample.draw.mean /= pictures;
            sample.busy.mean /= pictures;
            sample.ta.mean /= pictures;
            sample.render.mean /= pictures;
            sample.wait.mean /= pictures;
        }
        if (page == READOUT_CACHE) {
            cache_sample(&sample);
        } else if (page == READOUT_TASKS) {
            profile_sample(&sample, sample.ticks, pictures);
            if (pictures) {
                sample.lists.opaque /= pictures;
                sample.lists.translucent /= pictures;
                sample.lists.punch /= pictures;
                sample.lists.shadows /= pictures;
            }
#ifdef DREAMCAST
            for (unsigned i = 0; i < READOUT_DRAWS; i++) {
                sample.draws[i].name = task_name(sample.draws[i].id);
            }
            for (unsigned i = 0; i < READOUT_STEPS; i++) {
                sample.steps[i].name = task_name(sample.steps[i].id);
            }
#endif
        }
        ready = 1;
    }
    totals = (ReadoutSample){.wide = presentation.wide,
                             .smooth = presentation.smooth};
    pictures = 0;
    displayed = shown;
    late = presentation.late;
    start = now;
}

const ReadoutSample *meter_sample(void)
{
    return ready ? &sample : 0;
}
