#include "timing.h"
#include "draw/chunk_light.h"
#include "draw/ninja_state.h"
#include "event/demo_sequence.h"
#include "draw/matrix.h"
#include "motion/key_draw.h"

void draw_demo_item(DemoItem *item, DemoLights *lights, float frame)
{
    DemoMotion *motion = item->motion;
    Model *object = item->object;
    TextureList *textures = item->textures;
    if (motion && frame >= motion->frames + -MOTION_STEP) {
#ifdef NONMATCHING
        if (motion->frames <= 0) {
            frame = 0.0F;
        } else if (item->flags & DEMO_ITEM_LOOP) {
            int index = (int)floorf(frame);
            float fraction = njFraction(frame);
            frame = (float)(index % motion->frames);
            frame += fraction;
        } else {
            frame = motion->frames + -MOTION_STEP;
        }
#else
        if (item->flags & DEMO_ITEM_LOOP) {
            int index = (int)floorf(frame);
            float fraction = njFraction(frame);
            frame = (int)(index % motion->frames);
            frame += fraction;
        } else {
            frame = motion->frames + -MOTION_STEP;
        }
#endif
    }
    if (item->flags & DEMO_ITEM_SIMPLE) {
        demo_simple_light(lights);
    } else if (item->flags & DEMO_ITEM_LIT) {
        demo_secondary_light(lights);
    } else {
        demo_easy_light(lights);
    }
    if (textures) {
        if (item->flags & DEMO_ITEM_CAPTURE_MASK) {
            njSetTexture(get_demo_textures(item));
        } else {
            njSetTexture(textures);
        }
    }
    njPushMatrixEx();
    if (motion) {
        if (item->flags & DEMO_ITEM_EASY) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            njCnkEasyDrawMotion(item->object, item->motion, frame);
        } else if (item->flags & DEMO_ITEM_LIT) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            draw_key_motion(item->object, item->motion, frame);
        } else if (item->flags & DEMO_ITEM_SHADOW) {
            njControl3D(0);
            demo_light_vector(lights);
            jtCnkShadowDrawMotion(item->object, item->motion, frame);
        } else if (item->flags & DEMO_ITEM_SIMPLE) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            njCnkSimpleDrawMotion(item->object, item->motion, frame);
        }
    } else {
        if (item->flags & DEMO_ITEM_EASY) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            njCnkEasyDrawObject(object);
        } else if (item->flags & DEMO_ITEM_LIT) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            draw_toon_object(item->object);
        } else if (item->flags & DEMO_ITEM_SHADOW) {
            njControl3D(0);
            demo_light_vector(lights);
            draw_shadow_object(item->object);
        } else if (item->flags & DEMO_ITEM_SIMPLE) {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            njCnkSimpleDrawObject(item->object);
        }
    }
    njPopMatrixEx();
}
