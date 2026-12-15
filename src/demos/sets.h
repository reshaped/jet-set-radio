#ifndef JGR_DEMO_SETS_H
#define JGR_DEMO_SETS_H

#include "archives/buffers.h"
#include "demos/textures.h"

/* a set of n textures: their names, the list of them, and the image of
 * each. the transition task fills name i from images[i] when it uploads
 * the list */
#define TEXTURE_SET(id, n)                                                     \
    static struct {                                                            \
        TextureName names[n];                                                  \
        TextureList list;                                                      \
        void *images[n];                                                       \
    } id
/* the zeroed names and the list of them, which open set id's initializer.
 * id must be the set being defined */
#define INIT_NAMES_AND_LIST(id)                                                \
    {{0}},                                                                     \
    {                                                                          \
        id.names, sizeof(id.names) / sizeof(id.names[0])                       \
    }
/* the image offset bytes into member 1 of a demo's DEMOnn.AFS, which the
 * demo's load reads into demo_buffer. the load uploads the sets before
 * member 0 replaces member 1 there */
#define IMAGE(offset) (demo_buffer + (offset))
#define BIND(id) {&id.list, id.images}

/* sets that many demos define with the same offsets. a demo's own
 * REPEAT_SET_n defines its set_n, and each later set whose images are
 * set_n's */
#define COMMON_SET_1(id)                                                       \
    TEXTURE_SET(id, 5) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x040020), IMAGE(0x045da0),  \
                           IMAGE(0x07086c), IMAGE(0x0765ec)}}
#define COMMON_SET_2(id)                                                       \
    TEXTURE_SET(id, 4) = {                                                     \
        INIT_NAMES_AND_LIST(id),                                               \
        {IMAGE(0x0bc38c), IMAGE(0x0cd9ac), IMAGE(0x0ce72c), IMAGE(0x0cf4ac)}}
#define COMMON_SET_3(id)                                                       \
    TEXTURE_SET(id, 8) = {INIT_NAMES_AND_LIST(id),                             \
                          {IMAGE(0x000000), IMAGE(0x040020), IMAGE(0x0b660c),  \
                           IMAGE(0x0bc38c), IMAGE(0x0c210c), IMAGE(0x0c612c),  \
                           IMAGE(0x0c6eac), IMAGE(0x0c7c2c)}}
#define COMMON_SET_4(id)                                                       \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x0cf82c)}}

extern TextureBinding demo_01_textures[];
extern TextureBinding demo_02_textures[];
extern TextureBinding demo_03_textures[];
extern TextureBinding demo_04_textures[];
extern TextureBinding demo_05_textures[];
extern TextureBinding demo_06_textures[];
extern TextureBinding demo_07_textures[];
extern TextureBinding demo_08_textures[];
extern TextureBinding demo_09_textures[];
extern TextureBinding demo_10_textures[];
extern TextureBinding demo_11_textures[];
extern TextureBinding demo_12_textures[];
extern TextureBinding demo_13_textures[];
extern TextureBinding demo_14_textures[];
extern TextureBinding demo_15_textures[];
extern TextureBinding demo_16_textures[];
extern TextureBinding demo_17_textures[];
extern TextureBinding demo_18_textures[];
extern TextureBinding demo_19_textures[];
extern TextureBinding demo_20_textures[];
extern TextureBinding demo_21_textures[];
extern TextureBinding demo_22_textures[];
extern TextureBinding demo_23_textures[];
extern TextureBinding demo_24_textures[];
extern TextureBinding demo_25_textures[];
extern TextureBinding demo_26_textures[];
extern TextureBinding demo_27_textures[];
extern TextureBinding demo_28_textures[];
extern TextureBinding demo_29_textures[];
extern TextureBinding demo_30_textures[];
extern TextureBinding demo_31_textures[];
extern TextureBinding demo_32_textures[];
extern TextureBinding demo_33_textures[];
extern TextureBinding demo_34_textures[];
extern TextureBinding demo_35_textures[];

#endif
