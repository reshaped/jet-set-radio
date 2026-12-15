#include "collision/grid.h"

/* unlike GRID_QUERY's scans, this one covers the box between the segment's
 * ends. a face there must also pass segment_overlaps */
void segment_special(void *data)
{
    float x0, y0, z0, x1, y1, z1, swap;
    GridCell *grid = data;
    int min_x, max_x, max_z, z, min_z, x;
    GridHeight min_y;
    unsigned i;
    GridHeight max_y;
    unsigned short region;
    GridFace *entry;
    GridCell *cell;
    Face *face;

    x0 = segment_start->x;
    y0 = segment_start->y;
    z0 = segment_start->z;
    x1 = segment_end->x;
    y1 = segment_end->y;
    z1 = segment_end->z;
#ifdef NONMATCHING
    if (!grid_point_valid(x0, y0, z0) || !grid_point_valid(x1, y1, z1)) {
        return;
    }
#endif
    if (x0 > x1) {
        swap = x0;
        x0 = x1;
        x1 = swap;
    }
    if (y0 > y1) {
        swap = y0;
        y0 = y1;
        y1 = swap;
    }
    if (z0 > z1) {
        swap = z0;
        z0 = z1;
        z1 = swap;
    }

    min_x = floorf(x0);
    min_y = floorf(y0);
    min_z = floorf(z0);
    max_x = ceil(x1);
    max_y = ceil(y1);
    max_z = ceil(z1);
    SCAN_GRID(segment,
              segment_overlaps(segment_start, segment_end, &face->bounds))
}
