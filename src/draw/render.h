#ifndef JGR_RENDER_H
#define JGR_RENDER_H

#include "textures/texture.h"
#include "camera/view.h"

enum { RENDER_ENABLED = 1 };

typedef struct RenderTask RenderTask;
struct RenderTask {
    int id;
    RenderTask *next;
};

typedef struct {
    unsigned flags;
    unsigned reserved[2];
    int width, height;
    unsigned reserved_surface[14];
    TextureList textures;
    Camera camera;
} RenderTarget;

#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>
#undef UV
typedef NJS_SCREEN RenderScreen;
typedef NJS_POLYGON_VTX PolygonVertex;
#else
typedef struct {
    float dist, w, h, cx, cy;
} RenderScreen;

typedef struct {
    float x, y, z;
    unsigned col;
} PolygonVertex;
#endif

/* set exit_requested unless the disc's table of contents reads and
 * 1ST_READ.BIN lies at frame address 500000 or beyond */
void check_game_disc(void);
/* load the loading screen's texture from the disc and show it. the Japanese
 * and European programs load the language's file. a failed load shows
 * nothing */
void draw_loading_screen(void);
/* begin_display turns the color clamp on for the frame's draw, where the
 * display task has set one. end_display turns it off */
void begin_display(void);
void end_display(void);

/* Ninja's screen, and its strip of colored vertices in screen pixels. the
 * strip is translucent where trans is nonzero */
void njSetScreen(RenderScreen *screen);
void njDrawPolygon(PolygonVertex *vertices, int count, int trans);

/* the texture submit_frame draws into. it sets the target's camera unless
 * the list names TASK_CAMERA */
extern RenderTarget render_target;
/* the head of the list of tasks submit_frame draws, by ID. a negative ID
 * draws nothing. any other must be a live task's: submit_frame doesn't check
 * what find_task returns */
extern RenderTask render_tasks;
int render_has_camera_task(void);
void submit_frame(void);
int render_enabled(void);

#endif
