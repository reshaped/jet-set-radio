#ifndef JGR_DC_SHINE_STAGE_H
#define JGR_DC_SHINE_STAGE_H

/* A sample can contain several paths. An incomplete list is never replayed
 * through the district renderer after direct TA submission. */
enum ShinePath {
    SHNW_DRAWN = 1,
    SHNW_PENDING = 2,
    SHNW_HEAP = 4,
    SHNW_DISC = 8,
    SHNW_FORMAT = 16,
    SHNW_TEXTURE = 32,
    SHNW_FULL = 64,
    SHNW_MISSING = 128,
    SHNW_LIMIT = 256,
    SHNW_EXIT = 512
};

#if SHINE_SCENERY && (defined(DREAMCAST) || defined(SHINE_WORLD_TEST))
/* Expand the roots through the live visibility table. NULL selects all cells.
 * Returns zero before any submission if the district path is needed. */
int shine_stage_draw(int stage, const int *roots, unsigned count);
void shine_stage_bind(unsigned group);
int shine_active_stage(void);
void shine_stage_unload(void);
void shine_stage_begin_picture(void);
unsigned shine_stage_path(void);
int shine_stage_baked_active(void);
int shine_stage_point_shadowed(float x, float y, float z);
#ifdef DREAMCAST
void shine_stage_work(unsigned *tested, unsigned *drawn, unsigned *positions,
                      unsigned *packets);
#endif
#endif
#endif
