#ifndef JGR_DC_TRAFFIC_H
#define JGR_DC_TRAFFIC_H

struct Mesh;
struct SpawnTask;

/* The rig and key indices live exactly as long as the Shibuya archive. */
void bind_traffic(void);
void reset_traffic(void);

/* Other rigs and the last-to-first interval use the full key walker. */
void draw_spawn_motion(const struct SpawnTask *child);

/* Consecutive rigid parts can share a header when their material, texture
 * and effective flags match. The near model forces alpha on every strip. */
int traffic_part_match(const struct Mesh *mesh, const struct Mesh *first,
                       int force_alpha);
/* Start reuse at zero. Pass the result to the next compatible part while
 * only the matrix changes. */
int traffic_part_draw(struct Mesh *mesh, int reuse);

#endif
