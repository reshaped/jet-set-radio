/* collision queries, and the trees, moving groups and grid they are tested
 * against */
#ifndef JGR_COLLISION_QUERY_H
#define JGR_COLLISION_QUERY_H

#include "collision/pool.h"

typedef struct {
    Vec3 center;
    float radius;
} BoundingSphere;

typedef struct {
    Vec3 min, max;
} Bounds;

/* the three queries. a query is tested only with faces, nodes and parts whose
 * mask shares a bit with its own. the hits it adds to a target's list carry
 * tag. bounds encloses the query, for the broad phase. a segment's direction is
 * the unit vector from start to end. a capsule's axis runs from first to
 * second */
typedef struct {
    Vec3 start, direction, end;
    unsigned short mask, tag;
    BoundingSphere bounds;
} Segment;

typedef struct {
    BoundingSphere bounds;
    unsigned short mask, tag;
} Sphere;

typedef struct {
    Vec3 first, second, reference_point;
    float radius;
    unsigned short mask, tag;
    BoundingSphere bounds;
} Capsule;

/* the low 16 bits of a Face's flags count its strip's triangles. the high 16
 * hold strip.h's STRIP_ flags. a strip of n triangles has n + 2 indices */
#define STRIP_TRIANGLE_COUNT 0xffff
#define STRIP_FLAGS 0xffff0000U

/* one triangle strip of a mesh, with bounds around its vertices. a query's
 * hit on it carries tag */
typedef struct {
    Bounds bounds;
    short *indices;
    unsigned flags;
    unsigned short mask, tag;
} Face;

typedef struct {
    Vec3 *vertices;
    Face *faces;
    unsigned short vertex_count, face_count;
} Geometry;

/* a group's copy of a mesh. each pose writes the vertex buffer that isn't
 * current_vertex_buffer, then makes it current. the other buffer keeps the
 * pose before, from which a hit measures its face's move. faces copy the
 * mesh's, with bounds for the current pose */
typedef struct {
    Vec3 *vertices[2];
    Face *faces;
    unsigned short vertex_count, face_count;
    int current_vertex_buffer;
} MovingGeometry;

/* a CollisionNode's type. a branch's child is the first of its child nodes,
 * which next links. the walks test a branch's bounds before its children. a
 * COLLISION_NODE_GEOMETRY node's child is a Geometry */
enum { COLLISION_NODE_BRANCH = 1, COLLISION_NODE_GEOMETRY = 5 };

typedef struct CollisionNode CollisionNode;
struct CollisionNode {
    unsigned short type, mask;
    void *child;
    CollisionNode *next;
    Bounds bounds;
};

/* a group's part for one model node. type and mask copy the node's, and
 * geometry is the mesh's copy, or null for a COLLISION_TRANSFORM node */
typedef struct {
    unsigned short type, mask;
    MovingGeometry *geometry;
    int reserved[4];
} CollisionPart;

/* a model posed for collision, with count parts, one for each node in
 * preorder. bounds encloses the faces of the current pose */
typedef struct {
    unsigned short mask, reserved;
    struct CollisionModel *model;
    CollisionPart *parts;
    unsigned count;
    Bounds bounds;
} CollisionGroup;

enum { BOX_BELOW, BOX_INSIDE, BOX_ABOVE };
typedef struct {
    unsigned x, y, z;
} BoxPlace;
typedef struct {
    Vec3 a, b;
    float radius;
} CapsuleBounds;

typedef struct {
    void *shape; /* a table of GridCells, as grid.h lays it out */
    int id;
} SpecialTarget;

/* init_collisions empties every pool without freeing its blocks. it must run
 * once, before any registration. clear_collisions frees the queues of
 * queries, trees, groups and bodies. its call to clear_special drops the
 * grid. check_collisions frees the hits */
void init_collisions(void);
void clear_collisions(void);
void clear_special(void);
#if defined(DREAMCAST) && defined(NONMATCHING)
void release_collisions(void);
#endif

/* these allocate a query with tag, which the free_ functions release. the
 * port returns null when memory runs out */
Segment *create_segment(int tag);
Sphere *create_sphere(int tag);
Capsule *create_capsule(int tag);
void free_segment(Segment *segment);
void free_sphere(Sphere *sphere);
void free_capsule(Capsule *capsule);

/* these copy a pose and mask into the query, and queue it for the next
 * check_collisions. that check lists the query's hits in *hits, which this
 * clears, and hits may be null. id is the querying task's ID. the check reads
 * the query itself, which must last until then. a query registered twice is
 * thus tested twice, in its last pose. the query must not be null, and id
 * must be below TASK_COUNT. the port queues nothing where either fails.
 * register_segment queues nothing where start equals end */
void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask);
void register_sphere(Sphere *sphere, BoundingSphere *bounds, Hit **hits, int id,
                     int mask);
/* a capsule's hit point is reference_point's projection onto the
 * triangle's plane */
void register_capsule(Capsule *capsule, Vec3 *reference_point, Vec3 *first,
                      Vec3 *second, float radius, Hit **hits, int id, int mask);
/* register_special makes shape the grid that the next check_collisions
 * tests, in place of any before. the grid keeps no hits, and the queries'
 * hits on it carry id. the port takes an id at TASK_COUNT or past as no
 * grid */
extern SpecialTarget special_target;
void register_special(void *shape, int id);

/* place gets point's place against box on each axis: BOX_BELOW its min,
 * BOX_ABOVE its max, or else BOX_INSIDE */
void classify_point(Vec3 *point, Bounds *box, BoxPlace *place);
void bound_capsule(CapsuleBounds *capsule, BoundingSphere *sphere);
void copy_bounds(BoundingSphere *from, BoundingSphere *to);
/* these return 0 only where the shape can't meet box, so a 1 can still be a
 * miss. bounds_overlap tests the cube around sphere. segment_overlaps
 * returns 0 when start and end lie beyond one face of bounds */
int bounds_overlap(BoundingSphere *sphere, Bounds *box);
int segment_overlaps(Vec3 *start, Vec3 *end, Bounds *bounds);

/* the test in hand: collision_ names its target, and query_ its query. a
 * side's _hits is the list its hits go to, or null. add_hits gives each list a
 * hit of type and distance. the hit on the target's list holds collision_data
 * with the query's tag and id. the hit on the query's holds query_data with
 * the target's */
extern unsigned short collision_tag;
extern int collision_id;
extern int query_id;
extern Hit **collision_hits;
extern Hit **query_hits;
extern unsigned short query_tag;
void add_hits(int type, float distance, void *query_data, void *collision_data);

/* the query in hand, as the face tests read it. the test_ functions point
 * these at its fields */
extern Segment *query_segment;
extern Vec3 *segment_origin;
extern Vec3 *segment_direction;
extern BoundingSphere *segment_bounds;
extern Vec3 *segment_start;
extern Vec3 *segment_end;
extern Sphere *query_sphere;
extern BoundingSphere *sphere_bounds;
extern float sphere_radius;
extern Capsule *query_capsule;
extern Vec3 *capsule_reference_point;
extern Vec3 *capsule_points[2];
extern BoundingSphere *capsule_bounds;
extern float capsule_radius;
extern float capsule_end_radius;

/* these test query with target, a tree's or a group's entry, or with the
 * grid at data. they skip a query while task_used[query->id] is set. the
 * caller sets collision_id and collision_hits for the target */
void test_segment_nodes(CollisionEntry *target, CollisionEntry *query);
void test_segment_group(CollisionEntry *target, CollisionEntry *query);
void test_segment_special(void *data, CollisionEntry *query);
void test_sphere_nodes(CollisionEntry *target, CollisionEntry *query);
void test_sphere_group(CollisionEntry *target, CollisionEntry *query);
void test_sphere_special(void *data, CollisionEntry *query);
void test_capsule_nodes(CollisionEntry *target, CollisionEntry *query);
void test_capsule_group(CollisionEntry *target, CollisionEntry *query);
void test_capsule_special(void *data, CollisionEntry *query);

/* these test the query in hand with a tree, a group's meshes or the grid at
 * data. they add a hit for each triangle it meets */
void segment_nodes(CollisionNode *node);
void segment_group(CollisionGroup *group);
void segment_special(void *data);
void sphere_nodes(CollisionNode *node);
void sphere_group(CollisionGroup *group);
void sphere_special(void *data);
void capsule_nodes(CollisionNode *node);
void capsule_group(CollisionGroup *group);
void capsule_special(void *data);

#endif
