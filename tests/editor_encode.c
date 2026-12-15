#include <assert.h>
#include <string.h>
#include "editor/editor_draw_ui.h"
#include "editor/editor_save.h"
#include "system/jpeg_codec.h"

/* the mask's offset in demo_buffer. four length words and the 7 bytes of
 * labels come before it */
#define MASK_START 23

/* demo_buffer holds the largest save, 32768 bytes, and the guard byte after
 * it. save_buffer is the encoder's 1024-byte work area */
unsigned char demo_buffer[32768 + 4], save_buffer[1024];
unsigned char enemy_buffer[0x100000], markedit_buffer[0x200],
    game_buffer[0x100];
static const char *labels[] = {"JET", "Tag!"};
const char **editor_labels_3d = labels;
JpegEncoder jpeg_encoder;
JpegDecoder jpeg_decoder;
int jpeg_decode(JpegDecoder *decoder)
{
    (void)decoder;
    assert(0);
    return -1;
}

static unsigned short pixels[512 * 128];
static TextureInfo info = {.pixels = pixels};
static TextureName names[4] = {[2] = {.filename = &info}};
static TextureList target = {names, 4};
static int screens, layers, clears;

void njSetScreen(RenderScreen *screen)
{
    assert(screen->w == 640 && screen->h == 480);
    screens++;
}

void draw_rectangle(float left, float top, float right, float bottom,
                    float depth, unsigned color, unsigned flags)
{
    assert(!left && !top && right == 640 && bottom == 480 && depth == -32767);
    assert(color == 0xff000000 && flags == NJD_FILL);
}

void njControl3D(unsigned flags)
{
    assert(!flags);
}
void draw_texture_buffer(TextureList *list, unsigned index, float x, float y,
                         float depth, unsigned flags)
{
    assert(list == &target && !x && !y && flags == 32);
    assert(index < CANVAS_COUNT && depth == preview_depth[index] && depth != 0);
    /* each layer drawn appends the digit index + 1, so 124 is layers 0, 1
     * and 3. CANVAS_WORK's preview depth is 0, so it is never drawn */
    layers = 10 * layers + index + 1;
}

int njSetTexture(TextureList *list)
{
    assert(list == &target);
    return 0;
}
void njRenderTextureNum(unsigned index)
{
    assert(index == CANVAS_WORK);
}
void mask_texture_buffer(TextureList *list, unsigned index)
{
    assert(list == &target && index == CANVAS_WORK && layers == 124);
    layers = 0;
}

void clear_texture_buffer(TextureList *list, unsigned index)
{
    assert(list == &target && index == CANVAS_WORK);
    clears++;
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}
void clear_bytes(void *dst, unsigned size)
{
    memset(dst, 0, size);
}

static int read_size(unsigned offset)
{
    int value;
    memcpy(&value, demo_buffer + offset, sizeof(value));
    return value;
}

static void check_size(int index)
{
    EditorSave save = {.target = &target, .size = index};
    int count = graffiti_width[index] * graffiti_height[index];
    int length = count / 8;
    int end, i, max = graffiti_save_bytes.values[index];
    unsigned char *mask = demo_buffer + MASK_START;
    unsigned char *jpeg = mask + length + 4;

    memset(demo_buffer, 0xcc, sizeof(demo_buffer));
    memset(pixels, 0, sizeof(pixels));
    pixels[0] = 0x1f00;
    pixels[1] = 0x0fff;
    pixels[7] = 0xf000;
    pixels[8] = 0x4000;
    pixels[count - 1] = 0x8000;
    editor_build_graffiti(&save);
    assert(save.bytes > jpeg - demo_buffer && save.bytes < max);
    assert(jpeg_work == save_buffer && jpeg_work_size == sizeof(save_buffer));
    assert(read_size(0) == 3 && !memcmp(demo_buffer + 4, labels[0], 3));
    assert(read_size(7) == 4 && !memcmp(demo_buffer + 11, labels[1], 4));
    assert(read_size(15) == 0 && read_size(19) == length);
    assert(mask[0] == 0x81 && mask[1] == 1 && mask[length - 1] == 0x80);
    for (i = 2; i < length - 1; i++) {
        assert(!mask[i]);
    }
    end = save.bytes;
    assert(read_size(MASK_START + length) == end - (jpeg - demo_buffer));
    assert(jpeg[0] == 0xff && jpeg[1] == 0xd8);
    assert(demo_buffer[end - 2] == 0xff && demo_buffer[end - 1] == 0xd9);
    assert(demo_buffer[end] == 0xcc);

    /* the encoder's room is the limit less the bytes before the JPEG's
     * length word. a limit one byte short passes the encoder, and only the
     * final check refuses it. a limit that ends with the mask leaves the
     * encoder no room */
    graffiti_save_bytes.values[index] = end;
    editor_build_graffiti(&save);
    assert(save.bytes == end);
    graffiti_save_bytes.values[index] = end - 1;
    editor_build_graffiti(&save);
    assert(save.bytes == -1);
    graffiti_save_bytes.values[index] = MASK_START + length;
    editor_build_graffiti(&save);
    assert(save.bytes == -1);
    graffiti_save_bytes.values[index] = max;
}

int main(void)
{
    EditorSave save = {.bytes = 42};
    int i;
    editor_build_graffiti(&save);
    assert(screens == 1 && !clears && save.bytes == 42);
    for (i = 0; i < 3; i++) {
        check_size(i);
    }
    assert(screens == 13 && clears == 12);
    return 0;
}
