#include <assert.h>
#include "task/demo_capture.h"
#include "task/stage.h"
#include "draw/texture_buffer.h"

unsigned char option_buffer[2];
unsigned char texture_flag_c, texture_flag_b, texture_flag_a;

static void **slots[] = {&capture_c, &capture_b, &capture_a};
static TextureList *lists[] = {&capture_list_c, &capture_list_b,
                               &capture_list_a};
static TextureName *names[] = {capture_names_c, capture_names_b,
                               capture_names_a};
static TextureList live_lists[3];
static void *squares[] = {CAPTURE_SQUARE_C, (void *)CAPTURE_SQUARE_B,
                          (void *)CAPTURE_SQUARE_A};
static void *strips[] = {(void *)CAPTURE_RECT_C, (void *)CAPTURE_RECT_B,
                         (void *)CAPTURE_RECT_A};

/* each stub checks group, the group being loaded, and step, its call's place
 * among that group's calls */
static int groups, square, formats, group, step;
static TextureInfo *first;

static void advance_group(void)
{
    do {
        ++group;
    } while (group < 3 && !(groups & (1 << group)));
    step = square ? -1 : 0;
}

void release_demo_textures(int mask)
{
    assert(group < 3 && step == -1 && mask == (1 << group));
    *slots[group] = 0;
    step = 0;
}

void njSetTextureInfo(TextureInfo *info, unsigned short *image, int type, int w,
                      int h)
{
    assert(group < 3 && !*slots[group] && (step == 0 || step == 2));
    if (!step) {
        first = info;
    } else {
        assert(info == first + 1);
    }
    if (square) {
        assert(image == squares[group] && type == 0x302 && w == 512 &&
               h == 512);
    } else if (!step) {
        assert(image == strips[group] && w == (512 >> group) && h == 128);
        assert(type == ((formats & (1 << group)) ? 0x900 : 0x902));
    } else {
        assert(image == (void *)CAPTURE_TILE_BUFFER && type == 0x402 &&
               w == 256 && h == 256);
    }
    ++step;
}

void njSetTextureName(TextureName *name, void *info, unsigned id,
                      unsigned attributes)
{
    int tile = step == 3;
    assert(group < 3 && (step == 1 || tile));
    assert(name == names[group] + tile && info == first + tile);
    assert(attributes == (TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX));
    /* groups c, b and a take the ids 700 to 702, and the strips' shared tile
     * takes 703 */
    assert(id == (!square && tile ? 703U : 700U + group));
    ++step;
}

int njLoadTexture(TextureList *list)
{
    assert(group < 3 && step == 4 && !*slots[group]);
    assert(list == lists[group] && list->count == 2 &&
           list->textures == names[group]);
    advance_group();
    return 0;
}

int njSetTexture(TextureList *list)
{
    assert(group < 3 && !square && step == 0 && list == &live_lists[group]);
    ++step;
    return 0;
}

int njReLoadTextureNum(unsigned index, void *image, unsigned attributes,
                       unsigned lod)
{
    assert(group < 3 && (step == 1 || step == 2) &&
           index == (unsigned)step - 1);
    assert(image == (index ? (void *)CAPTURE_TILE_BUFFER : strips[group]));
    assert(attributes == TEXTURE_MEMORY && !lod);
    if (++step == 3) {
        advance_group();
    }
    return 0;
}

/* run prepare_transition(mask) with the groups in live already loaded and
 * the strip formats in flags. a square load replaces each group it names. a
 * strip load fills its list, or uploads both pieces again into a live one */
static void check(int mask, int live, int flags)
{
    int i;
    TextureList *expected[3];

    for (i = 0; i < 3; ++i) {
        int bit = 1 << i;
        *slots[i] = expected[i] = live & bit ? &live_lists[i] : 0;
        if ((mask & bit) && ((mask & TEXTURE_SQUARE) || !expected[i])) {
            expected[i] = lists[i];
        }
    }
    texture_flag_c = flags & 1;
    texture_flag_b = (flags >> 1) & 1;
    texture_flag_a = (flags >> 2) & 1;
    formats = flags;
    groups = mask & TEXTURE_ALL;
    square = mask & TEXTURE_SQUARE;
    group = -1;
    advance_group();
    prepare_transition(mask);
    assert(group == 3);
    for (i = 0; i < 3; ++i) {
        assert(*slots[i] == expected[i]);
    }
}

int main(void)
{
    int mask, live, flags;
    for (mask = 0; mask < 16; ++mask) {
        for (live = 0; live < 8; ++live) {
            for (flags = 0; flags < 8; ++flags) {
                check(mask, live, flags);
            }
        }
    }
    return 0;
}
