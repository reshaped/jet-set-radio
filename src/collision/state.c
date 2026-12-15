#include "collision/query.h"

float capsule_end_radius, capsule_radius;
BoundingSphere *capsule_bounds;
Vec3 *capsule_points[2], *capsule_reference_point;
Capsule *query_capsule;
float sphere_radius;
BoundingSphere *sphere_bounds;
Sphere *query_sphere;
Vec3 *segment_end, *segment_start, *segment_direction;
BoundingSphere *segment_bounds;
Vec3 *segment_origin;
Segment *query_segment;
unsigned short query_tag, collision_tag;
Hit **query_hits, **collision_hits;
int query_id, collision_id;
