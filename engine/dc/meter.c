/* the frame meter's counts. a sample takes in whole ticks, each with zero,
 * one or two pictures */
#include <dc/timing.h>
#include <shine/dc_hw.h>
#include "port.h"
#include "cache.h"
#include "meter.h"
#include "profile.h"
#include "shine_stage.h"

unsigned ninja_list_words(unsigned list);

#ifdef DREAMCAST
#include <dc/render.h>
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
static unsigned pending_update, next_update;
static ReadoutSample totals, sample;
static int ready;

/* Leave room for three consecutive warm-up pictures between samples.
 * An odd interval alternates midpoint and final draws during splits. */
enum { PHASE_INTERVAL = 5 };
static unsigned skip_pictures, phase_start, phase_counts[TIMING_COUNT];
TimingPhase timing_phase;

TimingPhase timing_change(TimingPhase next)
{
    TimingPhase previous = timing_phase;
    if (previous == next) {
        return TIMING_OFF;
    }
    unsigned now = syTmrGetCount();
    if (previous != TIMING_READY) {
        phase_counts[previous] += now - phase_start;
    }
    phase_start = now;
    timing_phase = next;
    return previous;
}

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
              ninja_list_words(SHINE_HW_LIST_OPAQUE_POLY));
    list_size(&sum->translucent, &peak->translucent,
              ninja_list_words(SHINE_HW_LIST_TRANS_POLY));
    list_size(&sum->punch, &peak->punch,
              ninja_list_words(SHINE_HW_LIST_PUNCH_POLY));
    list_size(&sum->opaque_modifier, &peak->opaque_modifier,
              ninja_list_words(SHINE_HW_LIST_OPAQUE_MOD));
    list_size(&sum->trans_modifier, &peak->trans_modifier,
              ninja_list_words(SHINE_HW_LIST_TRANS_MOD));
#ifdef DREAMCAST
    totals.shared_words += shine_hw_shared_trans_mod_bytes() / 4U;
#endif
}

static void add(ReadoutTime *time, unsigned elapsed)
{
    time->mean += elapsed;
    if (time->peak < elapsed) {
        time->peak = elapsed;
    }
}

static void reset_phases(void)
{
    for (unsigned i = 0; i < TIMING_COUNT; ++i) {
        phase_counts[i] = 0;
    }
}

/* Subtract exclusive phases picture by picture. Subtracting their peaks
 * would combine unrelated draws. Discard incomplete measurements. */
static void measure_picture(unsigned draw, unsigned cpu, unsigned ta,
                            unsigned render)
{
    ReadoutPhases *p = &totals.phases;
    ++p->pictures;
    if (skip_pictures) {
        --skip_pictures;
    } else {
        unsigned scenery =
            phase_counts[TIMING_VISIBILITY] + phase_counts[TIMING_PROJECT] +
            phase_counts[TIMING_MATERIALS] + phase_counts[TIMING_STRIPS] +
            phase_counts[TIMING_MODIFIER] + phase_counts[TIMING_WORLD] +
            phase_counts[TIMING_RESIDENCY];
        if (timing_phase == TIMING_READY && scenery <= draw && draw <= cpu) {
            ++p->sampled;
            add(&p->visibility, phase_counts[TIMING_VISIBILITY]);
            add(&p->residency, phase_counts[TIMING_RESIDENCY]);
            add(&p->world, phase_counts[TIMING_WORLD]);
            add(&p->project, phase_counts[TIMING_PROJECT]);
            add(&p->materials, phase_counts[TIMING_MATERIALS]);
            add(&p->strips, phase_counts[TIMING_STRIPS]);
            add(&p->modifier, phase_counts[TIMING_MODIFIER]);
            add(&p->other_draw, draw - scenery);
            add(&p->draw, draw);
            add(&p->cpu, cpu);
            add(&p->ta, ta);
            add(&p->render, render);
            add(&p->prepare, phase_counts[TIMING_PREPARE]);
        }
        reset_phases();
        skip_pictures = PHASE_INTERVAL - 1;
    }
    timing_phase = skip_pictures ? TIMING_OFF : TIMING_READY;
}

static void average_phases(ReadoutPhases *p)
{
    if (p->sampled) {
        p->visibility.mean /= p->sampled;
        p->world.mean /= p->sampled;
        p->residency.mean /= p->sampled;
        p->project.mean /= p->sampled;
        p->materials.mean /= p->sampled;
        p->strips.mean /= p->sampled;
        p->modifier.mean /= p->sampled;
        p->other_draw.mean /= p->sampled;
        p->draw.mean /= p->sampled;
        p->cpu.mean /= p->sampled;
        p->ta.mean /= p->sampled;
        p->render.mean /= p->sampled;
        p->prepare.mean /= p->sampled;
    }
}

void meter_step(unsigned elapsed, const char *hold, int split)
{
    add(&totals.update, elapsed);
    pending_update = elapsed;
    totals.ticks++;
    totals.splits += split;
    if (page == READOUT_PHASES) {
        timing_phase = skip_pictures ? TIMING_OFF : TIMING_READY;
    }
    /* the sample's hold is the last reason a tick gave. until one gives a
     * reason, a tick that drew no midpoint gives WARMUP */
    if (hold) {
        totals.hold = hold;
    } else if (!split && !totals.hold) {
        totals.hold = "WARMUP";
    }
}

void meter_step_tail(unsigned elapsed, unsigned since_release)
{
    next_update = elapsed < since_release ? elapsed : since_release;
    totals.update.mean += elapsed;
    if (pending_update + elapsed > totals.update.peak) {
        totals.update.peak = pending_update + elapsed;
    }
}

void meter_picture(unsigned draw, unsigned busy, unsigned ta, unsigned render,
                   unsigned wait)
{
    unsigned cpu = busy - ta;
    unsigned accounted = pending_update + draw;
    pending_update = next_update;
    next_update = 0;
    pictures++;
    add(&totals.draw, draw);
    add(&totals.other_cpu, cpu > accounted ? cpu - accounted : 0);
    add(&totals.cpu, cpu);
    add(&totals.busy, busy);
    add(&totals.ta, ta);
    add(&totals.render, render);
    add(&totals.wait, wait);
#if defined(DREAMCAST) && SHINE_SCENERY
    totals.scenery_paths |= shine_stage_path();
    if (page == READOUT_CACHE) {
        unsigned tested, drawn, positions, packets;
        shine_stage_work(&tested, &drawn, &positions, &packets);
        totals.world_tested += tested;
        totals.world_drawn += drawn;
        totals.world_positions += positions;
        totals.world_packets += packets;
    }
#endif
    if (page == READOUT_PHASES) {
        measure_picture(draw, cpu, ta, render);
    }
#ifdef DREAMCAST
    if (page == READOUT_TASKS) {
        const volatile ShineHwStats *st = shine_hw_stats();
        totals.shadow_tiles += st->skipped_tm_tiles;
        totals.saved_words += st->saved_tm_bytes / 4U;
    }
#endif
}

static unsigned rate(unsigned count, unsigned elapsed)
{
    return (count * COUNTS_PER_SECOND + elapsed / 2) / elapsed;
}

void meter_begin(unsigned now, unsigned shown, int reset)
{
    /* Keep the update outside the scenery timers. meter_step arms them. */
    if (page == READOUT_PHASES) {
        timing_phase = TIMING_OFF;
    }
    if (reset || page != presentation.page ||
        totals.smooth != presentation.smooth ||
        totals.wide != presentation.wide) {
        if (page == READOUT_CACHE) {
            cache_reset();
        }
        if (page == READOUT_TASKS || presentation.page == READOUT_TASKS) {
            profile_reset(presentation.page == READOUT_TASKS);
        }
        page = presentation.page;
        if (page == READOUT_PHASES) {
            skip_pictures = 0;
            reset_phases();
        }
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
            sample.other_cpu.mean /= pictures;
            sample.cpu.mean /= pictures;
            sample.busy.mean /= pictures;
            sample.ta.mean /= pictures;
            sample.render.mean /= pictures;
            sample.wait.mean /= pictures;
        }
        if (page == READOUT_CACHE) {
            if (pictures) {
                sample.world_tested /= pictures;
                sample.world_drawn /= pictures;
                sample.world_positions /= pictures;
                sample.world_packets /= pictures;
            }
            cache_sample(&sample);
        } else if (page == READOUT_PHASES) {
            average_phases(&sample.phases);
        } else if (page == READOUT_TASKS) {
            profile_sample(&sample, sample.ticks, pictures);
            if (pictures) {
                sample.lists.opaque /= pictures;
                sample.lists.translucent /= pictures;
                sample.lists.punch /= pictures;
                sample.lists.opaque_modifier /= pictures;
                sample.lists.trans_modifier /= pictures;
                sample.shared_words /= pictures;
                sample.saved_words /= pictures;
                sample.shadow_faces /= pictures;
                sample.shadow_tiles /= pictures;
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
    pictures = pending_update = next_update = 0;
    displayed = shown;
    late = presentation.late;
    start = now;
}

const ReadoutSample *meter_sample(void)
{
    return ready ? &sample : 0;
}
