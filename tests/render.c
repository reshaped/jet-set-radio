#include <assert.h>
#include <string.h>
#include "draw/render.h"
#include "draw/texture_buffer.h"
#include "task/task.h"

static Task scene_tasks[4];
static int drawing, cameras, screens, draws, submissions;
static TextureList *bound;
static RenderScreen last;
static unsigned short pixels[12], uploaded[4];
static int uploads, sprite_draws, releases, frees;
static void *freed[4];

static void draw_task(Task *task)
{
    assert(drawing && last.w == 320);
    draws = draws * 10 + task->id;
}

Task *find_task(int id)
{
    assert(id >= 1 && id <= 3);
    return &scene_tasks[id];
}

void njRenderStart(void)
{
    assert(!drawing);
}
int njPushMatrix(float (*matrix)[16])
{
    assert(!matrix && !drawing);
    drawing = 1;
    return 1;
}
int njPopMatrix(unsigned count)
{
    assert(drawing && count == 1);
    drawing = 0;
    return 1;
}

void njSetCamera(Camera *camera)
{
    assert(drawing && camera == &render_target.camera);
    ++cameras;
}

void njSetScreen(RenderScreen *screen)
{
    last = *screen;
    if (!(screens++ & 1)) {
        assert(last.w == 320 && last.h == 241 && last.dist == 250);
        assert(last.cx == 160 && last.cy == 120);
    } else {
        assert(last.w == 640 && last.h == 480 && last.dist == 500);
        assert(last.cx == 320 && last.cy == 240);
    }
}

int njSetTexture(TextureList *textures)
{
    bound = textures;
    return 0;
}

void njRenderTextureNum(unsigned n)
{
    assert(!n && !drawing && bound == &render_target.textures);
    ++submissions;
}

static void test_render_pass(void)
{
    RenderTask third = {3, 0}, empty = {2, &third}, first = {1, &empty};
    assert(!render_enabled() && !render_has_camera_task());
    render_target.flags = 3;
    render_target.width = 320;
    render_target.height = 241;
    assert(render_enabled());
    scene_tasks[1].id = 1;
    scene_tasks[3].id = 3;
    scene_tasks[1].draw = scene_tasks[3].draw = draw_task;

    render_tasks.next = &empty;
    submit_frame();
    assert(cameras == 1 && draws == 3 && screens == 2 && submissions == 1);
    render_tasks.next = &first;
    draws = 0;
    submit_frame();
    assert(cameras == 1 && draws == 13 && screens == 4 && submissions == 2);
    render_tasks.next = 0;
}

int njReadTextureNum(unsigned index, void *data)
{
    unsigned short input[] = {0xf000, 0x0002, 0x2a03, 0x0fff};
    assert(index == 1 && data == &pixels[1]);
    memcpy(data, input, sizeof(input));
    return 0;
}

int njReLoadTextureNum(unsigned index, void *data, unsigned flags, unsigned lod)
{
    assert(bound->count == 2 && index == 1 && data == &pixels[1]);
    assert(flags == TEXTURE_MEMORY && !lod);
    memcpy(uploaded, data, sizeof(uploaded));
    ++uploads;
    return 0;
}

void njDrawSprite2D(TextureSprite *sprite, int frame, float priority,
                    unsigned flags)
{
    TextureFrame *f = sprite->frame;
    ++sprite_draws;
    assert(sprite->list == bound && !frame && priority == -3 && flags == 6);
    assert(sprite->x == 10 && sprite->y == 20 && sprite->sx == 1 &&
           sprite->sy == 1);
    assert(!sprite->angle && !f->cx && !f->cy && f->texture == 1 && !f->attr);
    assert(f->width == 4 && f->height == 1);
    assert(!f->u1 && !f->v1 && f->u2 == 256 && f->v2 == 256);
}

int njReleaseTexture(TextureList *list)
{
    assert(list == bound);
    ++releases;
    return 0;
}

void syFree(void *ptr)
{
    assert(releases && frees < 4);
    freed[frees++] = ptr;
}

static void test_buffers(void)
{
    TextureInfo a = {0}, b = {.pixels = &pixels[1], .height = 1};
    TextureName names[] = {{.filename = &a}, {.filename = &b}};
    TextureList list = {names, 2};
    const unsigned short clear[] = {0, 0, 0, 0};
    const unsigned short masked[] = {0, 0xf113, 0xfb13, 0xffff};
    int n, i;
    for (n = 0; n <= 10; ++n) {
        memset(pixels, 0xff, sizeof(pixels));
        b.width = n;
        clear_texture_buffer(&list, 1);
        assert(uploads == n + 1);
        if (n == 4) {
            assert(!memcmp(uploaded, clear, sizeof(clear)));
        }
        for (i = 0; i < 12; ++i) {
            assert(pixels[i] == (i && i <= n ? 0 : 0xffff));
        }
    }
    b.width = 4;
    mask_texture_buffer(&list, 1);
    assert(uploads == 12);
    assert(!memcmp(uploaded, masked, sizeof(masked)));
    assert(!memcmp(&pixels[1], masked, sizeof(masked)));
    upload_texture_buffer(&list, 1);
    assert(uploads == 13);
    draw_texture_buffer(&list, 1, 10, 20, -3, 7);
    assert(sprite_draws == 1);
    release_texture_buffers(0);
    release_texture_buffers(&list);
    assert(releases == 1 && frees == 4);
    assert(freed[0] == &a && freed[1] == &b && freed[2] == names &&
           freed[3] == &list);
}

int main(void)
{
    test_render_pass();
    test_buffers();
    return 0;
}
