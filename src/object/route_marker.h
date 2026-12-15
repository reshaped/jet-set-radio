#ifndef JGR_ROUTE_MARKER_H
#define JGR_ROUTE_MARKER_H

#include "task/task.h"
#include "motion/motion.h"

/* what the marker draws: MARKER_SYMBOL the symbol, MARKER_ARROW the arrow,
 * and MARKER_DEFAULT and MARKER_GUIDE both. a marker in MARKER_INACTIVE or
 * MARKER_DISMISS deletes itself the next time it draws */
enum MarkerMode {
    MARKER_DEFAULT,
    MARKER_GUIDE,
    MARKER_SYMBOL,
    MARKER_ARROW,
    MARKER_INACTIVE,
    MARKER_DISMISS,
    MARKER_MODE_COUNT
};

/* where the arrow sits: fixed at its HUD place, or tracking out toward the
 * marker. MARKER_RETRACT and MARKER_EXTEND slide it between the two over 40
 * ticks */
enum MarkerTransition {
    MARKER_FIXED,
    MARKER_TRACKING,
    MARKER_RETRACT,
    MARKER_EXTEND
};

enum MarkerState { MARKER_IDLE, MARKER_ANIMATE, MARKER_HOLD };

typedef struct {
    Task task;
    int state;
    Vec3 position;
    float distance;
    Vec3 offset;
    Angles desired_rotation, rotation;
    float frame, symbol_frame;
    Model *arrow, *symbol;
    KeyMotion *motion, *symbol_motion;
    int reserved;
    unsigned mode;
    int visible, transition;
} RouteMarkerTask;

extern Model *game_route_arrow, *game_route_symbol;
extern KeyMotion *game_route_arrow_motion, *game_route_symbol_motion;

/* each mode's symbol model and motion, but MARKER_DEFAULT's, which are
 * game_route_symbol and its motion. an entry points at the slot that holds
 * one, or is null */
extern Model **route_marker_models[MARKER_MODE_COUNT];
extern KeyMotion **route_marker_motions[MARKER_MODE_COUNT];

/* the marker task, created under parent if there is none. null when there
 * is none and parent is null */
Task *create_route_marker(Task *parent);
/* draw the arrow or the symbol on a screen centered at x, y. the symbol
 * stands at depth z, and the arrow ignores z */
void draw_marker_arrow(RouteMarkerTask *marker, float x, float y, float z);
void draw_marker_symbol(RouteMarkerTask *marker, float x, float y, float z);
/* return the marker's direction from the skater in XZ, in 1/65536 turns
 * from the camera's. return 0 without a TASK_PLAYER or TASK_CAMERA task, or
 * with the marker right above or below the skater */
int route_marker_angle(RouteMarkerTask *marker);
void position_route_marker(RouteMarkerTask *marker);
void turn_route_marker(RouteMarkerTask *marker);
/* show the marker at x, y, z in mode, and start its symbol's motion over.
 * without a marker it creates one under the stage run task. a mode whose
 * slot is null shows no symbol. return 0 for a mode past MARKER_DISMISS or
 * when there is still no marker, and 1 otherwise. mode must not be negative:
 * the original reads before route_marker_models for one, where the port
 * returns 0 */
int show_route_marker(int mode, float x, float y, float z);
/* as show_route_marker, for the marker where it stands. it creates none. a
 * mode whose slot is null keeps the marker's symbol */
int set_route_marker_mode(int mode);
/* the marker's mode, or -1 without a marker */
int route_marker_mode(void);
/* move the marker to x, y, z, and return 1. return 0 without a marker */
int move_route_marker(float x, float y, float z);
/* set the marker's MarkerTransition, and return 1. return 0 without a
 * marker */
int set_route_marker_transition(int transition);

#endif
