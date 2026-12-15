#include <assert.h>
#include <string.h>

#include "selector/selector.h"
#include "selector/assets.h"
#include "input/input.h"
#include "input/peripheral.h"
#include "draw/rectangle.h"
#include "motion/keyframes.h"
#include "motion/mesh.h"

#define STICK_THRESHOLD 32

static Peripheral pads[CONTROLLER_D + 1];
static int flips, waits, stops, loads, draws, mode, last_sound;
int selector_language;

const Peripheral *pdGetPeripheral(unsigned device)
{
    assert(device == CONTROLLER_A || device == CONTROLLER_B ||
           device == CONTROLLER_C || device == CONTROLLER_D);
    return &pads[device];
}

void draw_selector(void)
{
    ++draws;
}

void njDrawPolygon2D(Polygon2D *polygon, int count, float depth, unsigned flags)
{
    int i;
    assert(count == 4 && polygon->count == 4);
    assert(polygon->points[2].x == 640 && polygon->points[2].y == 512);
    assert(depth == -1.0F && flags == (NJD_FILL | NJD_TRANSPARENT));
    for (i = 0; i < count; ++i) {
        assert(polygon->colors[i] == 0x7f000000U);
    }
}

void njFlipFrameBuffer(void)
{
    ++flips;
}

void njWaitVSync(void)
{
    ++waits;
}

void njStopDisplay(void)
{
    ++stops;
}

void njReleaseTextureAll(void)
{
    assert(flips == 2 * stops);
}

void njChangeSystem(int value, int frame, int count)
{
    assert(frame == 0 && count == 1);
    mode = value;
}

void njInitVertexBuffer(int op, int om, int tp, int tm, int pt)
{
    assert(op == 250000 && om == 150000 && tp == -100000 && tm == 100000 &&
           pt == 50000);
}

void load_selector_textures(void)
{
    ++loads;
}

void play_selector_sound(SDMIDI port, int bank, int sound, int priority)
{
    assert(port == selector_midi && bank == 0);
    assert(priority == (sound == 0));
    last_sound = sound;
}

static void controllers(void)
{
    unsigned buttons;
    unsigned chord = PAD_A | PAD_B | PAD_X | PAD_Y | PAD_START;

    /* the reset chord counts only when one pad holds all five buttons */
    pads[CONTROLLER_A].on = PAD_A;
    pads[CONTROLLER_D].on = chord ^ PAD_A;
    assert(!selector_exit_requested());
    pads[CONTROLLER_D].on = chord;
    assert(selector_exit_requested());
    memset(pads, 0, sizeof(pads));

    idle_ticks = 4;
    pads[CONTROLLER_B].x1 = STICK_THRESHOLD;
    pads[CONTROLLER_C].x1 = -STICK_THRESHOLD;
    read_selector_buttons(&buttons);
    assert(!buttons && !idle_ticks);
    pads[CONTROLLER_B].x1 = STICK_THRESHOLD + 1;
    pads[CONTROLLER_C].press = PAD_B;
    read_selector_buttons(&buttons);
    assert(buttons == (PAD_RIGHT | PAD_B));
    pads[CONTROLLER_C].press = 0;
    read_selector_buttons(&buttons);
    assert(!buttons);
    pads[CONTROLLER_B].x1 = -(STICK_THRESHOLD + 1);
    read_selector_buttons(&buttons);
    assert(buttons == PAD_LEFT);
    memset(pads, 0, sizeof(pads));
    read_selector_buttons(&buttons);
    assert(!buttons && idle_ticks == 1);
}

static void assets(void)
{
    int i;

    assert(!strcmp(menu_textures->textures->filename, "tv_test"));
    assert(!strcmp(test_textures->textures->filename, "tv_setting"));
    assert(language_textures[LANGUAGE_JAPANESE] ==
           language_textures[LANGUAGE_ENGLISH]);
    assert(language_textures[LANGUAGE_ITALIAN] ==
           language_textures[LANGUAGE_ENGLISH]);
    assert(!strcmp(language_textures[LANGUAGE_FRENCH]->textures->filename,
                   "pal_tvtest2"));
    assert(!strcmp(language_textures[LANGUAGE_SPANISH]->textures->filename,
                   "pal_test"));
    for (i = PAL_50; i <= TEST_60; ++i) {
        const ScaleTrack *track = choice_motions[i]->tracks;
        assert(choice_models[i]->mesh->radius == 6.5F);
        assert(choice_motions[i]->frames == 30 && track->scale_count == 30);
        assert(track->scales[0].value.x == 1.0F);
        assert(track->scales[14].value.y == 1.25F);
        assert(track->scales[29].value.z == 1.0F);
    }
}

static void menu(void)
{
    int i;

    selector_language = LANGUAGE_SPANISH;
    assert(selector_frame() == 0 && draws == 1 && loads == 1);
    assert(choice_models[TEST_60] == &spanish_test_model);
    assert(choice_motions[TEST_60] == &spanish_test_motion);
    assert(selector_state == START_FADE_IN);
    for (i = 0; i < 60 && selector_state != CHOOSE_MODE; ++i) {
        assert(!update_selector());
    }
    assert(selector_state == CHOOSE_MODE && fade_opacity == 0);
    idle_ticks = 5999;
    assert(!update_selector() && fade_opacity == 0);
    assert(!update_selector() && fade_opacity == 0.02F);
    fade_opacity = 0.74F;
    assert(!update_selector() && fade_opacity == 0.75F);

    pads[CONTROLLER_A].press = PAD_LEFT;
    assert(!update_selector() && selector_choice == TEST_60);
    pads[CONTROLLER_A].press = PAD_RIGHT;
    assert(!update_selector() && selector_choice == PAL_50);
    pads[CONTROLLER_A].press = PAD_LEFT;
    assert(!update_selector() && selector_choice == TEST_60);
    pads[CONTROLLER_A].press = PAD_START;
    assert(!update_selector() && selector_state == START_TEST &&
           last_sound == 1);
    pads[CONTROLLER_A].press = 0;
    assert(!update_selector() && mode == 0x38 && loads == 2);
    for (i = 0; i < 300; ++i) {
        assert(!update_selector() && selector_state == RUN_TEST);
    }
    assert(!update_selector() && selector_state == END_TEST && last_sound == 2);
    assert(!update_selector() && mode == 0x2007a && loads == 3);
    assert(selector_state == CONFIRM_TEST);
    pads[CONTROLLER_A].press = PAD_B;
    assert(!update_selector() && selector_choice == PAL_50);
    selector_state = CONFIRM_TEST;
    pads[CONTROLLER_A].press = PAD_A;
    assert(!update_selector() && selector_choice == PAL_60);
    assert(!update_selector() && selector_state == START_FADE_OUT);
    assert(!update_selector() && selector_state == FADE_OUT);
    fade_opacity = 0.5F;
    draw_selector_fade();
    fade_opacity = 0.99F;
    assert(selector_frame() == -1 && waits == 2 && stops == 3);
    assert(fade_opacity == 1.0F && !selector_finished);

    pads[CONTROLLER_A].on = PAD_A | PAD_B | PAD_X | PAD_Y | PAD_START;
    selector_state = CHOOSE_MODE;
    assert(update_selector() && selector_finished);
    assert(selector_state == CHOOSE_MODE);
}

int main(void)
{
    assets();
    controllers();
    menu();
    return 0;
}
