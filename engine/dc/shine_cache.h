#ifndef JGR_DC_SHINE_CACHE_H
#define JGR_DC_SHINE_CACHE_H

#include <stdint.h>
#include <shine/world.h>
#include <shine/geometry.h>
#include "shine_stage.h"

typedef struct {
    uint16_t sector, sectors, blocks, materials, stamp, header;
    uint32_t tag;
} ShineBank;

typedef struct {
    unsigned cell, offset;
} ShineVariant;

typedef struct {
    const ShineBank *banks;
    const uint16_t *offsets, *ids;
    const ShineVariant *variants;
    unsigned bank_count, cells, splits, sectors;
} ShineDistrict;

#include "shine_worlds_meta.inc"

typedef struct {
    unsigned count;
    uint16_t ids[SHINE_MAX_BANKS];
    uint16_t owner[SHINE_MAX_BANKS];
    /* Live Benten neon follows its cell even if it has no static bank. */
    const uint8_t *cells;
    unsigned cell_count;
} ShineSelection;

typedef struct {
    ShineWorldScene scene;
    const ShineWorldPos *centers;
    uint8_t *bound_lists;
    unsigned sector;
} ShineResident;

/* shine_world._mesh_range. The low bits select the placement group.
 * Both ordered spans are present even when one has zero meshes. */
enum {
    SHINE_PLACEMENT_MASK = 0x003ffffcU,
    SHINE_GROUP_MASK = 3U,
    SHINE_SPAN_MASK = 31U,
    SHINE_NEAR_SHIFT = 27U,
    SHINE_FAR_SHIFT = 22U
};

static inline int shine_mesh_ranges_valid(const ShineWorldCell *cells,
                                          unsigned count)
{
    for (unsigned i = 0; i < count;) {
        unsigned tag = cells[i].reserved;
        unsigned near_count = tag >> SHINE_NEAR_SHIFT;
        unsigned far_count = (tag >> SHINE_FAR_SHIFT) & SHINE_SPAN_MASK;
        unsigned n = near_count + far_count;
        if (!n || n > count - i ||
            (tag & SHINE_PLACEMENT_MASK) > 0x2e0000U - 16) {
            return 0;
        }
        for (unsigned j = 0; j < n; ++j, ++i) {
            if (cells[i].reserved != tag ||
                (cells[i].variant & 1U) != (j >= near_count)) {
                return 0;
            }
        }
    }
    return 1;
}

void shine_cache_forget_bindings(void);
int shine_cache_ready(const ShineDistrict *district,
                      const ShineSelection *selection);
void shine_cache_service_retiring(void);
enum {
    SHINE_PRELOAD_VIEW = 1,
    SHINE_PRELOAD_AREA,
    SHINE_PRELOAD_READY,
    SHINE_PRELOAD_DISTANT,
    SHINE_PRELOAD_ALTERNATE
};
/* One priority per bank. Zero marks a variant unused for this mission. */
void shine_preload_order(int stage, const ShineDistrict *district, int root,
                         uint8_t priority[SHINE_MAX_BANKS]);
unsigned shine_cache_preload_district(const ShineDistrict *district,
                                      const uint8_t *priority);
unsigned shine_cache_request(const ShineDistrict *district,
                             const ShineSelection *selection);
ShineResident *shine_cache_bank(unsigned id);
unsigned shine_select_meshes(int stage, unsigned cell,
                             const ShineResident *bank,
                             const ShineSphereView *view, uint16_t *ids);
int shine_has_neon(unsigned cell);
void draw_stage3_group4(int cell);
void shine_count_world(const ShineWorldStats *stats);
unsigned shine_submit(int stage, const ShineSelection *selection);
unsigned shine_submit_ex(int stage, const ShineSelection *selection,
                         int cover_tm);
void *shine_texture_list(int stage, unsigned group, unsigned slot);
#endif
