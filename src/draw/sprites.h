#ifndef JGR_SPRITES_H
#define JGR_SPRITES_H

#include "textures/texture.h"

/* njColorBlendingMode's targets and three of its modes, by ninja.h's names */
#define NJD_SOURCE_COLOR 0
#define NJD_DESTINATION_COLOR 1
#define NJD_COLOR_BLENDING_INVSRCALPHA 6
#define NJD_COLOR_BLENDING_SRCALPHA 8
#define NJD_COLOR_BLENDING_ONE 10

/* bits of Sprite.flags. SPRITE_FLIP_X mirrors the sprite's texture left to
 * right, and SPRITE_FLIP_Y top to bottom */
enum { SPRITE_FLIP_X = 16, SPRITE_FLIP_Y = 8 };

/* a sprite of a list */
typedef struct {
    /* texture is the texture's index in the list the sprite is drawn from. a
     * draw reads only the flip bits of flags */
    short texture, flags;
    /* x and y place the top left corner, before the sprite turns, in pixels
     * from the list's origin */
    float x, y, width, height;
    /* angle turns the sprite about the pivot, in 1/65536 turns.
     * priority / SPRITE_PRIORITY_MAX adds to the list's depth */
    short angle, priority;
    /* the pivot, as fractions of the width and height from the top left
     * corner */
    float pivot_x, pivot_y;
    /* packed ARGB, for the top left, bottom left, top right and bottom right
     * corners */
    unsigned colors[4];
    /* the top left and bottom right corners in the texture. u and v run from 0
     * to 1 across it */
    float u0, v0, u1, v1;
} Sprite;
/* the greatest priority, at which a sprite adds 1 to the list's depth */
#define SPRITE_PRIORITY_MAX 32767.0F

/* sprites that share an origin, a scale, an angle and a depth. x and y place
 * the origin on the screen, in pixels. scale_x, scale_y and angle scale and
 * turn the sprites about it. a sprite's depth, the list's with its priority
 * added, must not be 0. each of the sprite's vertices takes a z of -1 / depth.
 * nothing reads work */
typedef struct {
    Sprite *sprites;
    int count;
    float x, y, depth;
    int angle;
    float scale_x, scale_y;
    float work[8];
} SpriteList;

/* the address of a buffer's slot for a sprite list's pointer.
 * draw/game_buffer.h describes the slots */
typedef SpriteList **SpriteSlot;

/* draw list's sprites in order from textures, which the call leaves Ninja's
 * current texture list. it also leaves njControl3D's flags 0, and blending set
 * to source alpha over inverse source alpha */
void draw_sprites(TextureList *textures, SpriteList *list);
void position_sprites(SpriteList *list, float x, float y, float depth);
void scale_sprites(SpriteList *list, float x, float y);
void color_sprites(SpriteList *list, unsigned color);
/* render_sprite draws the sprite at index as draw_sprites draws each, but
 * sets neither njControl3D's flags nor the blending. draw_sprite sets both
 * first, as draw_sprites does */
void render_sprite(TextureList *textures, SpriteList *list, int index);
void draw_sprite(TextureList *textures, SpriteList *list, int index);
void color_sprite(SpriteList *list, int index, unsigned color);
/* njSetTextureNum makes texture index of the current list the current
 * texture. njSetTextureNumG makes the loaded texture with global_index
 * current. njGetTextureNumG returns the current texture's global index. the
 * port's arm takes Ninja's own types */
#ifdef NONMATCHING
#include <sg_xpt.h>
int njSetTextureNumG(Uint32 global_index);
Sint32 njSetTextureNum(Uint32 index);
Uint32 njGetTextureNumG(void);
#else
int njSetTextureNumG(unsigned global_index);
int njSetTextureNum(unsigned index);
unsigned njGetTextureNumG(void);
#endif
/* each sets one mode of Ninja's render state, which holds until it is set
 * again. sdk/include/ninja.h names the filter, clamp and blending modes */
void njTextureFilterMode(int mode);
void njTextureClampMode(int mode);
void njColorClampMode(int enable);
void njColorBlendingMode(int target, int mode);

#endif
