#include "timing.h"
#include "player/player.h"
#include "effect/player_effect_assets.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "object/route_guide.h"
#include "stages/group.h"
#include "motion/discrete.h"
#include "motion/mesh.h"
#include "save/models.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

void update_route_guide(Task *task)
{
    RouteGuide *route = (RouteGuide *)task;
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (!route->nodes || !player) {
        return;
    }
    route->position.previous = route->position.current;
    route->position.current = player->position;
    route->marker_mode = route_marker_mode();

    if (route->flags & ROUTE_REACHED) {
        if (++route->state_ticks > 5 * GAME_TICKS_PER_SECOND) {
            RouteTarget *target = ROUTE_TARGET(route, route->selected);
            int inside;
            if (route->marker_mode) {
                set_route_marker_mode(MARKER_DISMISS);
            }
            if (target->type == ROUTE_TARGET_AREA) {
                inside = inside_route_area(&route->position, target->points);
            } else {
                inside = 0;
            }
            if (!inside) {
                route->flags &= ~ROUTE_REACHED;
                route_guide_active = 0;
            }
        }
        return;
    }

    if (route->flags & ROUTE_GUIDING) {
        if (++route->state_ticks > 30 * GAME_TICKS_PER_SECOND &&
            !route->requested) {
            route->flags &= ~ROUTE_GUIDING;
            if (route->marker_mode) {
                set_route_marker_mode(MARKER_DISMISS);
            }
        } else if (select_route_target(route)) {
            route->flags |= ROUTE_REACHED;
            route->flags &= ~ROUTE_GUIDING;
            route->state_ticks = 0;
            route->marker_ticks = 0;
            route_guide_active = 1;
            if (route->marker_mode) {
                set_route_marker_mode(MARKER_SYMBOL);
            }
        } else if (route->marker_mode) {
            if (++route->marker_ticks >= 5 * GAME_TICKS_PER_SECOND) {
                if (route->marker_mode != MARKER_ARROW) {
                    set_route_marker_mode(MARKER_ARROW);
                }
            } else if (route->marker_mode != MARKER_GUIDE) {
                set_route_marker_mode(MARKER_GUIDE);
            }
        } else {
            route->marker_ticks = 0;
        }
        /* frame wraps at motion 2's length, though draw_route_guide draws
         * motion 37 at it */
        if (++route->frame >= player_effect_motions[2]->frames) {
            route->frame = 0;
        }
    } else if (route->requested) {
        route->flags |= ROUTE_GUIDING;
        route_guide_selection = -1;
        route->state_ticks = 0;
        route->marker_ticks = 0;
        select_route_target(route);
    }
    route->requested = 0;
    route->enemy_distance = ROUTE_REPORT_RANGE;
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

#define ROUTE(task) ((RouteGuide *)(task))
/* the arrow reaches out while a sphere of TARGET_RADIUS at the selected
 * target is in view within TARGET_VIEW_DISTANCE */
#define TARGET_RADIUS 10.0F
#define TARGET_VIEW_DISTANCE 300.0F

void draw_route_guide(Task *task)
{
    int i;
    RouteTarget *target;
    int j;
    float depth;

    if (!ROUTE(task)->nodes || !(ROUTE(task)->flags & ROUTE_GUIDING)) {
        return;
    }
    target = ROUTE(task)->targets;
    njControl3D(0);
    for (i = 0; i < ROUTE(task)->target_count; ++i, ++target) {
        RouteMarker *marker = target->markers;
        for (j = 0; j < (target->marker_count & 0xff); ++j, ++marker) {
            njPushMatrixEx();
            njTranslateEx(&marker->position);
            rotate_z(-marker->rotation.z);
            rotate_y(marker->rotation.y);
            rotate_x(-marker->rotation.x);
            njScaleEx(&marker->scale);
            draw_motion_frame(player_effect_models[37],
                              player_effect_motions[37], ROUTE(task)->frame,
                              MESH_SIMPLE);
            njPopMatrixEx();
        }
    }
    if (ROUTE(task)->paths) {
        njCnkEasyDrawObject(ROUTE(task)->paths);
    }

#ifdef NONMATCHING
    /* The arrow reads this transition on the next update. */
    if (port_is_midpoint()) {
        return;
    }
#endif
    if (ROUTE(task)->flags & ROUTE_AT_TARGET) {
        RouteTarget *current = ROUTE_TARGET(ROUTE(task), ROUTE(task)->selected);
        if (sphere_depth_visible(&current->position, TARGET_RADIUS,
                                 TARGET_VIEW_DISTANCE, &depth)) {
            if (!(ROUTE(task)->flags & ROUTE_TARGET_VISIBLE)) {
                set_route_marker_transition(MARKER_EXTEND);
                ROUTE(task)->flags |= ROUTE_TARGET_VISIBLE;
            }
        } else if (ROUTE(task)->flags & ROUTE_TARGET_VISIBLE) {
            set_route_marker_transition(MARKER_RETRACT);
            ROUTE(task)->flags &= ~ROUTE_TARGET_VISIBLE;
        }
    }
}
