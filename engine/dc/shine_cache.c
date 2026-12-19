/* Streaming SHNW stage bank cache, CRC verification, and district preload. */
#if SHINE_SCENERY && (defined(DREAMCAST) || defined(SHINE_WORLD_TEST))
#include <string.h>
#include "archives/gdrom.h"
#include "task/attract_readiness.h"
#include "task/pool.h"

extern int gdFsSeek(GdFile *file, int sector, int origin);
extern int gdFsTell(GdFile *file);
extern int gdFsStopRd(GdFile *file);
extern int gdFsWaitCompleteReq(GdFile *file);
extern int gdFsGetNumRd(GdFile *file);
extern void syMallocStat(unsigned *total, unsigned *largest);
#include "shine_cache.h"

enum {
    SECTOR = GD_SECTOR_BYTES,
    HEAP_HEADER = 32,
#ifdef SHINE_WORLD_TEST
    REQUEST_SECTORS = 32,
#else
    REQUEST_SECTORS = 128,
#endif
    MAX_STALLED_POLLS = 300
};

/* Order complete banks by memory address. Never move or free the span
 * owned by an outstanding read until GDFS confirms retirement. */
static ShinePvrHeader headers[SHINE_MAX_HEADERS];
/* Each mesh owns at least one block. Its bank's stamp range has room for one
 * byte per mesh and stays fixed when the bank moves. */
static uint8_t bound_lists[SHINE_MAX_BLOCKS];
static uint16_t stamps[SHINE_MAX_BLOCKS];
static ShineResident resident[SHINE_MAX_BANKS];
static struct {
    const ShineDistrict *district;
    GdFile *file;
    unsigned char *data;
    unsigned capacity, count, offset;
    unsigned stalled, progress, retiring;
    unsigned checking, checked, crc;
    uint8_t bad[SHINE_MAX_BANKS];
    uint16_t order[SHINE_MAX_BANKS];
    unsigned first, end, read, remaining, pending;
} cache;

ShineResident *shine_cache_bank(unsigned id)
{
    return &resident[id];
}

void shine_cache_forget_bindings(void)
{
    memset(bound_lists, 0, sizeof bound_lists);
}

void shine_stage_unload(void)
{
    if (cache.file) {
        if (cache.pending) {
            int st = gdFsGetStat(cache.file);
            if ((st == GD_REQUEST_READ || st == GD_REQUEST_BUSY) &&
                gdFsStopRd(cache.file) != 0) {
                cache.retiring = 1;
                return;
            }
            cache.pending = 0;
        }
        gdFsClose(cache.file);
    }
    if (cache.data) {
        syFree(cache.data);
    }
    memset(&cache, 0, sizeof cache);
    memset(resident, 0, sizeof resident);
}

void shine_cache_service_retiring(void)
{
    if (cache.retiring) {
        shine_stage_unload();
    }
}

static unsigned district_bank_sectors(const ShineDistrict *d)
{
    unsigned sum = 0U;
    for (unsigned i = 0; i < d->bank_count; ++i) {
        sum += d->banks[i].sectors;
    }
    return sum;
}

static unsigned start(const ShineDistrict *d, unsigned required,
                      unsigned extra_reserve, unsigned limit)
{
    unsigned total, largest;
    if (!reserve_area_buffer()) {
        return SHNW_HEAP;
    }
    syMallocStat(&total, &largest);
    /* Leave room for free-block headers and runtime task allocations. */
    const unsigned reserve = TASK_HEAP_RESERVE + extra_reserve + HEAP_HEADER;
    const ShineBank *last = &d->banks[d->bank_count - 1];
    unsigned district = limit ? limit : district_bank_sectors(d);
    unsigned sectors = largest > reserve ? (largest - reserve) / SECTOR : 0;
    if (sectors < required || !sectors) {
        return SHNW_HEAP;
    }
    cache.capacity = sectors < district ? sectors : district;
    cache.data = syMalloc(cache.capacity * SECTOR);
    if (!cache.data) {
        return SHNW_HEAP;
    }
    cache.file = gdFsOpen("STAGECHK.AFS", NULL);
    int size;
    if (!cache.file || !gdFsGetFileSize(cache.file, &size) ||
        size < (int)((last->sector + last->sectors) * SECTOR)) {
        return SHNW_DISC;
    }
    cache.district = d;
    return 0;
}

static int attach(unsigned id, unsigned offset)
{
    const ShineBank *b = &cache.district->banks[id];
    const ShineWorldHeader *h = (const void *)(cache.data + offset * SECTOR);
    ShineResident *r = &resident[id];
    if (h->reserved[1] != b->tag || h->block_count != b->blocks ||
        h->material_count != b->materials || h->cell_count > SHINE_MAX_MESHES ||
        h->cell_count > b->blocks || h->total_bytes > b->sectors * SECTOR ||
        (h->reserved[0] & 3U) || h->reserved[0] > h->total_bytes ||
        h->total_bytes - h->reserved[0] !=
            h->cell_count * sizeof(ShineWorldPos) ||
        b->header > SHINE_MAX_HEADERS || b->stamp > SHINE_MAX_BLOCKS ||
        !shine_world_scene_open_sized(
            &r->scene, h, h->total_bytes, headers + b->header,
            SHINE_MAX_HEADERS - b->header, stamps + b->stamp,
            SHINE_MAX_BLOCKS - b->stamp)) {
        return 0;
    }
    if (!shine_mesh_ranges_valid(r->scene.cells, h->cell_count)) {
        return 0;
    }
    r->centers = (const void *)(r->scene.blob + h->reserved[0]);
    r->bound_lists = bound_lists + b->stamp;
    memset(r->bound_lists, 0, h->cell_count);
    r->sector = offset;
    return 1;
}

/* Match the builder's CRC32 over total_bytes with the tag set to zero.
 * Charge at most one completed read burst per picture, including when
 * a seek covers several banks. Never include sector padding. */
static uint32_t crc_bytes(uint32_t crc, const uint8_t *p, unsigned n)
{
    _Alignas(32) static uint32_t table[4][256];
    if (!table[0][1]) {
        for (unsigned i = 0; i < 256; ++i) {
            unsigned v = i;
            for (unsigned bit = 0; bit < 8; ++bit) {
                v = (v >> 1) ^ ((v & 1) ? 0xedb88320U : 0);
            }
            table[0][i] = v;
        }
        for (unsigned j = 1; j < 4; ++j) {
            for (unsigned i = 0; i < 256; ++i) {
                uint32_t v = table[j - 1][i];
                table[j][i] = table[0][v & 255U] ^ (v >> 8);
            }
        }
    }
    /* Sector starts, the tag and the data following it are word aligned.
     * Process four bytes in parallel, keeping the exact bytewise tail. */
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    for (; n >= 4U; n -= 4U, p += 4U) {
        uint32_t word;
        __builtin_memcpy(&word, __builtin_assume_aligned(p, 4), sizeof word);
        word ^= crc;
        crc = table[3][word & 255U] ^ table[2][(word >> 8) & 255U] ^
              table[1][(word >> 16) & 255U] ^ table[0][word >> 24];
    }
#endif
    while (n--) {
        crc = table[0][(crc ^ *p++) & 255] ^ (crc >> 8);
    }
    return crc;
}

static int check_burst(unsigned sectors)
{
    const uint8_t *p = cache.data + (cache.offset + cache.read) * SECTOR;
    while (sectors) {
        const ShineBank *b = cache.district->banks + cache.checking;
        const ShineWorldHeader *h = (const void *)(p - cache.checked * SECTOR);
        unsigned n = b->sectors - cache.checked;
        if (n > sectors) {
            n = sectors;
        }
        unsigned used = cache.checked * SECTOR;
        if (h->total_bytes <= (b->sectors - 1U) * SECTOR ||
            h->total_bytes > b->sectors * SECTOR ||
            h->total_bytes < sizeof(*h) || h->reserved[1] != b->tag) {
            return 0;
        }
        unsigned len = h->total_bytes - used;
        if (len > n * SECTOR) {
            len = n * SECTOR;
        }
        if (!used) {
            const unsigned tag = offsetof(ShineWorldHeader, reserved[1]);
            _Alignas(4) static const uint8_t zeros[4];
            cache.crc = crc_bytes(~0U, p, tag);
            cache.crc = crc_bytes(cache.crc, zeros, sizeof zeros);
            cache.crc = crc_bytes(cache.crc, p + tag + 4, len - tag - 4);
        } else {
            cache.crc = crc_bytes(cache.crc, p, len);
        }
        cache.checked += n;
        if (cache.checked == b->sectors) {
            if (~cache.crc != b->tag) {
                return 0;
            }
            ++cache.checking;
            cache.checked = 0;
        }
        p += n * SECTOR;
        sectors -= n;
    }
    return 1;
}

static unsigned bad_bank(unsigned id)
{
    cache.bad[id] = 1;
    cache.first = cache.end = cache.remaining = cache.pending = 0;
    resident[id].scene.blob = NULL;
    return SHNW_FORMAT;
}

static unsigned transfer(const uint8_t *wanted)
{
    if (cache.pending) {
        int status = gdFsGetStat(cache.file);
        unsigned bytes = gdFsGetNumRd(cache.file);
        if (status == GD_REQUEST_READ || status == GD_REQUEST_BUSY) {
            if (bytes > cache.progress) {
                cache.progress = bytes;
                cache.stalled = 0;
            }
            return ++cache.stalled > MAX_STALLED_POLLS ? SHNW_DISC
                                                       : SHNW_PENDING;
        }
        if (status != GD_REQUEST_COMPLETE || bytes != cache.pending * SECTOR ||
            gdFsTell(cache.file) !=
                (int)(cache.district->banks[cache.first].sector + cache.read +
                      cache.pending)) {
            cache.pending = 0;
            return SHNW_DISC;
        }
        if (!check_burst(cache.pending)) {
            return bad_bank(cache.checking);
        }
        cache.read += cache.pending;
        cache.remaining -= cache.pending;
        cache.pending = 0;
    }
    if (cache.remaining) {
        /* A turn can supersede this seek. Finish the accepted burst, but
         * issue no more reads for a run the new view doesn't need. */
        unsigned id = cache.first;
        while (id < cache.end && !wanted[id]) {
            ++id;
        }
        if (id == cache.end) {
            cache.first = cache.end = cache.remaining = 0;
            return 0;
        }
        int n = cache.remaining > REQUEST_SECTORS ? REQUEST_SECTORS
                                                  : cache.remaining;
        void *dest = cache.data + (cache.offset + cache.read) * SECTOR;
        int result = gdFsReqRd32(cache.file, n, dest);
        if (result > 0) {
            cache.pending = result;
            cache.progress = cache.stalled = 0;
        }
        if ((result && result != n) ||
            (!result && ++cache.stalled > MAX_STALLED_POLLS)) {
            return SHNW_DISC;
        }
        /* Zero means another handle owns the drive. Retry on the next picture.
         */
        return SHNW_PENDING;
    }
    for (unsigned id = cache.first; id < cache.end; ++id) {
        if (!attach(id, cache.offset)) {
            return bad_bank(id);
        }
        unsigned k = cache.count++;
        while (k && k < SHINE_MAX_BANKS &&
               resident[cache.order[k - 1]].sector > cache.offset) {
            cache.order[k] = cache.order[k - 1];
            --k;
        }
        cache.order[k] = id;
        cache.offset += cache.district->banks[id].sectors;
    }
    cache.first = cache.end = 0;
    return 0;
}

/* First fit in sector order. A+B -> B+C can place C directly over A. */
static int find_space(unsigned need)
{
    unsigned offset = 0;
    for (unsigned i = 0; i < cache.count; ++i) {
        unsigned id = cache.order[i];
        unsigned start = resident[id].sector;
        if (start - offset >= need) {
            break;
        }
        offset = start + cache.district->banks[id].sectors;
    }
    cache.offset = offset;
    return need <= cache.capacity - offset;
}

/* Reclaim space only under pressure. Previously visible banks can be reused
 * when the camera crosses back over a boundary. */
static int reclaim(const uint8_t *wanted, int pack)
{
    unsigned count = 0, used = 0;
    for (unsigned i = 0; i < cache.count; ++i) {
        unsigned id = cache.order[i];
        ShineResident *r = &resident[id];
        if (!wanted[id]) {
            r->scene.blob = NULL;
            continue;
        }
        unsigned sectors = cache.district->banks[id].sectors;
        if (pack && r->sector != used) {
            memmove(cache.data + used * SECTOR, r->scene.blob,
                    sectors * SECTOR);
            if (!attach(id, used)) {
                return 0;
            }
        }
        cache.order[count++] = id;
        used += sectors;
    }
    cache.offset = used;
    cache.count = count;
    return 1;
}

int shine_cache_ready(const ShineDistrict *d, const ShineSelection *s)
{
    if (cache.retiring || cache.district != d) {
        return 0;
    }
    for (unsigned i = 0; i < s->count; ++i) {
        if (!resident[s->ids[i]].scene.blob) {
            return 0;
        }
    }
    return 1;
}

static unsigned request(const ShineDistrict *d, const ShineSelection *s)
{
    uint8_t wanted[SHINE_MAX_BANKS] = {0};
    unsigned required = 0;
    for (unsigned i = 0; i < s->count; ++i) {
        wanted[s->ids[i]] = 1;
        required += d->banks[s->ids[i]].sectors;
    }
    if (required > d->sectors) {
        return SHNW_LIMIT;
    }
    if (cache.retiring || cache.district != d) {
        shine_stage_unload();
        if (cache.retiring) {
            return SHNW_PENDING;
        }
        unsigned status = start(d, required, 0U, 0U);
        if (status) {
            return status;
        }
    }
    if (cache.end) {
        unsigned status = transfer(wanted);
        /* A camera can turn back before the previous read finishes. */
        if (status == SHNW_PENDING && shine_cache_ready(d, s)) {
            return 0;
        }
        if (status) {
            return status;
        }
    }
    unsigned missing = 0, first = d->bank_count;
    for (unsigned i = 0; i < s->count; ++i) {
        unsigned id = s->ids[i];
        if (cache.bad[id]) {
            return SHNW_FORMAT;
        }
        if (!resident[id].scene.blob) {
            missing += d->banks[id].sectors;
            if (id < first) {
                first = id;
            }
        }
    }
    if (!missing) {
        return 0;
    }
    if (required > cache.capacity) {
        return SHNW_HEAP;
    }
    /* Adjacent sector-contiguous requested banks share a seek. Each transfer
     * yields the drive between bursts so area textures and sound stream. */
    cache.first = cache.checking = first;
    cache.read = cache.checked = 0;
    unsigned end = first;
    unsigned next_sector = d->banks[first].sector;
    while (end < d->bank_count && wanted[end] && !resident[end].scene.blob &&
           d->banks[end].sector == next_sector) {
        cache.remaining += d->banks[end].sectors;
        next_sector += d->banks[end].sectors;
        ++end;
    }
    if (!find_space(cache.remaining)) {
        reclaim(wanted, 0);
        /* Split a long read at bank boundaries before moving live data. */
        while (!find_space(cache.remaining)) {
            if (end == first + 1) {
                if (!reclaim(wanted, 1)) {
                    shine_stage_unload();
                    return SHNW_FORMAT;
                }
                break;
            }
            cache.remaining -= d->banks[--end].sectors;
        }
    }
    cache.end = end;
    if (gdFsSeek(cache.file, d->banks[first].sector, 0) < 0) {
        return SHNW_DISC;
    }
    return transfer(wanted);
}

unsigned shine_cache_preload_district(const ShineDistrict *d,
                                      const uint8_t *priority)
{
    if (!d || !d->bank_count) {
        return 0;
    }
    if (cache.district == d && !cache.retiring && !cache.end) {
        unsigned i = 0;
        while (i < d->bank_count && (!priority[i] || resident[i].scene.blob)) {
            ++i;
        }
        if (i == d->bank_count) {
            return 0;
        }
    }
    shine_stage_unload();
    if (cache.retiring) {
        return SHNW_PENDING;
    }
    if (!reserve_area_buffer()) {
        return SHNW_HEAP;
    }
    unsigned total_free = 0U, largest_free = 0U;
    syMallocStat(&total_free, &largest_free);
    unsigned active = 0, total_sectors = 0;
    for (unsigned i = 0; i < d->bank_count; ++i) {
        if (priority[i]) {
            total_sectors += d->banks[i].sectors;
            if (priority[i] != SHINE_PRELOAD_ALTERNATE) {
                active += d->banks[i].sectors;
            }
        }
    }
    if (active < d->sectors) {
        active = d->sectors;
    }
    if (active > total_sectors) {
        total_sectors = active;
    }
    /* Keep the full task reserve plus 96 KiB for a resident district.
     * Prefer the current mission over streaming a larger set of alternates.
     * Allow another 128 KiB of headroom on the streaming path. */
    const unsigned full_headroom = 224U * 1024U + HEAP_HEADER;
    unsigned limit = total_sectors;
    unsigned extra_reserve = 224U * 1024U;
    if (largest_free >= active * SECTOR + full_headroom) {
        extra_reserve = 224U * 1024U - TASK_HEAP_RESERVE;
        if (largest_free < total_sectors * SECTOR + full_headroom) {
            limit = active;
        }
    }
    unsigned status = start(d, 1, extra_reserve, limit);
    if (status) {
        if (status == SHNW_DISC) {
            shine_stage_unload();
        }
        return status;
    }
    uint8_t keep[SHINE_MAX_BANKS] = {0};
    unsigned spare = cache.capacity;
    for (unsigned rank = SHINE_PRELOAD_VIEW; rank <= SHINE_PRELOAD_ALTERNATE;
         ++rank) {
        for (unsigned i = 0; i < d->bank_count; ++i) {
            if (priority[i] == rank && d->banks[i].sectors <= spare) {
                keep[i] = 1;
                spare -= d->banks[i].sectors;
            }
        }
    }

    /* Preserve disc order within the selected set for sequential reads. */
    unsigned offset = 0;
    unsigned i = 0;
    while (i < d->bank_count) {
        if (!keep[i]) {
            ++i;
            continue;
        }
        unsigned run_first = i;
        unsigned run_sector = d->banks[i].sector;
        unsigned run_sectors = d->banks[i].sectors;
        ++i;
        while (i < d->bank_count && keep[i] &&
               d->banks[i].sector == run_sector + run_sectors) {
            run_sectors += d->banks[i].sectors;
            ++i;
        }
        if (gdFsSeek(cache.file, (int)run_sector, 0) < 0) {
            shine_stage_unload();
            return SHNW_DISC;
        }
        /* Another handle may own the drive. A rejected request must not
         * spin in gdFsRead while its owner needs the game loop to run. */
        int accepted = gdFsReqRd32(cache.file, (int)run_sectors,
                                   cache.data + offset * SECTOR);
        if (!accepted) {
            return 0;
        }
        if (accepted > 0) {
            cache.pending = (unsigned)accepted;
        }
        if (accepted != (int)run_sectors || gdFsWaitCompleteReq(cache.file) ||
            gdFsGetNumRd(cache.file) != (int)(run_sectors * SECTOR) ||
            gdFsTell(cache.file) != (int)(run_sector + run_sectors)) {
            shine_stage_unload();
            return SHNW_DISC;
        }
        cache.pending = 0;
        cache.offset = offset;
        cache.read = 0;
        cache.checking = run_first;
        cache.checked = 0;
        if (!check_burst(run_sectors)) {
            return bad_bank(cache.checking);
        }
        for (unsigned id = run_first; id < i; ++id) {
            if (!attach(id, offset)) {
                return bad_bank(id);
            }
            cache.order[cache.count++] = (uint16_t)id;
            offset += d->banks[id].sectors;
        }
    }
    cache.offset = offset;
    return 0;
}

__attribute__((noinline)) unsigned shine_cache_request(const ShineDistrict *d,
                                                       const ShineSelection *s)
{
    unsigned status = request(d, s);
    if (status == SHNW_DISC) {
        shine_stage_unload();
    }
    return status;
}
#endif
