#ifndef JGR_COLLISION_GRID_H
#define JGR_COLLISION_GRID_H

#include "runtime.h"
#include "collision/strip.h"

/* the grid cuts X and Z into cells of 1 << GRID_CELL_SHIFT units. a cell's
 * bucket is the low GRID_BUCKET_BITS bits of its X and Z. the table of
 * GRID_BUCKETS by GRID_BUCKETS buckets thus repeats across the stage. a face's
 * region keeps the next GRID_REGION_BITS bits of each, to tell the repeats
 * apart */
#define GRID_CELL_SHIFT 7
#define GRID_BUCKET_BITS 5
#define GRID_BUCKETS (1 << GRID_BUCKET_BITS)
#define GRID_BUCKET_MASK (GRID_BUCKETS - 1)
#define GRID_REGION_BITS 8
#define GRID_REGIONS_PER_AXIS (1 << GRID_REGION_BITS)
#define GRID_REGION_MASK ((GRID_REGIONS_PER_AXIS - 1) << GRID_BUCKET_BITS)

/* a face's entry in a bucket. low and high bound its y */
typedef struct {
    Vec3 *vertices;
    Face *face;
    short low, high;
    unsigned short mask, region;
} GridFace;

typedef struct {
    GridFace *faces;
    unsigned count;
} GridCell;

#ifdef NONMATCHING
#include "motion/math.h"

/* a query's lowest and highest y. the port keeps them in an int. the
 * original keeps them in a short, as GridFace keeps low and high */
typedef int GridHeight;

/* 2^31. past it, a float's conversion to int is undefined */
#define GRID_INT_LIMIT 0x1p31F

static inline int grid_point_valid(float x, float y, float z)
{
    return finite_float(x) && finite_float(y) && finite_float(z) &&
           x >= -GRID_INT_LIMIT && x < GRID_INT_LIMIT && y >= -GRID_INT_LIMIT &&
           y < GRID_INT_LIMIT && z >= -GRID_INT_LIMIT && z < GRID_INT_LIMIT;
}

/* the port skips a query whose box isn't finite and within GRID_INT_LIMIT of
 * 0. the conversions to int below need such a box */
static inline int grid_bounds_valid(const BoundingSphere *bounds)
{
    Vec3 p = bounds->center;
    float r = bounds->radius;
    return r >= 0 && grid_point_valid(p.x - r, p.y - r, p.z - r) &&
           grid_point_valid(p.x + r, p.y + r, p.z + r);
}

/* the port's region mask for one axis, whose regions repeat every
 * GRID_BUCKETS * GRID_REGIONS_PER_AXIS cells. it returns
 * GRID_REGIONS_PER_AXIS - 1, the region bits a face must match. a span from
 * first to *last over a whole repeat returns 0 instead, so any region
 * matches. *last then shrinks to one table's width, and the scan visits each
 * bucket once */
static inline unsigned grid_region_mask(int first, int *last)
{
    if (*last - first >= GRID_BUCKETS * GRID_REGIONS_PER_AXIS - 1) {
        *last = first + GRID_BUCKETS - 1;
        return 0;
    }
    return GRID_REGIONS_PER_AXIS - 1;
}

#define GRID_REGIONS                                                           \
    unsigned region_mask =                                                     \
        grid_region_mask(min_x, &max_x) |                                      \
        (grid_region_mask(min_z, &max_z) << GRID_REGION_BITS)
#define GRID_MATCH(a, b) ((((a) ^ (b)) & region_mask) == 0)
#else
#define GRID_REGIONS
#define GRID_MATCH(a, b) ((a) == (b))
typedef short GridHeight;
#define grid_bounds_valid(bounds) 1
#endif

/* the scan of shape##_special over min_x to max_x and min_z to max_z. it
 * takes those in world units and shifts them to cells. the caller declares
 * the locals GRID_QUERY does. a face in those cells goes to shape##_face
 * where it passes five tests. it shares a mask bit with the query, and
 * overlaps min_y to max_y. its region matches the cell's, so it lies in this
 * repeat of the table. its bounds meet shape##_bounds, and filter holds.
 * shape##_face finds collision_tag set to the face's tag. a region packs Z's
 * bits in the high byte and X's in the low */
#define SCAN_GRID(shape, filter)                                               \
    min_z >>= GRID_CELL_SHIFT;                                                 \
    max_z >>= GRID_CELL_SHIFT;                                                 \
    min_x >>= GRID_CELL_SHIFT;                                                 \
    max_x >>= GRID_CELL_SHIFT;                                                 \
    GRID_REGIONS;                                                              \
    for (z = min_z; z <= max_z; ++z) {                                         \
        for (x = min_x; x <= max_x; ++x) {                                     \
            cell = &grid[((z & GRID_BUCKET_MASK) << GRID_BUCKET_BITS) +        \
                         (x & GRID_BUCKET_MASK)];                              \
            region = ((z & GRID_REGION_MASK)                                   \
                      << (GRID_REGION_BITS - GRID_BUCKET_BITS)) |              \
                     ((x & GRID_REGION_MASK) >> GRID_BUCKET_BITS);             \
            if (cell->faces) {                                                 \
                entry = cell->faces;                                           \
                for (i = 0; i < cell->count; ++entry, ++i) {                   \
                    if ((query_##shape->mask & entry->mask) &&                 \
                        max_y >= entry->low && min_y <= entry->high &&         \
                        GRID_MATCH(region, entry->region)) {                   \
                        face = entry->face;                                    \
                        if (bounds_overlap(shape##_bounds, &face->bounds) &&   \
                            (filter)) {                                        \
                            collision_tag = face->tag;                         \
                            shape##_face(entry->vertices, face);               \
                        }                                                      \
                    }                                                          \
                }                                                              \
            }                                                                  \
        }                                                                      \
    }

/* define shape##_special, which scans the cells under shape##_bounds' box */
#define GRID_QUERY(shape)                                                      \
    void shape##_special(void *data)                                           \
    {                                                                          \
        GridCell *grid = data;                                                 \
        int min_x, max_x, max_z, z, min_z, x;                                  \
        GridHeight min_y;                                                      \
        unsigned i;                                                            \
        unsigned short region;                                                 \
        GridHeight max_y;                                                      \
        GridFace *entry;                                                       \
        GridCell *cell;                                                        \
        Face *face;                                                            \
        if (!grid_bounds_valid(shape##_bounds))                                \
            return;                                                            \
        min_x = floorf(shape##_bounds->center.x - shape##_bounds->radius);     \
        min_y = floorf(shape##_bounds->center.y - shape##_bounds->radius);     \
        min_z = floorf(shape##_bounds->center.z - shape##_bounds->radius);     \
        max_x = ceil(shape##_bounds->center.x + shape##_bounds->radius);       \
        max_y = ceil(shape##_bounds->center.y + shape##_bounds->radius);       \
        max_z = ceil(shape##_bounds->center.z + shape##_bounds->radius);       \
        SCAN_GRID(shape, 1)                                                    \
    }

#endif
