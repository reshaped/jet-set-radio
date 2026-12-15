#include "sound/ambient_sound.h"
#include "timing.h"
#include "draw/fade.h"

int ambient_timer;

void fade_out_demo(void)
{
    if (!fade_active()) {
        fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
    }
}

void init_ambient_timer(void)
{
    ambient_timer = 0;
}

void reset_ambient_timer(void)
{
    ambient_timer = 0;
}

int object_sound(int id)
{
    int sound = -1;
    switch (id) {
    case 13:
    case 21:
        sound = 27;
        break;
    case 14:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 40:
    case 41:
    case 42:
    case 49:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
        sound = 28;
        break;
    case 35:
        sound = 30;
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    case 12:
    case 15:
    case 18:
    case 19:
    case 20:
    case 23:
    case 24:
    case 36:
    case 43:
    case 45:
    case 66:
    case 67:
    case 68:
    case 69:
        sound = 31;
        break;
    case 11:
    case 16:
    case 17:
        sound = 32;
        break;
    case 6:
        sound = 34;
        break;
    case 37:
    case 38:
    case 39:
        sound = 42;
        break;
    case 48:
        sound = 5;
        break;
    case 47:
        sound = 33;
        break;
    case 32:
    case 33:
    case 34:
        sound = 7;
        break;
    case 22:
        sound = 8;
        break;
    case 3:
        sound = 28;
        break;
    case 0:
    case 44:
    case 46:
    case 50:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 65:
        sound = 31;
        break;
    }
    return sound;
}

int object_sound_bank(int id)
{
    int bank;
    switch (id) {
    case 22:
    case 32:
    case 33:
    case 34:
        bank = BANK_STAGE_MIDI;
        break;
    default:
        bank = BANK_STAGE_SHOT;
        break;
    }
    return bank;
}

SoundEffect *play_object_sound(Task *parent, int sound, Vec3 *position)
{
    SoundEffect *effect = 0;
    switch (sound) {
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 42:
    case 43:
    case 44:
        effect = play_effect(EFFECT_POSITIONAL, parent, position,
                             BANK_STAGE_SHOT, sound, -1);
        break;
    case 7:
    case 8:
    case 12:
        effect = play_effect(EFFECT_POSITIONAL, parent, position,
                             BANK_STAGE_MIDI, sound, -1);
        break;
    }
    return effect;
}

void position_object_sound(SoundEffect *effect, Vec3 *position)
{
    position_effect(effect, position);
}
