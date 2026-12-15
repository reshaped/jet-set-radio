#ifndef JGR_TEXTURE_BUFFER_H
#define JGR_TEXTURE_BUFFER_H

#include "archives/buffers.h"
#include "textures/texture.h"
#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>
#undef UV
#endif

/* a texture buffer is a texture whose pixels the game also keeps in main
 * memory. the copy is an array of ARGB4444 pixels in rows, which the caller
 * owns. texture_paint.h's fills and texture_region.h's copies write the array.
 * the texture shows what they write once an upload loads the array into it.
 *
 * a TextureBuffer describes one to create_texture_buffers. it gives the size
 * in pixels, the global index to load under, and the array */
typedef struct {
    int width, height;
    unsigned global_index;
    unsigned short *pixels;
} TextureBuffer;

/* Ninja's NJS_TEXINFO: where a texture's pixels lie in main memory, and its
 * surface. a buffer's texture name holds its TextureInfo's address as
 * filename. the original's arm declares the type in the game's names, and the
 * port's is Ninja's own. the TEXINFO_ macros read either */
#ifdef NONMATCHING
typedef NJS_TEXINFO TextureInfo;
#define TEXINFO_PIXELS(info) ((unsigned short *)(info)->texaddr)
#define TEXINFO_WIDTH(info) ((int)(info)->texsurface.nWidth)
#define TEXINFO_HEIGHT(info) ((int)(info)->texsurface.nHeight)
#else
typedef struct {
    unsigned short *pixels;
    unsigned type, depth, format;
    int width, height;
    unsigned size, flags;
    void *surface, *virtual_address, *physical_address;
} TextureInfo;
#define TEXINFO_PIXELS(info) ((info)->pixels)
#define TEXINFO_WIDTH(info) ((info)->width)
#define TEXINFO_HEIGHT(info) ((info)->height)
#endif

/* Ninja's NJS_TEXMEMLIST, its record of a loaded texture, in the game's
 * names. nothing reads a field: the type only sizes texture_memory */
typedef struct {
    unsigned global_index, bank, tsp, texture, flags;
    TextureInfo info;
    unsigned short count, reserved;
} TextureMemory;

enum { TEXTURE_CAPACITY = 500 };
/* the records Ninja keeps its loaded textures in, which main gives
 * njInitTexture */
extern TextureMemory texture_memory[TEXTURE_CAPACITY];

/* TextureFrame is Ninja's NJS_TEXANIM, and TextureSprite its NJS_SPRITE, in
 * the game's names. a frame is a part of a texture. width and height are its
 * size in pixels. cx and cy place its center, in pixels from its top left
 * corner. u1, v1 and u2, v2 place its top left and bottom right corners in the
 * texture. texture is the texture's index in the sprite's list.
 * njDrawSprite2D puts the frame's center at the sprite's x and y on the
 * screen */
typedef struct {
    short width, height;
    short cx, cy;
    short u1, v1, u2, v2;
    short texture, attr;
} TextureFrame;
/* a frame's u and v at the texture's right or bottom edge. they count 256ths
 * of the texture's width and height */
#define FRAME_UV_SIDE 256

typedef struct {
    float x, y, z;
    float sx, sy;
    int angle;
    TextureList *list;
    TextureFrame *frame;
} TextureSprite;

/* the address of name i of names. CodeWarrior's arm multiplies i by a name's
 * three words as a shift and an add. it evaluates i twice */
#ifdef __MWERKS__
#define TEXTURE_AT(names, i)                                                   \
    ((TextureName *)((char *)(names) +                                         \
                     (((i) << 1) + (unsigned)(i)) * sizeof(int)))
#else
#define TEXTURE_AT(names, i) (&(names)[i])
#endif

/* Ninja's NJD_TEXATTR_TYPE_MEMORY and NJD_TEXATTR_GLOBALINDEX. under
 * TEXTURE_MEMORY a load takes its texture from memory, not from a file. under
 * TEXTURE_GLOBAL_INDEX a name gives the global index its texture loads under.
 * RECTANGLE_ARGB4444 is njSetTextureInfo's type for rows of ARGB4444 pixels:
 * NJD_TEXFMT_RECTANGLE | NJD_TEXFMT_ARGB_4444. RECTANGLE_RGB565 is its type
 * for rows of RGB565 pixels: NJD_TEXFMT_RECTANGLE | NJD_TEXFMT_RGB_565 */
#define TEXTURE_MEMORY 0x40000000
#define TEXTURE_GLOBAL_INDEX 0x00800000
#define RECTANGLE_ARGB4444 0x0902
#define RECTANGLE_RGB565 0x0901

/* draw texture index of list whole and unscaled, its top left corner at
 * screen pixel x, y. priority and flags are njDrawSprite2D's, but for
 * NJD_SPRITE_ANGLE, which it drops */
void draw_texture_buffer(TextureList *list, unsigned index, float x, float y,
                         float priority, unsigned flags);
/* make a list of count textures over the buffers' arrays, clear each array,
 * and load the list. the arrays stay the caller's, and must last until
 * release_texture_buffers. the load's result isn't checked, so a returned list
 * may hold textures that didn't load. the original checks no allocation and no
 * size. the port returns null where an allocation fails or count is too great.
 * it also returns null for a buffer with no array, or a size that isn't
 * positive or overflows. it frees what it allocated before it returns null */
TextureList *create_texture_buffers(TextureBuffer *buffers, unsigned count);
/* release list's textures, then free the list and what
 * create_texture_buffers allocated for it. the arrays stay the caller's. a
 * null list does nothing */
void release_texture_buffers(TextureList *list);
/* upload_texture_buffer loads the array of list's texture index into the
 * texture. clear_texture_buffer zeroes the array first. mask_texture_buffer
 * first reads the texture back over the array. it then zeroes each pixel whose
 * color bits are 0. every other pixel takes full alpha and the low bit of each
 * color. each leaves list Ninja's current list */
void clear_texture_buffer(TextureList *list, unsigned index);
void mask_texture_buffer(TextureList *list, unsigned index);
void upload_texture_buffer(TextureList *list, unsigned index);

/* draw one of sprite's frames, by its index. the frame's 1/z is 1 where
 * priority is over -1, and -1 / priority otherwise. flags are Ninja's
 * NJD_SPRITE_ flags. NJD_SPRITE_ANGLE is 1, and turns the frame by the
 * sprite's angle. NJD_SPRITE_ALPHA is 32, and sends it to the translucent
 * list. a port source that declares the function in Ninja's types defines
 * DC_ENGINE_SDK_TU */
#ifndef DC_ENGINE_SDK_TU
void njDrawSprite2D(TextureSprite *sprite, int frame, float priority,
                    unsigned flags);
#endif
/* njSetTextureInfo points info at pixels and records their type, width and
 * height. njSetTextureName fills name with address, attributes and
 * global_index. address is a TextureInfo's under TEXTURE_MEMORY, and else a
 * file's name. the port's arm takes Ninja's own types */
#ifdef NONMATCHING
void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *pixels, Sint32 type,
                      Sint32 width, Sint32 height);
#else
void njSetTextureInfo(TextureInfo *info, unsigned short *pixels, int type,
                      int width, int height);
#endif
void njSetTextureName(TextureName *name, void *address, unsigned global_index,
                      unsigned attributes);
/* njLoadTexture loads every texture of list, and njReleaseTexture releases
 * every one. njReadTextureNum reads texture index of the current list back
 * into pixels. njReLoadTextureNum loads it again, from pixels under
 * TEXTURE_MEMORY, and whole for a lod of 0. each returns 1, or -1 where it
 * fails */
int njLoadTexture(TextureList *list);
int njReleaseTexture(TextureList *list);
int njReadTextureNum(unsigned index, void *pixels);
int njReLoadTextureNum(unsigned index, void *pixels, unsigned attributes,
                       unsigned lod);

#endif
