#ifndef DC_RENDER_H
#define DC_RENDER_H

/* The SDK modifier path tests a fixed vertex list against the viewport. */
int scenery_modifier_visible(const int *vertices, float scale_x, float scale_y);

/* Project both shadow rings. NULL requests the general clipper. The next
 * projection or draw consumes the scratch buffer. */
struct Mesh;
typedef struct ProjectedShadow ProjectedShadow;
ProjectedShadow *shadow_project_extrusion(const float *points, int count,
                                          const float *light, float length);
/* Draw a joint from its fixed strips. Keep the points and light live.
 * Scratch space holds six short indices per source face. A zero result
 * asks for shadow_faces. */
int shadow_draw_mesh_contour(ProjectedShadow *shadow, const struct Mesh *mesh,
                             short *indices);
/* After near clipping, expand the same connectivity to the shadow_faces
 * format for the general modifier path. Zero requests the strip decoder. */
int shadow_clipped_faces(const struct Mesh *mesh, unsigned count,
                         const float *points, const float *light,
                         short *indices);
/* Consume shadow_faces pairs (near and far caps, then two triangles per
 * silhouette edge). Drop offscreen far caps. Zero leaves indices intact. */
int shadow_draw_extrusion(ProjectedShadow *shadow, short *indices, int faces);

/* Defer one skater's shadow while the stage draws. A successful begin
 * pairs with use just before drawing the shadow and end just after it. */
int shadow_ground_begin(void);
void shadow_ground_use(void);
void shadow_ground_end(void);

/* The opaque list writes straight to the TA in this display view. */
int opaque_list_direct(void);
/* Close the opaque stream before drawing deferred shadows. */
void opaque_list_close(void);

/* Bind the main skater's fixed geometry at spawn. Draw only the selected
 * body between begin and end, after any accessories have finished. */
struct Model;
/* The live player view has no paired caster for the rest of this picture. */
int skater_opaque_allowed(const struct Model *model);
int actors_opaque_allowed(void);
int toon_shadowed(void);
void skater_bodies_prepare(const struct Model *skating,
                           const struct Model *graffiti);
void skater_receiver_begin(const struct Model *model);
void skater_receiver_end(void);

/* Start a translucent sprite strip. Consecutive sprites on this texture
 * can share the header if both texture selectors chose the same bank. */
void *sprite_batch_begin(int page, int *shared, unsigned *count);
void sprite_batch_end(void *next);
void *hw_sprites_begin(int page, unsigned flat_argb, unsigned *count);
void *hw_sprite_emit(void *sq, float l, float t, float r, float b, float z,
                     float u0, float v0, float u1, float v1);
void hw_sprites_end(void *sq);

/* Draw a graffiti target, omitting clear paint but keeping the tile below it
 * and both material changes. */
void graffiti_target_draw(struct Model *target);

/* Emit a depth-adjusted Easy or Simple joint with the current pose.
 * A zero result requests the original split mesh walk. */
int draw_depth_joint(struct Mesh *mesh, float depth, int simple);

#endif
