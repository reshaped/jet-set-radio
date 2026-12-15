/* level meters. a meter reads each channel's 16-bit samples from its input
 * joint in windows of interval seconds. for each window it puts a Peak on the
 * channel's output joint */
#include <sg_xpt.h>
#include <sofdec.h>
#include <string.h>

#define MAX_METERS 8
#define METER_STOPPED 0
#define METER_ACTIVE 2
/* a new meter's sfreq, interval and step, until their setters change them */
#define METER_DEF_SFREQ 44100
#define METER_DEF_INTERVAL 0.1F
#define METER_DEF_STEP 0.1F

/* a window's largest sample magnitude, and where the window is. start counts
 * the channel's samples from adx_meter_start. length is in samples */
typedef struct {
    Sint32 peak;
    Sint32 start;
    Sint32 sfreq;
    Sint32 length;
} Peak;

typedef struct adx_meter {
    Sint8 used, stat, maxnch;
    SJ input[ADXT_MAX_NCH];
    SJ output[ADXT_MAX_NCH];
    Sint32 pos[ADXT_MAX_NCH];
    Sint32 nch;
    Sint32 sfreq;
    float interval; /* a window's length, in seconds */
    float step; /* set and returned, but no measure reads it */
    Sint32 count;
} *Meter;

Sint32 adx_meter_init_count = 0;
struct adx_meter adx_meters[MAX_METERS];

void adx_meter_init(void)
{
    if (adx_meter_init_count == 0) {
        memset(adx_meters, 0, sizeof(adx_meters));
    }
    adx_meter_init_count++;
}

void adx_meter_finish(void)
{
    adx_meter_init_count--;
    if (adx_meter_init_count == 0) {
        memset(adx_meters, 0, sizeof(adx_meters));
    }
}

Meter adx_meter_create(Sint32 nch, SJ *input, SJ *output)
{
    Sint32 i;
    Meter m;

    for (i = 0; i < MAX_METERS; i++) {
        if (adx_meters[i].used == 0) {
            break;
        }
    }
    if (i == MAX_METERS) {
        return NULL;
    }
    ADXCRS_Lock();
    m = &adx_meters[i];
    m->maxnch = nch;
    for (i = 0; i < nch; i++) {
        m->input[i] = input[i];
        m->output[i] = output[i];
        m->pos[i] = 0;
    }
    m->stat = METER_STOPPED;
    m->count = 0;
    m->nch = nch;
    m->sfreq = METER_DEF_SFREQ;
    m->interval = METER_DEF_INTERVAL;
    m->step = METER_DEF_STEP;
    m->used = 1;
    ADXCRS_Unlock();
    return m;
}

void adx_meter_destroy(Meter m)
{
    if (m != NULL) {
        ADXCRS_Lock();
        memset(m, 0, sizeof(*m));
        ADXCRS_Unlock();
    }
}

Sint32 adx_meter_get_stat(Meter m)
{
    return m->stat;
}

void adx_meter_start(Meter m)
{
    Sint32 i;

    for (i = 0; i < m->maxnch; i++) {
        m->pos[i] = 0;
    }
    m->count = 0;
    m->stat = METER_ACTIVE;
}

void adx_meter_stop(Meter m)
{
    m->stat = METER_STOPPED;
}

void adx_meter_measure(Meter m)
{
    Sint32 windows, room, ready, n;
    register Sint32 i, j, read;
    register Sint16 *pcm;
    Sint32 nsample, peak;
    SJCK in, out;
    register Sint32 k, value;
    Peak *result;

    nsample = (Sint32)(m->sfreq * m->interval);
    for (i = 0; i < m->nch; i++) {
        n = SJ_GetNumData(m->input[i], SJ_LIN_DATA) / sizeof(Sint16);
        ready = n / nsample;
        room = SJ_GetNumData(m->output[i], SJ_LIN_FREE) / sizeof(Peak);
        windows = ready < room ? ready : room;
        for (j = 0; j < windows; j++) {
            peak = 0;
            read = 0;
            while (read < nsample) {
                n = (nsample - read) * sizeof(Sint16);
                m->input[i]->vtbl->GetChunk(m->input[i], SJ_LIN_DATA, n, &in);
                n = in.len / sizeof(Sint16);
                pcm = (Sint16 *)in.data;
                for (k = 0; k < n; k++) {
                    value = *pcm;
                    if (value < 0) {
                        value = -value;
                    }
                    if (value > peak) {
                        peak = value;
                    }
                    pcm++;
                }
                m->input[i]->vtbl->PutChunk(m->input[i], SJ_LIN_FREE, &in);
                read += n;
            }
            m->output[i]->vtbl->GetChunk(m->output[i], SJ_LIN_FREE,
                                         sizeof(Peak), &out);
            /* room counted space for this window's Peak, which rules an empty
             * chunk out. on an empty chunk, adx_meter_measure loops forever
             * here */
            if (out.len == 0) {
                for (;;) {
                }
            }
            result = (Peak *)out.data;
            result->peak = peak;
            result->start = m->pos[i];
            result->sfreq = m->sfreq;
            result->length = nsample;
            m->output[i]->vtbl->PutChunk(m->output[i], SJ_LIN_DATA, &out);
            m->pos[i] += nsample;
            m->count++;
        }
    }
}

void adx_meter_exec(Meter m)
{
    if (m->stat == METER_ACTIVE) {
        adx_meter_measure(m);
    }
}

void adx_meter_server(void)
{
    Sint32 i;

    Meter m;
    for (i = 0; i < MAX_METERS; i++) {
        m = &adx_meters[i];
        if (m->used == 1) {
            adx_meter_exec(m);
        }
    }
}

Sint32 adx_meter_get_pos(Meter m)
{
    return m->pos[0];
}

void adx_meter_set_sfreq(Meter m, Sint32 sfreq)
{
    m->sfreq = sfreq;
}

Sint32 adx_meter_get_sfreq(Meter m)
{
    return m->sfreq;
}

void adx_meter_set_interval(Meter m, float interval)
{
    m->interval = interval;
}

float adx_meter_get_interval(Meter m)
{
    return m->interval;
}

void adx_meter_set_step(Meter m, float step)
{
    m->step = step;
}

float adx_meter_get_step(Meter m)
{
    return m->step;
}
