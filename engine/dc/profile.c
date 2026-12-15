#include <stdint.h>
#include <string.h>
#include "profile.h"

unsigned syTmrGetCount(void);

/* the time each task callback takes, in syTmrGetCount counts, summed until
 * the next sample. totals[0] holds the updates', and totals[1] the draws'.
 * the tasks that share a callback share a row, in one of PROBES slots from
 * its hash. a callback that finds them all taken adds to totals[draw][SLOTS].
 * that row's id stays 0, which the tasks page prints as OTHER */
enum { SLOTS = 128, PROBES = 8 };
static ReadoutTask totals[2][SLOTS + 1];
int profile_enabled;

void profile_reset(int enabled)
{
    profile_enabled = enabled;
    memset(totals, 0, sizeof(totals));
}

void profile_time(TaskCallback call, Task *task, int draw)
{
    unsigned start = syTmrGetCount();
    call(task);
    unsigned elapsed = syTmrGetCount() - start;
    unsigned id = (unsigned)(uintptr_t)call;
    unsigned hash = (id >> 2) ^ (id >> 9);
    for (unsigned i = 0; i < PROBES; ++i) {
        ReadoutTask *row = &totals[draw][(hash + i) % SLOTS];
        if (!row->id || row->id == id) {
            row->id = id;
            row->time += elapsed;
            return;
        }
    }
    totals[draw][SLOTS].time += elapsed;
}

/* write to out the count rows that took longest, the longest first. each
 * row's time becomes its mean per pass, rounded. out is all zero when passes
 * is 0 */
static void costliest(const ReadoutTask *rows, ReadoutTask *out, unsigned count,
                      unsigned passes)
{
    memset(out, 0, count * sizeof(*out));
    if (!passes) {
        return;
    }
    for (unsigned i = 0; i <= SLOTS; ++i) {
        if (rows[i].time > out[count - 1].time) {
            unsigned rank = count - 1;
            while (rank && rows[i].time > out[rank - 1].time) {
                out[rank] = out[rank - 1];
                --rank;
            }
            out[rank] = rows[i];
        }
    }
    for (unsigned i = 0; i < count; ++i) {
        out[i].time = (out[i].time + passes / 2) / passes;
    }
}

void profile_sample(ReadoutSample *sample, unsigned ticks, unsigned pictures)
{
    costliest(totals[0], sample->steps,
              sizeof(sample->steps) / sizeof(ReadoutTask), ticks);
    costliest(totals[1], sample->draws,
              sizeof(sample->draws) / sizeof(ReadoutTask), pictures);
    memset(totals, 0, sizeof(totals));
}
