/* each draw sets a default view and a screen centered at x, y. the default
 * view holds the marker fixed on the screen. afterward the draw centers the
 * screen at CENTER_X, CENTER_Y again and asks for the camera's view back */
#include "motion/motion.h"
#include "motion/angles.h"
#include "draw/ninja_state.h"
#include "object/route_marker.h"
#include "draw/matrix.h"
#include "draw/screen.h"
#include "task/draw.h"

#define SCREEN_DISTANCE 415
#define CENTER_X 320
#define CENTER_Y 240
#define ARROW_SCALE 0.03F
#define SYMBOL_SCALE 0.04F

typedef struct {
    float matrix[4][4];
    Vec3 position, direction;
    int roll;
    Vec3 absolute_position, absolute_direction;
    int absolute_roll;
} View;

void njInitView(View *view);
void njSetView(View *view);

void draw_marker_arrow(RouteMarkerTask *marker, float x, float y, float z)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];

    find_task(TASK_PLAYER);
    init_game_screen(&screen, SCREEN_DISTANCE, x, y);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njCnkSetSimpleLight(1, 1, 1);
    njCnkSetSimpleLightIntensity(1, 1);
    njCnkSetSimpleLightColor(1, 1, 1);
    njPushMatrix(0);
    njTranslate(0, marker->offset.x, marker->offset.y, marker->offset.z);
    njRotateY(0, -marker->rotation.y);
    njRotateX(0, -marker->rotation.x);
    njScale(0, ARROW_SCALE, ARROW_SCALE, ARROW_SCALE);
    marker->arrow->rotation.x = ANGLE_QUARTER_TURN;
    njCnkSimpleDrawMotion(marker->arrow, marker->motion, marker->frame);
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, SCREEN_DISTANCE, CENTER_X, CENTER_Y);
    njSetScreen(&screen);
    request_camera_restore();
}

void draw_marker_symbol(RouteMarkerTask *marker, float x, float y, float z)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];

    init_game_screen(&screen, SCREEN_DISTANCE, x, y);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 1);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    if (marker->symbol) {
        njTranslate(0, 0, 0, z);
        njScale(0, SYMBOL_SCALE, SYMBOL_SCALE, SYMBOL_SCALE);
        if (marker->symbol_motion) {
            njCnkEasyDrawMotion(marker->symbol, marker->symbol_motion,
                                marker->symbol_frame);
        } else {
            njCnkEasyDrawObject(marker->symbol);
        }
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, SCREEN_DISTANCE, CENTER_X, CENTER_Y);
    njSetScreen(&screen);
    request_camera_restore();
}
