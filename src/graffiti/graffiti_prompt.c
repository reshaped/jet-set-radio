#include "motion/motion.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "graffiti/graffiti_prompt.h"
#include "task/draw.h"
#include "textures/texture.h"
#include "hud/digits.h"

enum { PROMPT_CAMERA_ANGLE = 5 * ANGLE_FULL_TURN / 360 };
/* a gesture's model is drawn MODEL_DISTANCE away, with its depth offset by
 * MODEL_DEPTH_OFFSET. its image is shifted by its position less the screen
 * point MODEL_ORIGIN_X, MODEL_ORIGIN_Y */
#define MODEL_DISTANCE 1000.9F
#define MODEL_DEPTH_OFFSET 1000
#define MODEL_ORIGIN_X 320
#define MODEL_ORIGIN_Y 282

void draw_graffiti_prompt(GraffitiPrompt *prompt)
{
    Camera camera;
    int i;

    if (queue_disabled) {
        return;
    }
    if (!show_graffiti_hud((Player *)prompt->task.parent)) {
        return;
    }
    njPushMatrixEx();
    njInitCamera(&camera);
    njSetCameraAngle(&camera, PROMPT_CAMERA_ANGLE);
    njSetCamera(&camera);
    njCnkSetEasyLight(0, 0, 1);
    njCnkSetEasyLightColor(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njControl3D(0);
    njSetTexture(&game_01_set_000);
    for (i = 0; i < prompt->count; i++) {
        Model *model;
        Motion *motion;
        float frame, scale, drop, bob;

        model = prompt->items[i].model;
        motion = prompt->items[i].motion;
        frame = prompt->items[i].frame;
        scale = prompt->items[i].scale;
        bob = prompt->items[i].bob;
        drop = prompt->items[i].drop;
        if (model) {
            njPushMatrixEx();
            translate(0, 0, -MODEL_DISTANCE);
            scale_matrix(scale, scale, scale);
            if (motion) {
                draw_easy_motion_offset(
                    model, motion, frame,
                    prompt->items[i].position.x - MODEL_ORIGIN_X,
                    prompt->items[i].position.y - MODEL_ORIGIN_Y + bob + drop,
                    MODEL_DEPTH_OFFSET);
            } else {
                draw_easy_model_offset(
                    model, prompt->items[i].position.x - MODEL_ORIGIN_X,
                    prompt->items[i].position.y - MODEL_ORIGIN_Y + bob + drop,
                    MODEL_DEPTH_OFFSET);
            }
            njPopMatrixEx();
            if (prompt->draw_points) {
                draw_centered_digits(prompt->items[i].position.x,
                                     prompt->items[i].position.y + drop,
                                     prompt->items[i].position.z,
                                     prompt->items[i].points, 1, DIGITS_POINTS);
            }
        }
    }
    njPopMatrixEx();
    request_camera_restore();
}
