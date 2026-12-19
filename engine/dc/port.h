/* the port's presentation state, and the functions that stand in for the
 * game's and Ninja's. tools/gcc.py renames some of the game's calls to the
 * port_ functions declared here. it renames none of engine/dc's, which reach
 * the game's and Ninja's own functions */
#ifndef DC_PORT_H
#define DC_PORT_H

#include "camera/view.h"
#include "task/task.h"
#include "draw/rectangle.h"
#include "draw/texture_buffer.h"
#include "midpoint.h"
#include "readout.h"
#include "wide.h"

typedef struct {
    int wide; /* nonzero draws the screen's pictures 16:9 */
    int smooth; /* nonzero lets a tick split when there's time */
    enum ReadoutPage page; /* the readout page shown, or READOUT_OFF */
    unsigned hold_ticks; /* ticks left in a hold, in which no tick splits */
    unsigned late; /* split ticks that took more than two vertical blanks */
    unsigned ticks; /* ticks run */
    unsigned pictures; /* pictures drawn, midpoint pictures included */
} Presentation;

extern Presentation presentation;

/* run a tick for the port's game_frame. while display_enabled, draw the
 * tick's final picture. main then starts that picture's render unless
 * render_enabled, and flips it while display_enabled. a split tick's midpoint
 * picture draws, renders and flips inside port_frame first. it returns 0, so
 * main's loop goes on */
int port_frame(void);

/* Run the hit scan now or finish it during the midpoint flip. */
void port_check_collisions(void);
void port_step_lights(void);
void port_draw_patrol_car(Task *task);
void port_draw_police_bike(Task *task);
void port_draw_sedan(Task *task);

/* the game's and the SDK's functions that engine/dc calls by their own names */
void begin_display(void);
void end_display(void);
void njRenderStart(void);
void njFlipFrameBuffer(void);
void njSetCamera(Camera *camera);
void njSetAspect(float x, float y);
void njSetWaitVsyncCount(int count);
unsigned syTmrGetCount(void);

/* call njSetCamera, with x squeezed by WIDE_X while wide_draw is set.
 * njSetCamera divides the focal distance by the x aspect, and projection
 * multiplies x by the aspect again. at WIDE_X during njSetCamera, the two would
 * cancel in x and enlarge y. so port_camera sets the aspect to 1 for
 * njSetCamera, and to WIDE_X after it */
void port_camera(Camera *camera);
/* call setup_view_cone, then divide view_tangent by WIDE_X while wide_draw is
 * set. the squeezed picture shows a view 1/WIDE_X times as wide. the wider
 * cone draws the meshes past the 4:3 edges. a patrol car, police bike
 * or sedan with ENEMY_STOP_REQUEST set departs once its draw finds it culled.
 * with the wider cone, it stays until it leaves the 16:9 view. view_secant
 * keeps its smaller 4:3 value, so sphere_depth_visible culls no more than
 * the wider cone would */
void port_cone(Camera *camera);
/* put back the view_tangent port_cone widened, so updates cull by the 4:3
 * cone */
void port_restore_cone(void);
/* draw as njDrawTexture, njDrawPolygon2D and njDrawSprite2D do. while
 * wide_draw is set, each squeezes the game's screen x about wide_anchor. it
 * squeezes a copy, and leaves the caller's data as it was. a quad or polygon
 * of four points that spans the screen edge to edge stays as it is. so does a
 * port_quad of any other vertex_count */
void port_quad(SpriteVertex *vertices, int vertex_count, int texture,
               int flags);
/* Share a header between adjacent sprites using the same texture.
 * Return zero before drawing if any sprite needs the full transform. */
int port_draw_sprite_batch(TextureList *textures, const SpriteList *list);
/* draw nothing for a null polygon or polygon->points, or for a vertex_count
 * below 1 or above 16. a positive polygon->count below vertex_count limits the
 * points drawn */
void port_polygon(Polygon2D *polygon, int vertex_count, float depth,
                  unsigned flags);
void port_sprite(TextureSprite *sprite, int frame, float depth, unsigned flags);

/* angle is in 1/65536 turns, and only its low 16 bits count */
float port_sin(int angle);
float port_cos(int angle);
float port_tan(int angle);
/* return the angle of (x, y) in 1/65536 turns, as atan2 measures it. x is
 * tested first, so the idle stick's (0, 0) gives ANGLE_QUARTER_TURN, as
 * game_angle does. the negative x axis gives ANGLE_HALF_TURN, even with y
 * -0. atan2 gives minus a half turn there */
int port_angle(float y, float x);
/* return the arc cosine of x in 1/65536 turns, truncated toward 0. x must
 * be from -1 to 1 */
int port_acos(float x);
/* return the square root of x by FSRRA, or 0 when x isn't positive. njSqrt,
 * which it stands in for, gives -sqrt(-x) for a negative x */
float port_sqrt(float x);
/* return 1 / sqrt(x) by FSRRA, or -1 / sqrt(-x) for a negative x, as
 * njInvertSqrt does. 0 gives 0 */
float port_inv_sqrt(float x);
float port_length(Vec3 *v);
float port_length_sqr(Vec3 *v);
float port_distance(Vec3 *a, Vec3 *b);
float port_horizontal(Vec3 *a, Vec3 *b);
/* return the distance from a to b, or 0 when its square is below
 * ZAM_SAME_POINT, as njDistanceP2P does */
float port_point_distance(Vec3 *a, Vec3 *b);
/* scale v to unit length and return its length before. a zero v stays zero
 * and gives 0 */
float port_unit(Vec3 *v);
float port_dot(Vec3 *a, Vec3 *b);
/* add src to dst. port_sub subtracts it */
void port_add(Vec3 *dst, Vec3 *src);
void port_sub(Vec3 *dst, Vec3 *src);
/* set out to a x b. out may be a or b. port_outer also returns the
 * product's length */
void port_cross(Vec3 *a, Vec3 *b, Vec3 *out);
float port_outer(Vec3 *a, Vec3 *b, Vec3 *out);

/* a move this far or farther in one tick, in world units, is a cut. a task
 * that moves so far keeps its matrix in the midpoint picture. a camera that
 * does holds the tick */
#define CUT_DISTANCE 120.0F
Vec3 port_halfway(Vec3 a, Vec3 b);
/* return the angle halfway from a to b the short way, in 1/65536 turns. a
 * half turn apart, it goes the negative way, and an odd difference rounds
 * toward a. the angle it returns is right modulo a turn, and can fall outside
 * a short */
int port_half_angle(int a, int b);

/* snapshot each drawn task's matrix and each skater's pose, before
 * update_game. the snapshot replaces the last one */
void port_capture(void);
/* after update_game, blend each matrix and pose halfway from the snapshot to
 * the current tick's. call it at most once a capture. the midpoint picture's
 * draw must not write the blended poses' keys, as some are the game's */
void port_midpoint(void);
/* put back the matrices and poses port_midpoint changed. call it after the
 * midpoint picture's draw, before the final picture's draw or the next
 * capture */
void port_restore(void);

#endif
