#include <assert.h>
#include "collision/grid.h"

/* the shape each query's face callback reports */
#define QUERY_SEGMENT 0
#define QUERY_SPHERE 1
#define QUERY_CAPSULE 2

/* face i carries tag FIRST_TAG + i */
#define FIRST_TAG 10

static GridCell grid[GRID_BUCKETS * GRID_BUCKETS];
static Vec3 vertices[4];
static unsigned visits, segment_tests;
static int expected_shape;
Segment *query_segment;
Sphere *query_sphere;
Capsule *query_capsule;
BoundingSphere *segment_bounds, *sphere_bounds, *capsule_bounds;
Vec3 *segment_start, *segment_end;
unsigned short collision_tag;

/* this stand-in for the exact segment test passes a face only when its
 * bounds' max y is 12 */
int segment_overlaps(Vec3 *start, Vec3 *end, Bounds *bounds)
{
    assert(start == segment_start && end == segment_end);
    ++segment_tests;
    return bounds->max.y == 12;
}

/* each query visits the cells in the order cells lists them, so visit n
 * reaches face n */
static void visit(int shape, Vec3 *v, Face *face)
{
    assert(shape == expected_shape && visits < 4);
    assert(v == vertices + visits);
    assert(collision_tag == FIRST_TAG + visits && collision_tag == face->tag);
    ++visits;
}

void segment_face(Vec3 *v, Face *face)
{
    visit(QUERY_SEGMENT, v, face);
}
void sphere_face(Vec3 *v, Face *face)
{
    visit(QUERY_SPHERE, v, face);
}
void capsule_face(Vec3 *v, Face *face)
{
    visit(QUERY_CAPSULE, v, face);
}

int main(void)
{
    Segment line = {0};
    Sphere ball = {0};
    Capsule capsule = {0};
    BoundingSphere bounds = {{0.125F, 10, 4096.125F}, 0.25F};
    Vec3 start = {0.375F, 10.25F, 4096.375F}, end = {-0.125F, 9.75F, 4095.875F};
    Face faces[5] = {0};
    GridFace entries[4][6];
    unsigned i;
    /* the queries cover x cells -1 and 0 and z cells 31 and 32. both axes
     * wrap, so the four cells land in the table's four corner buckets. a
     * region keeps the bits above the bucket, z's in its high byte */
    unsigned cells[] = {1023, 992, 31, 0};
    unsigned regions[] = {0xff, 0, 0x1ff, 0x100};

    /* only entry 0 of each cell matches. entry 1 misses on mask, and 4 on
     * region. 2 lies above the query, and 3 below it. entry 5's face has
     * bounds that miss the query's */
    for (i = 0; i < 4; ++i) {
        GridFace *items = entries[i];
        faces[i].tag = FIRST_TAG + i;
        faces[i].bounds = (Bounds){{-2, 8, 4094}, {2, 12, 4098}};
        items[0] = (GridFace){vertices + i, faces + i, 9, 11, 2, regions[i]};
        items[1] = items[2] = items[3] = items[4] = items[5] = items[0];
        items[1].mask = 1;
        items[2].low = 12;
        items[3].high = 8;
        items[4].region ^= 1;
        items[5].face = &faces[4];
        grid[cells[i]] = (GridCell){items, 6};
    }
    query_segment = &line;
    query_sphere = &ball;
    query_capsule = &capsule;
    line.mask = ball.mask = capsule.mask = 2;
    segment_bounds = sphere_bounds = capsule_bounds = &bounds;
    segment_start = &start;
    segment_end = &end;

    segment_special(grid);
    assert(visits == 4 && segment_tests == 4);
#ifdef NONMATCHING
    /* the port skips a segment whose end lies at 2^31, outside int range */
    visits = segment_tests = 0;
    start.x = 0x1p31F;
    segment_special(grid);
    assert(!visits && !segment_tests);
    start.x = 0.375F;

    /* the port's GridHeight is an int, so heights past 16 bits still find
     * the faces. each cell keeps only entry 0, since this span also covers
     * entries 2 and 3 */
    for (i = 0; i < 4; ++i) {
        grid[cells[i]].count = 1;
    }
    start.y = 40000;
    end.y = -40000;
    segment_special(grid);
    assert(visits == 4 && segment_tests == 4);
    for (i = 0; i < 4; ++i) {
        grid[cells[i]].count = 6;
    }
    start.y = 10.25F;
    end.y = 9.75F;
#endif
    visits = 0;
    faces[3].bounds.max.y = 11;
    segment_special(grid);
    assert(visits == 3 && segment_tests == 8);
    visits = 0;
    expected_shape = QUERY_SPHERE;
    sphere_special(grid);
    assert(visits == 4);
    visits = 0;
    expected_shape = QUERY_CAPSULE;
    capsule_special(grid);
    assert(visits == 4);
#ifdef NONMATCHING
    /* a radius of 2^30 spans every region on both axes. the query then
     * visits each bucket once and matches any region */
    for (i = 0; i < 4; ++i) {
        grid[cells[i]].count = 0;
    }
    entries[0][0].region = 0xabcd;
    grid[cells[0]].count = 1;
    bounds.radius = 0x1p30F;
    visits = 0;
    capsule_special(grid);
    assert(visits == 1);

    /* a segment across every x region ignores a region's x byte but still
     * matches its z byte */
    expected_shape = QUERY_SEGMENT;
    visits = segment_tests = 0;
    start.x = -0x1p29F;
    end.x = 0x1p29F;
    segment_special(grid);
    assert(!visits && !segment_tests);
    entries[0][0].region = 0x00cd;
    segment_special(grid);
    assert(visits == 1 && segment_tests == 1);

    /* a radius of 2^31 takes the bounds outside int range, so the port
     * skips both queries */
    bounds.radius = 0x1p31F;
    visits = 0;
    capsule_special(grid);
    sphere_special(grid);
    assert(!visits);
#endif
    return 0;
}
