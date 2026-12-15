/* DEMO14.AFS's texture lists */
#include "sets.h"

#define REPEAT_SET_11(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x11c46c)}}
#define REPEAT_SET_13(id)                                                      \
    TEXTURE_SET(id, 1) = {INIT_NAMES_AND_LIST(id), {IMAGE(0x12c48c)}}

COMMON_SET_1(set_00);
COMMON_SET_3(set_01);
COMMON_SET_2(set_02);
COMMON_SET_1(set_03);
COMMON_SET_4(set_04);
COMMON_SET_3(set_05);
COMMON_SET_2(set_06);
TEXTURE_SET(set_07, 1) = {INIT_NAMES_AND_LIST(set_07), {IMAGE(0x0d004c)}};
TEXTURE_SET(set_08, 1) = {INIT_NAMES_AND_LIST(set_08), {IMAGE(0x0d5dcc)}};
TEXTURE_SET(set_09, 28) = {
    INIT_NAMES_AND_LIST(set_09),
    {IMAGE(0x0d6b4c), IMAGE(0x0dc8cc), IMAGE(0x0e264c), IMAGE(0x0e33cc),
     IMAGE(0x0e914c), IMAGE(0x0e9ecc), IMAGE(0x0eac4c), IMAGE(0x0ec9cc),
     IMAGE(0x0ed74c), IMAGE(0x0ef4cc), IMAGE(0x0f124c), IMAGE(0x0f1fcc),
     IMAGE(0x0f3d4c), IMAGE(0x0f5acc), IMAGE(0x0f784c), IMAGE(0x0f95cc),
     IMAGE(0x0f994c), IMAGE(0x0fa6cc), IMAGE(0x0fc44c), IMAGE(0x11c46c),
     IMAGE(0x12c48c), IMAGE(0x1344ac), IMAGE(0x13522c), IMAGE(0x135fac),
     IMAGE(0x14bd2c), IMAGE(0x161aac), IMAGE(0x16382c), IMAGE(0x1695ac)}};
TEXTURE_SET(set_10, 1) = {INIT_NAMES_AND_LIST(set_10), {IMAGE(0x0fc44c)}};
REPEAT_SET_11(set_11);
REPEAT_SET_11(set_12);
REPEAT_SET_13(set_13);
REPEAT_SET_13(set_14);
TEXTURE_SET(set_15, 1) = {INIT_NAMES_AND_LIST(set_15), {IMAGE(0x16b32c)}};
TEXTURE_SET(set_16, 1) = {INIT_NAMES_AND_LIST(set_16), {IMAGE(0x17bb4c)}};
TEXTURE_SET(set_17, 97) = {
    INIT_NAMES_AND_LIST(set_17),
    {IMAGE(0x1818cc), IMAGE(0x18764c), IMAGE(0x1893cc), IMAGE(0x18b14c),
     IMAGE(0x18cecc), IMAGE(0x18ec4c), IMAGE(0x1949cc), IMAGE(0x19a74c),
     IMAGE(0x1a04cc), IMAGE(0x1a624c), IMAGE(0x1a6fcc), IMAGE(0x1acd4c),
     IMAGE(0x1b2acc), IMAGE(0x1b884c), IMAGE(0x1be5cc), IMAGE(0x1c434c),
     IMAGE(0x1ca0cc), IMAGE(0x1cfe4c), IMAGE(0x1d5bcc), IMAGE(0x1db94c),
     IMAGE(0x1e16cc), IMAGE(0x1e244c), IMAGE(0x1e31cc), IMAGE(0x1e8f4c),
     IMAGE(0x1eaccc), IMAGE(0x1f0a4c), IMAGE(0x1f67cc), IMAGE(0x1f754c),
     IMAGE(0x1f82cc), IMAGE(0x1f904c), IMAGE(0x1f9dcc), IMAGE(0x1fab4c),
     IMAGE(0x1fb8cc), IMAGE(0x20164c), IMAGE(0x2033cc), IMAGE(0x20514c),
     IMAGE(0x20aecc), IMAGE(0x210c4c), IMAGE(0x2129cc), IMAGE(0x21474c),
     IMAGE(0x21a4cc), IMAGE(0x21c24c), IMAGE(0x21dfcc), IMAGE(0x21fd4c),
     IMAGE(0x220acc), IMAGE(0x22684c), IMAGE(0x2285cc), IMAGE(0x22a34c),
     IMAGE(0x22c0cc), IMAGE(0x231e4c), IMAGE(0x233bcc), IMAGE(0x23594c),
     IMAGE(0x2366cc), IMAGE(0x23744c), IMAGE(0x2381cc), IMAGE(0x239f4c),
     IMAGE(0x23fccc), IMAGE(0x240a4c), IMAGE(0x2417cc), IMAGE(0x24254c),
     IMAGE(0x2432cc), IMAGE(0x24404c), IMAGE(0x244dcc), IMAGE(0x246b4c),
     IMAGE(0x24c8cc), IMAGE(0x25264c), IMAGE(0x2583cc), IMAGE(0x25e14c),
     IMAGE(0x25fecc), IMAGE(0x261c4c), IMAGE(0x2639cc), IMAGE(0x26974c),
     IMAGE(0x26f4cc), IMAGE(0x27524c), IMAGE(0x27afcc), IMAGE(0x280d4c),
     IMAGE(0x286acc), IMAGE(0x28c84c), IMAGE(0x2925cc), IMAGE(0x29834c),
     IMAGE(0x2990cc), IMAGE(0x29ee4c), IMAGE(0x2a0bcc), IMAGE(0x2a294c),
     IMAGE(0x2a86cc), IMAGE(0x2ae44c), IMAGE(0x2af1cc), IMAGE(0x2aff4c),
     IMAGE(0x2b0ccc), IMAGE(0x2b6a4c), IMAGE(0x2b87cc), IMAGE(0x2ba54c),
     IMAGE(0x2bc2cc), IMAGE(0x2be04c), IMAGE(0x2c3dcc), IMAGE(0x2c9b4c),
     IMAGE(0x1b884c)}};
COMMON_SET_1(set_18);
COMMON_SET_4(set_19);
COMMON_SET_3(set_20);
COMMON_SET_2(set_21);
COMMON_SET_4(set_22);

TextureBinding demo_14_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), BIND(set_03), BIND(set_04),
    BIND(set_05), BIND(set_06), BIND(set_07), BIND(set_08), BIND(set_09),
    BIND(set_10), BIND(set_11), BIND(set_12), BIND(set_13), BIND(set_14),
    BIND(set_15), BIND(set_16), BIND(set_17), BIND(set_18), BIND(set_19),
    BIND(set_20), BIND(set_21), BIND(set_22), {0, 0}};
