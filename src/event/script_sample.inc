#include "player/player_pose_call.h"
#include "event/script_motion.h"
#include "event/script_effect_table.h"

typedef struct {
    int keys;
    int *iparam;
    float *fparam;
} Spline;

void njBezierSpline(float *, float *, Spline *, float);

void SAMPLE(SKATER *skater)
{
    if (BLENDING(skater)) {
        Vec3 *curve = CURVE(skater->motion_id);
        if (curve) {
            Vec3 point;
            Spline attr;
            int count = SCRIPT_CURVE_POINTS;
            float weight;

            attr.iparam = &count;
            njBezierSpline(&curve->x, &point.x, &attr,
                           skater->frame / skater->blend_frames);
            weight = point.x;
            MIX_PLAYER_POSE(skater, skater->pose, skater->previous,
                            skater->previous_frame, skater->motion, 0.0F,
                            weight, pop_motion);
        } else {
#ifdef __MWERKS__
            /* the original calls bake_mix directly, and divides frame by
             * blend_frames in the call's delay slot */
            push_motion(skater->motion);
            ((MixRegisters)bake_mix)(skater->model, skater->pose, 0,
                                     skater->previous, skater->previous_frame,
                                     0.0F,
                                     skater->frame / skater->blend_frames);
            pop_motion();
#else
            bake_mix(skater->model, skater->pose, 0, skater->previous,
                     skater->previous_frame, skater->motion, 0.0F,
                     skater->frame / skater->blend_frames);
#endif
        }
    } else {
        copy_motion_frame(skater->model, skater->pose, 0, skater->motion,
                          skater->frame);
    }
}
