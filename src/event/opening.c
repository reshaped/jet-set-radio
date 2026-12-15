#include "menu/logo.h"
#include "event/opening.h"

int opening_checks_space = 1;
char opening_save_name[20] = {
#include "content/opening_save_name.inc"
};

#define SPRITE_COUNT 3

/* the opening logo's first screen. draw_opening_logo draws it through
 * opening_sprites from SPLASH_INIT to SPLASH_FADE_OUT */
static Sprite sprites[SPRITE_COUNT] = {
#include "content/opening_sprites.inc"
};

SpriteList opening_sprites = {
    sprites, SPRITE_COUNT, 0, 0, -1, 0, 1, 1, {1, 1, 1, 1, 0, 0, 0, 0}};
