#include "system/display.h"
#include "system/config.h"
#include "selector.h"
#include "assets.h"
#include "menu/menu_render.h"
#include "system/system.h"

int selector_interrupted;
int selector_language;
int selector_frames;

/* these and selector_light are areas of RAM at fixed addresses, which the
 * program's symbol table gives */
extern unsigned char selector_matrices[], selector_texture_memory[];
extern View selector_view;
extern Camera selector_camera;
/* @bug the original gives selector_light 4 bytes: it is at 0x8c049134, and
 * session.c's bss starts at 0x8c049138. njCreateLight takes it for a 344-byte
 * NJS_LIGHT. its identity matrix writes zeros over selector_choice,
 * selector_midi and selector_finished, which hold 0 then. the rest reaches
 * into input/input.c's Maple buffers */
extern unsigned char selector_light[];

void njCreateLight(void *light, int type);

#define SELECTOR_TEXTURE_CAPACITY 10
/* njCreateLight's type: the SDK's NJD_SPEC_DIR */
#define SPEC_DIR_LIGHT 16

void init_selector(void)
{
    njSetBorderColor(0);
    if (syCblCheck() == CABLE_VGA) {
        sbInitSystem(VIDEO_VGA, FRAMEBUFFER_RGB565, FLIP_EVERY_OTHER_VBLANK);
    } else {
        sbInitSystem(VIDEO_50_HZ, FRAMEBUFFER_RGB565, FLIP_EVERY_VBLANK);
    }
    njInitVertexBuffer(10000, 0, -10000, 0, 10000);
    njInitMatrix(selector_matrices, MATRIX_STACK_DEPTH, 0);
    njInit3D(NINJA_VERTEX_BUFFER, NINJA_VERTEX_CAPACITY);
    njInitTexture(selector_texture_memory, SELECTOR_TEXTURE_CAPACITY);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);

    syCfgInit(SYSTEM_CONFIG_WORK);
    syCfgGetLanguage(&selector_language);
    /* a code of enum Language stays as it is, and any other becomes English */
    switch (selector_language) {
    case LANGUAGE_JAPANESE:
        selector_language = LANGUAGE_JAPANESE;
        break;
    default:
    case LANGUAGE_ENGLISH:
        selector_language = LANGUAGE_ENGLISH;
        break;
    case LANGUAGE_GERMAN:
        selector_language = LANGUAGE_GERMAN;
        break;
    case LANGUAGE_FRENCH:
        selector_language = LANGUAGE_FRENCH;
        break;
    case LANGUAGE_SPANISH:
        selector_language = LANGUAGE_SPANISH;
        break;
    case LANGUAGE_ITALIAN:
        selector_language = LANGUAGE_ITALIAN;
        break;
    }
    syCfgExit();
    njInitView(&selector_view);
    njSetView(&selector_view);
    njInitCamera(&selector_camera);
    njSetCamera(&selector_camera);
    njCreateLight(selector_light, SPEC_DIR_LIGHT);
    njCnkSetEasyLight(0.0F, 0.0F, -1.0F);
    njCnkSetEasyLightIntensity(0.0F, 1.0F);
    njCnkSetEasyLightColor(1.0F, 1.0F, 1.0F);
}
