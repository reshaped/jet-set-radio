/* Host tests for the Ninja and Kamui calls that the GCC port implements with
 * Shine. */
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ninja_pvr.h"
#include "crowd.h"
#include <shine/pvr/lit.h>
#include <dc/render.h>
#include <ninja_zam.h>
#include <shinobi.h>
#include <sg_chain.h>
#include "readout.h"

void njFlipFrameBuffer(void);

/* Minimal Shinobi / engine hooks for standalone host execution. */
static uint32_t fake_clock = 1000U;

Uint32 syTmrGetCount(void)
{
    fake_clock += 100U;
    return fake_clock;
}

void *syMalloc(Uint32 nbytes)
{
    void *ptr = NULL;
    if (posix_memalign(&ptr, 64U, (nbytes + 63U) & ~63U) != 0) {
        return NULL;
    }
    return ptr;
}

void syFree(void *ap)
{
    free(ap);
}

void syCacheOCWB(void *addr, Uint32 size)
{
    (void)addr;
    (void)size;
}

SYE_CBL_CABLE syCblCheckCable(void)
{
    return SYE_CBL_CABLE_VGA;
}

SYCHAIN syChainAddHandler(SY_CHAIN_EVENT event, void (*fn)(void *), Uint32 prio,
                          void *arg)
{
    (void)event;
    (void)fn;
    (void)prio;
    (void)arg;
    return (SYCHAIN)1;
}

void syChainDeleteHandler(SYCHAIN chain)
{
    (void)chain;
}

GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dir)
{
    (void)fname;
    (void)gf_dir;
    return NULL;
}

void gdFsClose(GDFS gdfs)
{
    (void)gdfs;
}

Bool gdFsGetFileSize(GDFS gdfs, Sint32 *fsize)
{
    (void)gdfs;
    (void)fsize;
    return FALSE;
}

Sint32 gdFsSeek(GDFS gdfs, Sint32 ofs, Sint32 org)
{
    (void)gdfs;
    (void)ofs;
    (void)org;
    return -1;
}

Sint32 gdFsRead(GDFS gdfs, Sint32 nsct, void *buf)
{
    (void)gdfs;
    (void)nsct;
    (void)buf;
    return -1;
}

Sint32 gdFsGetStat(GDFS gdfs)
{
    (void)gdfs;
    return 0;
}

Sint32 gdFsGetErrStat(GDFS gdfs)
{
    (void)gdfs;
    return 0;
}

int toon_shadowed(void)
{
    return 0;
}

static const struct Model *bound_skater;
int skater_opaque_allowed(const struct Model *model)
{
    bound_skater = model;
    return 0;
}

int actors_opaque_allowed(void)
{
    return 1;
}

/* Chunk, texture & screen entrypoints tested directly. */
void njInit3D(NJS_VERTEX_BUF *vbuf, Int vn);
void njSetAspect(Float ax, Float ay);
Sint32 njSetTextureNumG(Uint32 globalIndex);
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n);
void njCnkSetMaterial(Uint32 attr, Uint32 *data, NJS_ARGB *diffuse,
                      NJS_ARGB *ambient, NJS_ARGB *specular);
Sint32 njReLoadRectangleTexturePartNum(Uint32 n, void *texaddr, Uint32 attr,
                                       Uint32 *p);
void njCnkEasyDrawModel(void *raw_model);
void njCnkSimpleDrawModel(void *raw_model);
void njCnkModDrawModel(void *raw_model);
void scenery_modifier_draw(void *raw_object);
void set_chunk_light_direction(Float x, Float y, Float z);
void set_chunk_light_intensity(Float intensity, Float ambient);
void set_chunk_light_colors(Uint32 lit_argb, Uint32 dark_argb);
void begin_toon_draw(void);
void draw_toon_joint(void *mesh);
void draw_toon_model(void *raw_model);

typedef struct {
    Sint32 *vlist;
    Sint16 *plist;
    NJS_POINT3 center;
    Float r;
} TestCnkModel;

typedef struct TestCnkObject {
    Uint32 evalflags;
    TestCnkModel *model;
    Float pos[3];
    Angle ang[3];
    Float scl[3];
    struct TestCnkObject *child;
    struct TestCnkObject *sibling;
} TestCnkObject;

static NJS_MATRIX matrix_stack[16] __attribute__((aligned(32)));
static NJS_VIEW s_view;
static uint8_t vertex_buf_raw[256 * 64] __attribute__((aligned(32)));
static NJS_TEXMEMLIST texmem_slots[32];
static NJS_TEXINFO s_tex_info[3];
static NJS_TEXNAME s_tex_names[3];
static NJS_TEXLIST s_tex_list = {.textures = s_tex_names, .nbTexture = 3};
static uint8_t tex_staging[65536] __attribute__((aligned(32)));
void njCnkDrawModel(void *model);

static uint32_t f2u(float f)
{
    uint32_t u;
    memcpy(&u, &f, sizeof(u));
    return u;
}

static void test_init_and_xform(void)
{
    shine_hw_host_reset_mock();
    njInitSystem(NJD_RESOLUTION_VGA, NJD_FRAMEBUFFER_MODE_RGB565, 1);
    njInitVertexBuffer(0, 0, -1, 0, 0);
    njInit3D((NJS_VERTEX_BUF *)(void *)vertex_buf_raw, 256);
    njInitMatrix(matrix_stack, 16, 0);

    NJS_SCREEN scr = {
        .dist = 320.0F, .w = 640.0F, .h = 480.0F, .cx = 320.0F, .cy = 240.0F};
    njSetScreen(&scr);
    njSetAspect(1.0F, 1.0F);

    njInitView(&s_view);
    /* Look down +Z so points at z = +10 project in front of the camera. */
    s_view.vz = 1.0F;
    njSetView(&s_view);

    /* Matrix push/translate/pop & point projection. */
    assert(njPushMatrixEx());
    njTranslate(NULL, 4.0F, -2.0F, 10.0F);
    NJS_POINT3 p_in = {1.0F, 2.0F, 0.0F};
    NJS_POINT3 p_out = {0};
    njCalcPoint(NULL, &p_in, &p_out);
    /* View space flips X and Y (`diag(-1, -1, 1, 1)`). */
    assert(fabsf(p_out.x - (-5.0F)) < 1e-4F);
    assert(fabsf(p_out.y - 0.0F) < 1e-4F);
    assert(fabsf(p_out.z - 10.0F) < 1e-4F);

    NJS_POINT2 scr_pt = {0};
    njProjectScreen(NULL, &p_in, &scr_pt);
    assert(fabsf(scr_pt.x - (320.0F - 5.0F * 32.0F)) < 1e-2F);
    assert(fabsf(scr_pt.y - 240.0F) < 1e-2F);
    assert(njPopMatrixEx());

    /* Line, plane, and OBB collision primitives. */
    NJS_PLANE pl = {
        .px = 0.0F, .py = 5.0F, .pz = 0.0F, .vx = 0.0F, .vy = 1.0F, .vz = 0.0F};
    NJS_POINT3 q = {3.0F, 12.0F, -4.0F}, hit = {0};
    float dist = njDistanceP2PL(&q, &pl, &hit);
    assert(fabsf(dist - 7.0F) < 1e-4F);
    assert(fabsf(hit.y - 5.0F) < 1e-4F);

    NJS_BOX box_a = {
        .v = {{0, 0, 0},
              {2, 0, 0},
              {0, 2, 0},
              {2, 2, 0},
              {0, 0, 2},
              {2, 0, 2},
              {0, 2, 2},
              {2, 2, 2}},
    };
    NJS_BOX box_b = {
        .v = {{1, 1, 1},
              {3, 1, 1},
              {1, 3, 1},
              {3, 3, 1},
              {1, 1, 3},
              {3, 1, 3},
              {1, 3, 3},
              {3, 3, 3}},
    };
    NJS_BOX box_c = {
        .v = {{5, 0, 0},
              {7, 0, 0},
              {5, 2, 0},
              {7, 2, 0},
              {5, 0, 2},
              {7, 0, 2},
              {5, 2, 2},
              {7, 2, 2}},
    };
    assert(njCollisionCheckBB(&box_a, &box_b) == 1);
    assert(njCollisionCheckBB(&box_a, &box_c) == 0);
}

static void test_textures_and_compaction(void)
{
    njInitTextureBuffer((Sint8 *)tex_staging, sizeof(tex_staging));
    njInitTexture(texmem_slots, 32);

    uint32_t free_all = njCalcTexture(NJD_TEXMEM_FREESIZE);
    assert(free_all == 0x00400000U);

    /* Load three 16x16 RGB565 rectangular memory textures. */
    static uint16_t pixels_a[16 * 16] __attribute__((aligned(32)));
    static uint16_t pixels_b[16 * 16] __attribute__((aligned(32)));
    for (unsigned i = 0; i < 256U; ++i) {
        pixels_a[i] = (uint16_t)(0xf800U + i);
        pixels_b[i] = (uint16_t)(0x07e0U + i);
    }

    for (unsigned i = 0; i < 3U; ++i) {
        njSetTextureInfo(&s_tex_info[i], pixels_a,
                         NJD_TEXFMT_RGB_565 | NJD_TEXFMT_RECTANGLE, 16, 16);
        njSetTextureName(&s_tex_names[i], &s_tex_info[i], 0x1000U + i,
                         NJD_TEXATTR_TYPE_MEMORY | NJD_TEXATTR_GLOBALINDEX);
    }
    ninja_texture_bindings_dirty = false;
    assert(njLoadTexture(&s_tex_list) == 1);
    assert(ninja_texture_bindings_dirty);
    ninja_texture_bindings_dirty = false;
    assert(njSetTexture(&s_tex_list) == 1);
    assert(njSetTextureNum(0) == 1);
    assert(!ninja_texture_bindings_dirty);

    /* Reload a rectangle of the live graffiti canvas. */
    Uint32 rect[7] = {8U, 8U, 0U, 0U, 0U, 0U, 16U};
    assert(njReLoadRectangleTexturePartNum(0, pixels_b, NJD_TEXATTR_TYPE_MEMORY,
                                           rect) == 1);

    /* Fragment VRAM by releasing middle slot and verify free tracking. */
    uint32_t free_after_3 = njCalcTexture(NJD_TEXMEM_FREESIZE);
    assert(free_after_3 < free_all);
    NJS_TEXLIST single_mid = {.textures = &s_tex_names[1], .nbTexture = 1};
    assert(njReleaseTexture(&single_mid) == 1);
    assert(ninja_texture_bindings_dirty);
    assert(njCalcTexture(NJD_TEXMEM_FREESIZE) > free_after_3);

    /* The table handle, global ID, bank and dimensions all survive a
     * compaction. The TCW must follow the moved pixels on the next bind. */
    njSetkmCnkTextureNum(0x3408, 0x4002);
    NJS_TEXMEMLIST *third = ninja_texmem_from_handle(s_tex_names[2].texaddr);
    assert(third && third->globalIndex == 0x1002U);
    Uint32 old_word = third->texparambuffer;
    assert(_nj_current_ctx_->TexturePARAMBUFFER == old_word);
    ninja_texture_bindings_dirty = false;
    njGarbageTexture(texmem_slots, 32);
    assert(ninja_texture_bindings_dirty);
    assert(third->texparambuffer != old_word);
    assert(_nj_current_ctx_->TexturePARAMBUFFER == third->texparambuffer);
    _nj_current_ctx_->TexturePARAMBUFFER = old_word;
    njSetkmCnkTextureNum(0x3408, 0x4002);
    assert(_nj_current_ctx_->TexturePARAMBUFFER == third->texparambuffer);
    assert(njSetTextureNum(0) == 1);

    /* Small-VQ 16x16 texture (128B codebook + 64B indices) shares 2 KiB page.
     */
    static uint32_t svq_pvr[2][8 + (128 + 64) / 4] __attribute__((aligned(32)));
    NJS_TEXINFO svq_info[2];
    NJS_TEXNAME svq_names[2];
    for (unsigned i = 0; i < 2U; ++i) {
        svq_pvr[i][0] = 0x58494247U; /* 'GBIX' */
        svq_pvr[i][1] = 4U;
        svq_pvr[i][2] = 0x2000U + i;
        svq_pvr[i][3] = 0x54525650U; /* 'PVRT' */
        svq_pvr[i][4] = 8U + 128U + 64U;
        svq_pvr[i][5] = NJD_TEXFMT_RGB_565 | KM_TEXTURE_SMALLVQ;
        svq_pvr[i][6] = 16U | (16U << 16);
        njSetTextureInfo(&svq_info[i], (Uint16 *)svq_pvr[i],
                         NJD_TEXFMT_RGB_565 | KM_TEXTURE_SMALLVQ, 16, 16);
        njSetTextureName(&svq_names[i], &svq_info[i], 0x2000U + i,
                         NJD_TEXATTR_TYPE_MEMORY | NJD_TEXATTR_GLOBALINDEX);
    }
    NJS_TEXLIST svq_one = {.textures = &svq_names[0], .nbTexture = 1};
    NJS_TEXLIST svq_two = {.textures = &svq_names[1], .nbTexture = 1};
    uint32_t before_svq = njCalcTexture(NJD_TEXMEM_FREESIZE);
    assert(njLoadTexture(&svq_one) == 1);
    uint32_t after_first_svq = njCalcTexture(NJD_TEXMEM_FREESIZE);
    assert(after_first_svq < before_svq);
    assert(njLoadTexture(&svq_two) == 1);
    /* The second 16x16 Small-VQ texture shares the first page. */
    assert(njCalcTexture(NJD_TEXMEM_FREESIZE) == after_first_svq);
}

static void test_material_channels(void)
{
    Uint32 words[] = {0xffffffffU, 0x65000000U, 0x0bffffffU};
    NJS_ARGB old = _nj_constant_material_;
    NJS_ARGB shift = {-0.25F, 0.125F, -0.5F, 0.25F};
    float white = 255.0F * 0.00392157F;
    njSetConstantMaterial(&shift);
    for (int mode = 0; mode < 4; ++mode) {
        njControl3D((mode & 1 ? NJD_CONTROL_3D_CONSTANT_MATERIAL : 0) |
                    (mode & 2 ? NJD_CONTROL_3D_OFFSET_MATERIAL : 0));
        for (unsigned mask = 1; mask <= 7; ++mask) {
            NJS_ARGB values[3] = {{0}};
            njCnkSetMaterial(0x2510 | mask, words, values, values + 1,
                             values + 2);
            unsigned j = 0;
            for (unsigned i = 0; i < 3; ++i) {
                NJS_ARGB expected = {0};
                if (mask & (1U << i)) {
                    Uint32 c = words[j++];
                    expected.a = (c >> 24) * 0.00392157F;
                    expected.r = expected.g = expected.b =
                        (c & 255) ? white : 0;
                    if (i == 0 && (mode & 1)) {
                        expected = shift;
                    } else if (i == 0 && (mode & 2)) {
                        expected.a += shift.a;
                        expected.r += shift.r;
                        expected.g += shift.g;
                        expected.b += shift.b;
                    }
                }
                assert(!memcmp(&values[i], &expected, sizeof(expected)));
            }
        }
    }
    njSetConstantMaterial(&old);
    njControl3D(0);
}

static void test_projected_near_clips(void)
{
    test_init_and_xform();
    njClearMatrix();
    njUnitMatrix(NULL);
    shine_hw_begin_scene();
    ninja_push_cursors();
    njControl3D(0);
    Sint32 vertices[] = {
        35 | (13 << 16),
        3 << 16,
        0,
        0,
        (Sint32)f2u(-2.0F),
        (Sint32)0xff0000ffU,
        0,
        (Sint32)f2u(1.0F),
        (Sint32)f2u(4.0F),
        (Sint32)0xff00ff00U,
        0,
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(4.0F),
        (Sint32)0xffff0000U,
        255,
    };
    Sint16 strips[] = {0x1840, 5, 1, 3, 0, 1, 2, 255};
    TestCnkModel model = {.vlist = vertices, .plist = strips};
    const ShineHwList list = SHINE_HW_LIST_TRANS_POLY;
    for (unsigned i = 0; i < 5; ++i) {
        /* Two intersections at z=1. Retain the strip when the near edge
         * crosses the view even though both front vertices are outside. */
        float x = i == 0 ? 6.0F : i == 1 ? -6.0F : i == 2 ? 4.025F : 6.0F;
        vertices[2] = (Sint32)f2u(i < 3 ? x : -x);
        vertices[6] = vertices[10] = (Sint32)f2u(x);
        if (i == 4) {
            vertices[8] = (Sint32)f2u(-2.0F);
            vertices[6] = (Sint32)f2u(-x + 0.25F);
        }
        uint32_t *start = shine_hw_list_cursor(list);
        njCnkSimpleDrawModel(&model);
        uint32_t *end = shine_hw_list_cursor(list);
        unsigned n = i < 2 ? 0 : i == 4 ? 3 : 4;
        assert(end == start + (1 + n) * 8);
        if (n) {
            assert(start[8 + 3] == f2u(1.0F));
            assert(start[8 + 6] == 0xff7f007fU);
            assert(start[16 + 6] == (n == 3 ? 0xff7f7f00U : 0xff007f7fU));
            assert(start[8 * n] == SHINE_PVR_EOL);
            assert(start[8 * n + 6] == (n == 3 ? 0xffff0000U : 0xff00ff00U));
        }
    }
    njExitSystem();
}

static void test_cnk_models_toon_and_hw_sprites(void)
{
    shine_hw_begin_scene();
    ninja_push_cursors();

    /* Configure Translucent list for observable deferred buffer inspection. */
    uint32_t *tp_start = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert(tp_start != NULL);
    /* Peak in MISSIONDATA member 3, including the last 19 packets that
     * overflowed the previous capacity. The EOL has its own slot. */
    assert(shine_hw_list_room(SHINE_HW_LIST_TRANS_POLY, tp_start) >= 361056U);

    /* 1. Single-pass Easy translucent chunk model (uses OCRAM scratchpad). */
    Sint32 vlist_tri[] = {
        35 | (13 << 16), /* CNK_CV_D8, size = 1 + 3 * 4 = 13 words */
        (3 << 16) | 0, /* 3 vertices at offset 0 */
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)0x80ff0000U,
        (Sint32)f2u(1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)0x8000ff00U,
        (Sint32)f2u(0.0F),
        (Sint32)f2u(1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)0x800000ffU,
        255, /* CNK_CE */
    };
    Sint16 plist_trans_tri[] = {
        (Sint16)0x0911, /* CNK_MAT_D (SRC_ALPHA, INV_SRC_ALPHA) */
        2, /* 2 shorts of ARGB diffuse */
        (Sint16)0xffff, /* B=255, G=255 */
        (Sint16)0x80ff, /* A=128 (translucent!), R=255 */
        (Sint16)((8 << 8) | 64), /* CNK_CS with STRIP_USE_ALPHA (0x08) */
        5, /* 5 shorts follow */
        1, /* 1 strip */
        3, /* 3 corners (CCW front-facing) */
        0,
        2,
        1,
        255, /* CNK_CE */
    };
    TestCnkModel easy_mdl = {
        .vlist = vlist_tri,
        .plist = plist_trans_tri,
        .center = {0, 0, 10.0F},
        .r = 5.0F,
    };
    njClearMatrix();
    njCnkEasyDrawModel(&easy_mdl);
    uint32_t *tp_after_easy = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    /* The header takes eight words and the three vertices take 24. */
    assert((size_t)(tp_after_easy - tp_start) == 32U);
    assert((tp_start[0] & 0xff000000U) == 0x82000000U);
    assert((tp_start[0] & (PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) ==
           (PVR_PCW_GROUP_EN | (3U << PVR_PCW_STRIP_SHIFT)));
    assert((tp_start[24] & 0xf0000000U) == 0xf0000000U); /* EOL on 3rd vertex */

    /* 2. Two-pass depth_mesh / offset_mesh style draw via _nj_vertex_buf_. */
    TestCnkModel pass1 = {.vlist = vlist_tri, .plist = NULL, .r = 5.0F};
    TestCnkModel pass2 = {.vlist = NULL, .plist = plist_trans_tri, .r = 5.0F};
    njCnkEasyDrawModel(&pass1);
    njCnkEasyDrawModel(&pass2);
    uint32_t *tp_after_2pass = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert((size_t)(tp_after_2pass - tp_after_easy) == 32U);

    /* 3. Toon cel-shaded model crossing the light terminator (splits 1 -> 3
     * tris). */
    Sint32 vlist_vn[] = {
        41 | (19 << 16), /* CNK_CV_VN, size = 1 + 3 * 6 = 19 words */
        (3 << 16) | 0,
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)f2u(1.0F),
        (Sint32)f2u(0.0F),
        (Sint32)f2u(0.0F), /* lit */
        (Sint32)f2u(1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(0.0F),
        (Sint32)f2u(0.0F), /* dark */
        (Sint32)f2u(0.0F),
        (Sint32)f2u(1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(0.0F),
        (Sint32)f2u(0.0F), /* dark */
        255,
    };
    TestCnkModel toon_mdl = {
        .vlist = vlist_vn,
        .plist = plist_trans_tri,
        .center = {0, 0, 10.0F},
        .r = 5.0F,
    };
    set_chunk_light_direction(1.0F, 0.0F, 0.0F);
    set_chunk_light_intensity(1.0F, 0.0F);
    set_chunk_light_colors(0xffffffffU, 0xff333333U);
    draw_toon_model(&toon_mdl);
    uint32_t *tp_after_toon = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert((size_t)(tp_after_toon - tp_after_2pass) > 32U);

    /* 4. 64-byte hardware KM_SPRITE batcher (PVR_PCW_SPRITE | PVR_PCW_UV16). */
    assert(njSetTexture(&s_tex_list) == 1);
    unsigned spr_count = 1U;
    void *sq = hw_sprites_begin(0, 0x80ffffffU, &spr_count);
    assert(sq != NULL && spr_count == 1U);
    sq = hw_sprite_emit(sq, 16.0F, 24.0F, 80.0F, 88.0F, 0.5F, 0.0F, 0.0F, 1.0F,
                        1.0F);
    hw_sprites_end(sq);
    uint32_t *tp_after_spr = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    /* A sprite needs eight header words and 16 vertex words. */
    assert((size_t)(tp_after_spr - tp_after_toon) == 24U);
    assert((tp_after_toon[0] & 0xe7800009U) == 0xa2800009U);
    assert(tp_after_toon[8] == 0xf0000000U); /* Sprite quad EOL PCW */
    uint32_t expected_spr_tcw = tp_after_toon[3];
    uint32_t expected_spr_uv = tp_after_toon[2] & PVR_TSP_UV_MASK;
    assert(expected_spr_tcw != 0U);

    /* Scaled HUD digits follow hw_sprites_end. The texture address and UV
     * size must survive the switch to njDrawTexture. */
    NJS_TEXTURE_VTX digit_quad[4] = {
        {10.0F, 10.0F, 0.5F, 0.0F, 0.0F, 0xffffffffU},
        {10.0F, 26.0F, 0.5F, 0.0F, 1.0F, 0xffffffffU},
        {26.0F, 10.0F, 0.5F, 1.0F, 0.0F, 0xffffffffU},
        {26.0F, 26.0F, 0.5F, 1.0F, 1.0F, 0xffffffffU},
    };
    assert(njSetTextureNum(0) == 1);
    njDrawTexture(digit_quad, 4, (Int)njGetTextureNumG(), 1);
    uint32_t *tp_after_digit = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert((size_t)(tp_after_digit - tp_after_spr) == 40U);
    assert((tp_after_spr[0] & (PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) ==
           (PVR_PCW_GROUP_EN | (3U << PVR_PCW_STRIP_SHIFT)));
    assert(tp_after_spr[3] == expected_spr_tcw);
    assert((tp_after_spr[2] & PVR_TSP_UV_MASK) == expected_spr_uv);

    /* 5. Modifier volume chunk model into OPAQUE_MOD. */
    uint32_t *om_start = shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD);
    Sint32 mod_vlist[] = {
        34 | (10 << 16), /* CNK_CV, size = 1 + 3 * 3 = 10 words */
        (3 << 16) | 0,
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)f2u(1.0F),
        (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F),
        (Sint32)f2u(0.0F),
        (Sint32)f2u(1.0F),
        (Sint32)f2u(10.0F),
        255,
    };
    Sint16 mod_plist[] = {
        56, 4, 1, /* CNK_CO_P3, size = 4 shorts, 1 triangle */
        0,  1, 2, 255,
    };
    TestCnkModel mod_mdl = {
        .vlist = mod_vlist,
        .plist = mod_plist,
        .center = {0, 0, 10.0F},
        .r = 5.0F,
    };
    njControl3D(0);
    njCnkModDrawModel(&mod_mdl);
    uint32_t *om_after = shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD);
    assert((size_t)(om_after - om_start) >= 24U);
    assert((om_start[0] & PVR_PCW_GROUP_EN) != 0U);

    /* 6. Clean-room VQ debug font & 2D polygon band. */
    njInitPrint(NULL, 0, 0);
    readout_print(32, 48, "SHINE 60 FPS", 0xffffffffU);
    uint32_t *tp_after_print = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert(tp_after_print > tp_after_spr);
    njExitPrint();

    /* Loading submits frames without flipping. VBlank must preserve both the
     * displayed framebuffer and the shown count. */
    njRenderStart();
    njFlipFrameBuffer();
    njFlipFrameBuffer();
    uint32_t shown_loading = shine_hw_stats()->shown;
    uint32_t blanks_before = shine_hw_stats()->blanks;
    uint8_t fb_loading = shine_hw_stats()->display_fb;
    assert(shown_loading >= 1U);
    for (unsigned tick = 0; tick < 8U; ++tick) {
        uint32_t b0 = shine_hw_stats()->blanks;
        njRenderStart();
        assert(shine_hw_stats()->blanks == b0);
        shine_hw_host_fire_irq(0x08U, 0U); /* IRQ_VBLANK_IN */
    }
    assert(shine_hw_stats()->blanks == blanks_before + 8U);
    assert(shine_hw_stats()->shown == shown_loading);
    assert(shine_hw_stats()->display_fb == fb_loading);
    assert(shine_hw_stats()->ready_count == 0U);

    /* Intentional blank frame (njRenderStart + njFlipFrameBuffer) DOES flip
     * once CORE completes and the next VBlank arrives. */
    njRenderStart();
    njFlipFrameBuffer();
    shine_hw_host_fire_irq(0x04U | 0x08U,
                           0U); /* IRQ_RENDER_END_TSP | IRQ_VBLANK_IN */
    assert(shine_hw_stats()->shown == shown_loading + 1U);

    njExitTexture();
    njExitSystem();
}

static void overlap_wait_cb(void *arg)
{
    unsigned *calls = (unsigned *)arg;
    (*calls)++;
    /* Step pending TA list/Ch2 DMA + CORE + VBlank IRQs while wait_cb runs. */
    shine_hw_host_fire_irq(0x80U | (1U << 8) | (1U << 9) | (1U << 10) |
                               (1U << 21) | (1U << 19),
                           0U);
    shine_hw_host_fire_irq(0x04U | 0x08U, 0U);
}

static void test_overlap_wall_and_trans_mod_culling(void)
{
    shine_hw_host_reset_mock();
    njInitSystem(NJD_RESOLUTION_VGA, NJD_FRAMEBUFFER_MODE_RGB565, 1);
    njInitVertexBuffer(0, 0, -1, 0, 0);
    njInitMatrix(matrix_stack, 16, 0);
    njInit3D((NJS_VERTEX_BUF *)(void *)vertex_buf_raw, 256);

    NJS_CAMERA cam;
    njInitCamera(&cam);
    cam.px = 0.0F;
    cam.py = 0.0F;
    cam.pz = 0.0F;
    cam.vx = 0.0F;
    cam.vy = 0.0F;
    cam.vz = 1.0F;
    njSetCamera(&cam);

    /* 1. njRenderStart() must kick DMA and return WITHOUT blocking in
     * acquire_next_ta, so wait_cb armed afterward runs inside
     * njFlipFrameBuffer. */
    shine_hw_host_set_auto_progress(false);
    unsigned wait_calls = 0U;

    NJS_POLYGON_VTX tri[3] = {
        {300.0F, 220.0F, 0.5F, 0xffffffffU},
        {340.0F, 220.0F, 0.5F, 0xffffffffU},
        {320.0F, 260.0F, 0.5F, 0xffffffffU},
    };
    njDrawPolygon(tri, 3, 0);
    njRenderStart();
    assert(shine_hw_stats()->ta_busy == 1U);
    assert(wait_calls == 0U);

    kmSetWaitVsyncCallback(overlap_wait_cb, &wait_calls);
    njFlipFrameBuffer();
    assert(wait_calls > 0U);
    assert(shine_hw_stats()->ta_busy == 0U);
    kmSetWaitVsyncCallback(NULL, NULL);
    shine_hw_host_set_auto_progress(true);

    /* Without translucent receivers, skip all 300 tiles and the translucent
     * modifier transfer. */
    float mv[4 * 3] = {
        -2.0F, -2.0F, 15.0F, 2.0F, -2.0F, 15.0F,
        -2.0F, 2.0F,  15.0F, 2.0F, 2.0F,  20.0F,
    };
    Sint32 mod_vlist[2 + 4 * 3 + 1];
    mod_vlist[0] = 34 | ((1 + 4 * 3) << 16);
    mod_vlist[1] = 0 | (4 << 16);
    memcpy(&mod_vlist[2], mv, sizeof(mv));
    mod_vlist[2 + 12] = 255;
    Sint16 mod_plist[] = {56, 7, 2, 0, 1, 2, 1, 3, 2, 255};
    TestCnkModel mod_mdl = {
        .vlist = mod_vlist,
        .plist = mod_plist,
        .center = {0.0F, 0.0F, 17.0F},
        .r = 4.0F,
    };
    TestCnkObject mod_obj = {
        .evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL |
                     NJD_EVAL_BREAK,
        .model = &mod_mdl,
    };
    njControl3D(0x2000U); /* CTRL3D_TRANS_MODIFIER */
    scenery_modifier_draw(&mod_obj);
    assert(shine_hw_shared_trans_mod_bytes() > 0U);
    uint32_t expected_tm = shine_hw_shared_trans_mod_bytes();
    njRenderStart();
    assert(shine_hw_stats()->skipped_tm_tiles == 300U);
    assert(shine_hw_stats()->saved_tm_bytes == expected_tm);
    njFlipFrameBuffer();

    /* A P3 binding covers only an adjacent, verified program. Keep the
     * dynamic path for copied meshes or switched polygon lists. */
    struct {
        Sint32 pad;
        Sint16 p[12];
        Sint32 v[15];
        TestCnkModel mesh;
    } volume = {.p = {56, 8, 2, 0, 1, 2, 1, 3, 2, 0, 255, 0}};
    memcpy(volume.v, mod_vlist, sizeof mod_vlist);
    volume.v[14] |= 0x2000U << 16;
    volume.mesh = mod_mdl;
    volume.mesh.vlist = volume.v;
    volume.mesh.plist = volume.p;
    mod_obj.model = &volume.mesh;
    assert(volume.v + 15 == (Sint32 *)(void *)&volume.mesh);
    scenery_modifier_draw(&mod_obj);
    assert(shine_hw_shared_trans_mod_bytes() == expected_tm);
    Sint16 invalid[] = {56, 8, 2, 0, 1, 2, 1, 4, 2, 0, 255, 0};
    volume.mesh.plist = invalid;
    scenery_modifier_draw(&mod_obj);
    assert(shine_hw_shared_trans_mod_bytes() == expected_tm);
    njRenderStart();
    njFlipFrameBuffer();

    /* The test baker emitted a tetrahedron in slot zero. Preserve eight
     * closed-volume faces and reject a copied mesh or damaged binding. */
    njControl3D(0);
    struct {
        uint32_t padding;
        Sint16 poly[16];
        Sint32 v[15];
        TestCnkModel mesh;
    } baked = {.poly = {58, 12, 2, 4, 0, 1, 2, 3, 4, 2, 3, 0, 1, 0, 255, 0},
               .v = {34 | (13 << 16), 4 << 16, [14] = 0x400000ff}};
    baked.mesh.plist = baked.poly;
    baked.mesh.vlist = baked.v;
    const float points[] = {0, 0, 15, 1, 0, 15, 0, 1, 15, 0, 0, 16};
    const float light[] = {0, 0, 1};
    short indices[24];
    ProjectedShadow *extrusion = shadow_project_extrusion(points, 4, light, 10);
    const struct Mesh *mesh = (const struct Mesh *)&baked.mesh;
    uint32_t *om = shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD);
    assert(extrusion);
    TestCnkModel copy = baked.mesh;
    assert(!shadow_draw_mesh_contour(extrusion, (const struct Mesh *)&copy,
                                     indices));
    baked.v[14] = 0x800000ff;
    assert(!shadow_draw_mesh_contour(extrusion, mesh, indices));
    baked.v[14] = 0x400000ff;
    baked.poly[1] = 10;
    assert(!shadow_draw_mesh_contour(extrusion, mesh, indices));
    baked.poly[1] = 12;
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) == om);
    short expanded[27] = {[26] = 1234};
    assert(shadow_clipped_faces(mesh, 4, points, light, expanded) == 8);
    assert(expanded[24] == 0 && expanded[25] == 255 && expanded[26] == 1234);
    for (int i = 6; i < 24; i += 6) {
        int a = expanded[i], b = expanded[i + 2];
        assert(0 <= a && a < 4 && 0 <= b && b < 4);
        assert(expanded[i + 1] == b + 4 && expanded[i + 3] == a &&
               expanded[i + 4] == a + 4 && expanded[i + 5] == b + 4);
    }
    assert(!shadow_clipped_faces(mesh, 3, points, light, expanded));
    assert(shadow_draw_mesh_contour(extrusion, mesh, indices));
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) == om + 18U * 8U);
    njRenderStart();
    njFlipFrameBuffer();

    /* 3. Foreground ShinePvrWall hides a distant modifier volume and Chunk
     * mesh, and clears automatically when njSetCamera changes the view. */
    ShinePvrWall wall = {0};
    shine_pvr_wall_offer(&wall, shz_vec3_init(-16.0F, -16.0F, 0.1F),
                         shz_vec3_init(656.0F, -16.0F, 0.1F),
                         shz_vec3_init(-16.0F, 496.0F, 0.1F),
                         shz_vec3_init(656.0F, 496.0F, 0.1F), 640.0F, 480.0F);
    assert(wall.area > 0.0F);
    scene_wall_set(&wall);
    assert(scene_wall_hides_sphere(0.0F, 0.0F, 40.0F, 2.0F));

    /* Cull the volume at Z = 35..40 before writing either modifier list. */
    float far_mv[4 * 3] = {
        -1.0F, -1.0F, 35.0F, 1.0F, -1.0F, 35.0F,
        -1.0F, 1.0F,  35.0F, 1.0F, 1.0F,  40.0F,
    };
    Sint32 far_vlist[2 + 4 * 3 + 1];
    far_vlist[0] = 34 | ((1 + 4 * 3) << 16);
    far_vlist[1] = 0 | (4 << 16);
    memcpy(&far_vlist[2], far_mv, sizeof(far_mv));
    far_vlist[2 + 12] = 255;
    TestCnkModel far_mod = {.vlist = far_vlist, .plist = mod_plist};
    TestCnkObject far_obj = {
        .evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL |
                     NJD_EVAL_BREAK,
        .model = &far_mod,
    };
    uint32_t *om_before = shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD);
    njControl3D(0x2000U);
    scenery_modifier_draw(&far_obj);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) == om_before);

    /* Same address, header and endpoints after a reload. The second
     * point is now in front of the occluder. */
    far_mv[5] = 6.0F;
    memcpy(&far_vlist[2], far_mv, sizeof far_mv);
    scenery_modifier_draw(&far_obj);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) != om_before);

    /* Changing camera invalidates the previous view's wall occluder. */
    njSetCamera(&cam);
    assert(!scene_wall_hides_sphere(0.0F, 0.0F, 40.0F, 2.0F));

    njExitSystem();
}

static void test_pro_review_regressions(void)
{
    shine_hw_host_reset_mock();
    njInitSystem(NJD_RESOLUTION_VGA, NJD_FRAMEBUFFER_MODE_RGB565, 1);
    njInitVertexBuffer(0, 0, -1, 0, 0);
    njInitMatrix(matrix_stack, 16, 0);
    njInit3D((NJS_VERTEX_BUF *)(void *)vertex_buf_raw, 256);

    /* 1. njPointCameraInterest orthonormal basis at (1, 1, 0) & njClearMatrix
     * restoring njSetCamera instead of an earlier njSetView. */
    NJS_VIEW old_view;
    njInitView(&old_view);
    old_view.px = 50.0F;
    njSetView(&old_view);

    NJS_CAMERA cam;
    njInitCamera(&cam);
    njPointCameraInterest(&cam, 1.0F, 1.0F, 0.0F);
    float dot_lv = cam.lx.x * cam.vx + cam.lx.y * cam.vy + cam.lx.z * cam.vz;
    float dot_uv = cam.ly.x * cam.vx + cam.ly.y * cam.vy + cam.ly.z * cam.vz;
    float dot_lu =
        cam.lx.x * cam.ly.x + cam.lx.y * cam.ly.y + cam.lx.z * cam.ly.z;
    assert(fabsf(dot_lv) < 1e-4F);
    assert(fabsf(dot_uv) < 1e-4F);
    assert(fabsf(dot_lu) < 1e-4F);

    njInitCamera(&cam);
    cam.px = 7.0F;
    cam.vz = 1.0F;
    njSetCamera(&cam);
    NJS_MATRIX expected_cam;
    memcpy(&expected_cam, &_nj_view_matrix_, sizeof(expected_cam));
    njTranslate(NULL, 100.0F, 0.0F, 0.0F);
    njClearMatrix();
    assert(memcmp(&_nj_view_matrix_, &expected_cam, sizeof(expected_cam)) == 0);

    /* 2. Exact segment-to-OBB contact at t=0 on a 1,000-unit capsule and NaN
     * rejection. */
    NJS_BOX box = {{
        {-1.0F, -1.0F, -1.0F},
        {1.0F, -1.0F, -1.0F},
        {1.0F, 1.0F, -1.0F},
        {-1.0F, 1.0F, -1.0F},
        {-1.0F, -1.0F, 1.0F},
        {1.0F, -1.0F, 1.0F},
        {1.0F, 1.0F, 1.0F},
        {-1.0F, 1.0F, 1.0F},
    }};
    NJS_CAPSULE long_cap = {
        .c1 = {1.0F, 0.0F, 0.0F}, .c2 = {1001.0F, 0.0F, 0.0F}, .r = 0.1F};
    assert(njCollisionCheckBC(&box, &long_cap) == 1);
    NJS_SPHERE nan_sph = {.c = {0.0F / 0.0F, 0.0F, 0.0F}, .r = 1.0F};
    assert(njCollisionCheckBS(&box, &nan_sph) == 0);

    /* 3. njDrawPolygon2D(n=2, NJD_FILL) must not leave an unclosed header. */
    NJS_POINT2 pts2[2] = {{10.0F, 10.0F}, {50.0F, 50.0F}};
    NJS_POINT2COL p2c = {.p = pts2, .col = NULL, .tex = NULL, .num = 2};
    uint32_t *tp0 = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    njDrawPolygon2D(&p2c, 2, -10.0F, NJD_FILL | NJD_TRANSPARENT);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == tp0);

    /* 4. njPrint handles >256-byte formatted output without stack overflow. */
    njInitPrint(NULL, 0, 0);
    char big[320];
    memset(big, 'A', sizeof(big) - 1U);
    big[sizeof(big) - 1U] = '\0';
    njPrint(0, "%s", big);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) > tp0);
    njExitPrint();

    /* 5. Rectangle reload rejects out-of-bounds destination coordinates. */
    njInitTexture(texmem_slots, 16);
    static uint16_t rect_pixels[8 * 8];
    static NJS_TEXINFO rect_info;
    njSetTextureInfo(&rect_info, rect_pixels,
                     KM_TEXTURE_RECTANGLE | KM_TEXTURE_RGB565, 8, 8);
    s_tex_names[0] =
        (NJS_TEXNAME){.filename = &rect_info,
                      .attr = NJD_TEXATTR_TYPE_MEMORY | NJD_TEXATTR_GLOBALINDEX,
                      .texaddr = 777U};
    s_tex_list.nbTexture = 1;
    assert(njLoadTexture(&s_tex_list) == 1);
    assert(njSetTexture(&s_tex_list) == 1);
    Uint32 bad_rect[7] = {4U, 4U, 8U, 0U, 0U, 0U, 0U}; /* dst_x == width */
    assert(njReLoadRectangleTexturePartNum(
               0, rect_pixels, NJD_TEXATTR_TYPE_MEMORY, bad_rect) == -1);
    Uint32 ok_rect[7] = {4U, 4U, 4U, 4U, 0U, 0U, 0U};
    assert(njReLoadRectangleTexturePartNum(
               0, rect_pixels, NJD_TEXATTR_TYPE_MEMORY, ok_rect) == 1);

    /* 6. HW sprite batcher enforces remaining budget, rejects overlap, and
     * skips zero-area sprites. */
    unsigned sc = 1U;
    void *sq = hw_sprites_begin(0, 0xffffffffU, &sc);
    assert(sq != NULL && sc == 1U);
    assert(hw_sprites_begin(0, 0xffffffffU, &sc) == NULL);
    void *sq_zero = hw_sprite_emit(sq, 10.0F, 10.0F, 10.0F, 20.0F, 0.5F, 0.0F,
                                   0.0F, 1.0F, 1.0F);
    assert(sq_zero == sq);
    void *sq1 = hw_sprite_emit(sq, 10.0F, 10.0F, 20.0F, 20.0F, 0.5F, 0.0F, 0.0F,
                               1.0F, 1.0F);
    assert(sq1 != sq);
    void *sq2 = hw_sprite_emit(sq1, 30.0F, 10.0F, 40.0F, 20.0F, 0.5F, 0.0F,
                               0.0F, 1.0F, 1.0F);
    assert(sq2 == sq1); /* Clamped at budget == 1 */
    hw_sprites_end(sq2);

    /* 7. Multi-chunk vlist must not mis-select OCRAM, and Normal clipped 1-vtx
     * run emits zero unterminated VERTEX packets. */
    njInitCamera(&cam);
    cam.vz = 1.0F;
    njSetCamera(&cam);
    Sint32 multi_vlist[] = {
        34 | (4 << 16),     (1 << 16) | 0,
        (Sint32)f2u(-1.0F), (Sint32)f2u(-1.0F),
        (Sint32)f2u(10.0F), 34 | (7 << 16),
        (2 << 16) | 1,      (Sint32)f2u(1.0F),
        (Sint32)f2u(-1.0F), (Sint32)f2u(-5.0F),
        (Sint32)f2u(0.0F),  (Sint32)f2u(1.0F),
        (Sint32)f2u(-5.0F), 255,
    };
    Sint16 norm_plist[] = {
        (Sint16)(64 | (0x08 << 8)), 5, 1, 3, 0, 1, 2, 255,
    };
    TestCnkModel norm_mdl = {.vlist = multi_vlist, .plist = norm_plist};
    uint32_t *tp_norm0 = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    njCnkDrawModel(&norm_mdl);
    uint32_t *tp_norm1 = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    /* Only the 32B header (8 words) emitted; 1 visible vertex was dropped. */
    assert((size_t)(tp_norm1 - tp_norm0) == 8U);

    njExitTexture();
    njExitSystem();
}

/* Match the relative offsets from test_shine_skaters.fixture. The
 * pointers themselves have native host width and can move as a unit. */
static void test_skater_binding(void)
{
    test_init_and_xform();
    njControl3D(NJD_CONTROL_3D_SHADOW | 0x800);
    njSetConstantAttr(0xffffffffU, 0x800);
    _Alignas(32) unsigned char image[8192] = {0};
    TestCnkObject *root[2], rest[2][19] = {0};
    const struct Model *body[2];
    for (int n = 0; n < 2; ++n) {
        unsigned char *base = image + 4096 * n;
        root[n] = (TestCnkObject *)(void *)(base + 2048);
        body[n] = (const struct Model *)(void *)root[n];
        root[n]->child = rest[n];
        for (int i = 0; i < 18; ++i) {
            rest[n][i].child = rest[n] + i + 1;
        }
        TestCnkModel *mesh = (TestCnkModel *)(void *)(base + 560);
        rest[n][10].model = mesh;
        Sint16 p[22] = {0x0911, 2, -1, -1, 8, 2,  0x0241, 12, 1, -3,  10,
                        256,    0, 11, -1, 0, 10, 0,      0,  0, 255, 0};
        mesh->plist = (Sint16 *)(void *)(base + 216);
        memcpy(mesh->plist, p, sizeof(p));
        mesh->vlist = (Sint32 *)(void *)(base + 260);
        mesh->vlist[0] = 41 | (73 << 16);
        mesh->vlist[1] = 12 << 16;
        mesh->vlist[74] = (Sint32)0x800200ffU;
    }
    for (int i = 0; i < 7; ++i) {
        TestCnkModel *mesh = rest[0][10].model;
        mesh->plist[9] = i == 1 ? -32768 : -3;
        mesh->plist[10] = i == 2 ? -1 : 10;
        mesh->vlist[74] = (Sint32)(i == 3 ? 255U : 0x800200ffU);
        rest[1][18].child = i == 4 ? rest[1] : NULL;
        rest[1][17].child = i == 5 ? NULL : &rest[1][18];
        skater_bodies_prepare(body[0], body[1]);
        for (int k = 0; k < 2; ++k) {
            bound_skater = NULL;
            skater_receiver_begin(body[k]);
            assert(bound_skater == ((i == 0 || i == 6) ? body[k] : NULL));
            skater_receiver_end();
        }
    }
    skater_bodies_prepare(NULL, NULL);
    bound_skater = NULL;
    skater_receiver_begin(body[0]);
    assert(!bound_skater);
    skater_receiver_end();
    njExitSystem();
}

/* test_shine_models.example bakes this two-run layout for the host too.
 * Compare every output word, including a second draw with live edits. */
static void test_model_programs(void)
{
    struct {
        Sint16 p[32];
        Sint32 v[12];
        TestCnkModel mesh;
    } data = {.p = {0x0913, 4, -1,  -1, -1, -1, 8, 2, 0x0b41, 12, 1,
                    -3,     0, 256, 0,  2,  -1, 0, 1, 0,      0,  0,
                    0x0940, 6, 1,   3,  0,  2,  1, 0, 255,    0},
              .v = {34 | (10 << 16), 3 << 16, (Sint32)f2u(-1), (Sint32)f2u(-1),
                    (Sint32)f2u(10), (Sint32)f2u(1), (Sint32)f2u(-1),
                    (Sint32)f2u(10), 0, (Sint32)f2u(1), (Sint32)f2u(10), 255}};
    data.mesh.vlist = data.v;
    data.mesh.plist = data.p;
    assert((void *)(data.v + 12) == (void *)&data.mesh);
    void (*draw[])(void *) = {njCnkEasyDrawModel, draw_toon_model,
                              njCnkSimpleDrawModel, njCnkDrawModel};
    for (unsigned i = 0; i < sizeof(draw) / sizeof(draw[0]); ++i) {
        test_init_and_xform();
        njClearMatrix();
        shine_hw_begin_scene();
        ninja_push_cursors();
        njControl3D(0);
        for (int j = 0; j < 3; ++j) {
            data.p[13] = j * 128;
            data.p[3] = (Sint16)(0x80ff + j * 0x300);
            ShineHwList list = SHINE_HW_LIST_TRANS_POLY;
            uint32_t *plain = shine_hw_list_cursor(list);
            data.v[11] = 255;
            draw[i](&data.mesh);
            uint32_t *baked = shine_hw_list_cursor(list);
            assert(baked > plain);
            data.v[11] = (Sint32)(j == 2 ? 0xffff00ffU : 0x800000ffU);
            draw[i](&data.mesh);
            uint32_t *end = shine_hw_list_cursor(list);
            assert(end - baked == baked - plain);
            assert(!memcmp(plain, baked, (baked - plain) * sizeof(uint32_t)));
        }
        if (i == 0 || i == 2) {
            /* Keep a live specular after the diffuse. Compare the
             * interpreter with two successive compiled submissions, a
             * temporary color override, and restoring the old bytes. */
            Sint16 header = data.p[8];
            data.p[8] = 0x1941;
            data.p[0] = 0x2515;
            for (unsigned mode = 0; mode < 4; ++mode) {
                ShineHwList which = SHINE_HW_LIST_TRANS_POLY;
                data.p[4] = (Sint16)(mode ? 0x4567 : 0x3456);
                data.p[5] = (Sint16)(mode == 1 ? 0x7012 : 0x5123);
                data.v[11] = 255;
                uint32_t *reference = shine_hw_list_cursor(which);
                draw[i](&data.mesh);
                uint32_t *next = shine_hw_list_cursor(which);
                size_t bytes = (size_t)(next - reference) * sizeof(*next);
                assert(bytes);
                data.v[11] = (Sint32)0x800000ffU;
                for (int pass = 0; pass < 3; ++pass) {
                    draw[i](&data.mesh);
                    uint32_t *after = shine_hw_list_cursor(which);
                    assert((size_t)(after - next) * sizeof(*next) == bytes);
                    assert(!memcmp(reference, next, bytes));
                    next = after;
                    if (pass == 1) {
                        njControl3D(mode & 1
                                        ? NJD_CONTROL_3D_OFFSET_MATERIAL
                                        : NJD_CONTROL_3D_CONSTANT_MATERIAL);
                        draw[i](&data.mesh);
                        next = shine_hw_list_cursor(which);
                        njControl3D(0);
                    }
                }
            }
            data.p[8] = header;
            data.p[0] = 0x0913;
            data.p[4] = data.p[5] = -1;

            /* Skip all-local strips past a side of the main view. The
             * blend selected by the skipped material must remain active. */
            ShineHwList alpha = SHINE_HW_LIST_TRANS_POLY;
            uint32_t *mark = shine_hw_list_cursor(alpha);
            for (int side = 0; side < 4; ++side) {
                float dist = (side & 1) ? -40 : 40;
                njClearMatrix();
                njTranslate(NULL, side < 2 ? dist : 0, side < 2 ? 0 : dist, 0);
                _nj_current_ctx_->TSPPARAMBUFFER &=
                    ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK);
                draw[i](&data.mesh);
                assert(shine_hw_list_cursor(alpha) == mark);
                const uint32_t blend = PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK;
                assert((_nj_current_ctx_->TSPPARAMBUFFER & blend) ==
                       ((0x0913U << 18) & blend));
            }
            if (i == 0) {
                /* The rear vertex flips sides after division. Only the
                 * signed half-space test proves the clipped strip hidden. */
                data.v[4] = (Sint32)f2u(-4);
                for (int side = 0; side < 4; ++side) {
                    float dist = (side & 1) ? -40 : 40;
                    njClearMatrix();
                    njTranslate(NULL, side < 2 ? dist : 0, side < 2 ? 0 : dist,
                                0);
                    draw[i](&data.mesh);
                    assert(shine_hw_list_cursor(alpha) == mark);
                }
                /* Two offscreen ends can cross into view at the near
                 * plane. Move the rear vertex across the same side. */
                data.v[2] = (Sint32)f2u(-64);
                njClearMatrix();
                njTranslate(NULL, 40, 0, 0);
                draw[i](&data.mesh);
                assert(shine_hw_list_cursor(alpha) > mark);
                mark = shine_hw_list_cursor(alpha);
                data.v[2] = (Sint32)f2u(-1);
                data.v[4] = (Sint32)f2u(10);
            }
            /* One point inside the viewport or an extreme projection
             * requires the full path. */
            njClearMatrix();
            njTranslate(NULL, 1200, 0, 0);
            draw[i](&data.mesh);
            assert(shine_hw_list_cursor(alpha) > mark);
            mark = shine_hw_list_cursor(alpha);
            njClearMatrix();
            njTranslate(NULL, -10, 0, 0);
            draw[i](&data.mesh);
            assert(shine_hw_list_cursor(alpha) > mark);
            njClearMatrix();
            int simple = i == 2;
            struct Mesh *mesh = (struct Mesh *)&data.mesh;
            data.v[11] = 255;
            assert(!draw_depth_joint(mesh, 1.0F, simple));
            data.v[11] = (Sint32)0x800000ffU;
            njControl3D(NJD_CONTROL_3D_MODEL_CLIP);
            assert(!draw_depth_joint(mesh, 1.0F, simple));
            njControl3D(0);
            assert(!draw_depth_joint(mesh, 0.0F, simple));

            /* Reference the two-pass depth walker, including its write to
             * the public projection buffer between the two calls. */
            ShineHwList list = SHINE_HW_LIST_TRANS_POLY;
            uint32_t *plain = shine_hw_list_cursor(list);
            float depth = -1.75F;
            data.mesh.plist = NULL;
            draw[i](&data.mesh);
            float *v = (float *)(void *)_nj_vertex_buf_ + (simple ? 3 : 2);
            for (int j = 0; j < 3; ++j, v += simple ? 8 : 4) {
                *v = -*v / depth;
            }
            data.mesh.plist = data.p;
            data.mesh.vlist = NULL;
            draw[i](&data.mesh);
            data.mesh.vlist = data.v;
            uint32_t *baked = shine_hw_list_cursor(list);
            assert(baked > plain);
            assert(draw_depth_joint(mesh, depth, simple));
            ninja_flush_stream();
            uint32_t *end = shine_hw_list_cursor(list);
            assert(end - baked == baked - plain);
            assert(!memcmp(plain, baked, (baked - plain) * sizeof(uint32_t)));
        }
        njExitSystem();
    }
}

const CrowdBody *crowd_models[4][59];

static void test_compiled_crowd(void)
{
    test_init_and_xform();
    /* Joint 2 replaces slot zero. Its strip still uses the other two
     * vertices from joint 1, with new texture coordinates. */
    Sint32 a[] = {41 | (19 << 16),
                  3 << 16,
                  (Sint32)f2u(-1),
                  0,
                  (Sint32)f2u(10),
                  0,
                  0,
                  (Sint32)f2u(-1),
                  0,
                  (Sint32)f2u(-1),
                  (Sint32)f2u(10),
                  0,
                  0,
                  (Sint32)f2u(1),
                  0,
                  (Sint32)f2u(1),
                  (Sint32)f2u(10),
                  0,
                  0,
                  (Sint32)f2u(-1),
                  255};
    Sint32 b[] = {
        0x8029 | (7 << 16), 1 << 16, (Sint32)f2u(1), 0, (Sint32)f2u(10), 0, 0,
        (Sint32)f2u(-1),    255};
    Sint16 p[] = {0x2511, 2, -1, -1,  0x641, 11, 1, 3,   0,
                  0,      0, 1,  -64, 0,     2,  0, 256, 255};
    Sint16 q[] = {0x2511, 2,   -1, -1, 0x641, 11, 1, -3,  0,
                  256,    256, 1,  64, 0,     2,  0, 256, 255};
    TestCnkModel first = {.vlist = a, .plist = p},
                 second = {.vlist = b, .plist = q};
    const CrowdJoint joints[] = {{a, 3, 0, 0}, {b, 1, 0, 0}};
    const float white = 255 * 0.00392157F;
    const CrowdPaint paint = {
        0x94000000U, 0, 0, 1, {white, white, white, white}};
    const CrowdRun run = {&paint, 6, 2};
    const ShineLitCorner corners[] = {
        {0, 0xe000, 0, 0},       {1, 0xe000, -256, 0}, {2, 0xf000, 0, 1024},
        {3, 0xe000, 1024, 1024}, {1, 0xe000, 256, 0},  {2, 0xf000, 0, 1024}};
    ShineLitSample samples[6];
    for (unsigned i = 0; i < 6; ++i) {
        assert(shine_lit_sample(
            samples + i, corners[i].point, corners[i].command == 0xf000,
            corners[i].u / 1024.0F, corners[i].v / 1024.0F));
    }
    const CrowdBody body = {&first, joints, &run, samples, 2,    1,
                            6,      4,      0,    1,       NULL, NULL};
    shine_hw_begin_scene();
    ninja_push_cursors();
    njClearMatrix();
    njControl3D(0xc22);
    njSetConstantAttr(~0U, 0x800U);
    uint32_t *before = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    njCnkEasyDrawModel(&first);
    njCnkEasyDrawModel(&second);
    uint32_t *reference = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    assert(reference == before + 64);
    assert(!begin_crowd_pose(&body, &second));
    const CrowdBounds bounds[] = {{4, 4, 4, 4}, {24, 4, 4, 4}};
    CrowdBody bounded = body;
    bounded.bounds = bounds;
    /* Collected ground stays valid across disabled and ordinary depth
     * writes. An unconditional depth write ends it. */
    ShineOccluder *roads;
    unsigned *surface_count, capacity;
    float exit_y;
    shadow_ground_precollect();
    assert(shadow_ground_target(&roads, &surface_count, &capacity, &exit_y));
    assert(capacity && !*surface_count);
    *surface_count = 1;
    KMVERTEXCONTEXT ctx = *_nj_current_ctx_;
    ctx.RenderState = KM_DEPTHMODE | KM_ZWRITEDISABLE;
    ctx.DepthMode = KM_ALWAYS;
    ctx.bZWriteDisable = 1;
    ninja_rebuild_context(&ctx);
    assert(*surface_count == 1);
    ctx.bZWriteDisable = 0;
    ctx.DepthMode = KM_GREATER;
    ninja_rebuild_context(&ctx);
    assert(*surface_count == 1);
    ctx.DepthMode = KM_ALWAYS;
    ninja_rebuild_context(&ctx);
    assert(!*surface_count);
    assert(shadow_ground_target(&roads, &surface_count, &capacity, &exit_y));
    shadow_ground_discard_precollect();
    njTranslate(NULL, 14.0F, 0, 10.0F);
    assert(begin_crowd_pose(&bounded, &first));
    assert(cull_crowd_pose(&bounded, 0, true));
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == reference);
    assert(begin_crowd_pose(&bounded, &first));
    assert(!cull_crowd_pose(&bounded, 1, true));
    assert(!end_crowd_pose());
    njScale(NULL, -6.0F, 1.0F, 1.0F);
    assert(begin_crowd_pose(&bounded, &first));
    assert(!cull_crowd_pose(&bounded, 0, true));
    assert(!end_crowd_pose());
    njClearMatrix();
    njTranslate(NULL, -14.0F, 0, 2.5F);
    assert(begin_crowd_pose(&bounded, &first));
    assert(!cull_crowd_pose(&bounded, 0, true));
    assert(!end_crowd_pose());
    njClearMatrix();
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints);
    assert(!end_crowd_pose());
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints + 1);
    project_crowd_joint(joints);
    assert(!end_crowd_pose());
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints);
    b[4] = (Sint32)f2u(0.5F);
    project_crowd_joint(joints + 1);
    assert(!end_crowd_pose());
    b[4] = (Sint32)f2u(10);
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints);
    project_crowd_joint(joints + 1);
    project_crowd_joint(joints + 2);
    assert(!end_crowd_pose());
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints);
    project_crowd_joint(joints + 1);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == reference);
    assert(end_crowd_pose());
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == reference);
    assert(begin_crowd_pose(&body, &first));
    project_crowd_joint(joints);
    project_crowd_joint(joints + 1);
    assert(end_crowd_pose());
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == reference);
    njGetkmPointer();
    assert(shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY) == reference + 112);
    assert(!memcmp(reference, reference + 56, 56 * sizeof(*reference)));
    assert(!memcmp(reference, before, 4 * 32));
    assert(!memcmp(reference + 32, before + 40, 3 * 32));
    /* In the close view the second joint overwrites point zero between
     * surfaces of the same paint. Include a signed strip, a light cut,
     * a clipped joint and the transition to alpha blending. */
    struct {
        Sint16 list[18];
        Sint32 vertices[21];
    } part[2];
    memcpy(part[0].list, p, sizeof(p));
    memcpy(part[1].list, q, sizeof(q));
    part[0].list[7] = -3;
    part[1].list[7] = 3;
    memcpy(part[0].vertices, a, sizeof(a));
    memcpy(part[1].vertices, b, sizeof(b));
    first.vlist = part[0].vertices;
    first.plist = part[0].list;
    second.vlist = part[1].vertices;
    second.plist = part[1].list;
    CrowdJoint near[] = {{first.vlist, 3, 0, 0}, {second.vlist, 1, 0, 0}};
    CrowdSurface surfaces[] = {
        {-11, 1, CROWD_NEW_PAINT | CROWD_LOCAL | CROWD_END_JOINT | CROWD_UVN},
        {-11, 1, CROWD_END_JOINT | CROWD_UVN}};
    CrowdBody cel = body;
    cel.joints = near;
    cel.surfaces = surfaces;
    cel.bounds = bounds;
    crowd_models[0][0] = crowd_models[3][58] = &cel;
    assert(!begin_crowd_cel(&body));
    njControl3D(0);
    assert(!begin_crowd_cel(&cel));
    set_chunk_light_direction(0, 0, 1);
    set_chunk_light_intensity(1, 0);
    for (int pass = 0; pass < 4; ++pass) {
        njControl3D((pass & 1) ? 0xc22 : 0x402);
        part[1].vertices[4] = (Sint32)f2u((pass & 2) ? 0.5F : 10.0F);
        ShineHwList list =
            (pass & 1) ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
        uint32_t *raw = (uint32_t *)_nj_vertex_buffer_.pCurrentPtr[list];
        memset(raw, 0, 2 * (1 + 2 * 7) * 32);
        begin_toon_draw();
        draw_toon_joint(&first);
        draw_toon_joint(&second);
        ninja_flush_stream();
        uint32_t *baked = (uint32_t *)_nj_vertex_buffer_.pCurrentPtr[list];
        assert(baked >= raw + 4 * 8);
        njTranslate(NULL, 0, -14.0F, 10.0F);
        assert(begin_crowd_cel(&cel));
        assert(cull_crowd_pose(&cel, 0, false));
        njClearMatrix();
        assert(begin_crowd_cel(&cel));
        assert(!cull_crowd_pose(&cel, 0, false));
        draw_crowd_cel_joint(near);
        draw_crowd_cel_joint(near + 1);
        end_crowd_cel();
        ninja_flush_stream();
        assert((uint32_t *)_nj_vertex_buffer_.pCurrentPtr[list] - baked ==
               baked - raw);
        assert(!memcmp(raw, baked, (baked - raw) * sizeof(*raw)));
    }
    crowd_models[0][0] = crowd_models[3][58] = NULL;
    first.vlist = a;
    first.plist = p;
    njControl3D(0xc22);
    /* A recycled polygon address must not retain the old UV. */
    p[9] = 128;
    uint32_t *changed = shine_hw_list_cursor(SHINE_HW_LIST_TRANS_POLY);
    njCnkEasyDrawModel(&first);
    assert(changed[12] == f2u(0.5F));
    njControl3D(0);
    njSetConstantAttr(~0U, 0U);
    njExitSystem();
}

Int njCnkModelClip(TestCnkModel *model);

static void test_short_toon_strip_bounds(void)
{
    test_init_and_xform();
    njClearMatrix();
    shine_hw_begin_scene();
    ninja_push_cursors();
    njControl3D(0);
    /* Only the first strip makes a triangle. Subtracting two corners
     * for the empty second strip would reserve just two packets. */
    Sint32 points[] = {34 | (10 << 16), 3 << 16,         (Sint32)f2u(-1),
                       (Sint32)f2u(-1), (Sint32)f2u(10), (Sint32)f2u(1),
                       (Sint32)f2u(-1), (Sint32)f2u(10), 0,
                       (Sint32)f2u(1),  (Sint32)f2u(10), 255};
    Sint16 strips[] = {0x0911, 2, -1, (Sint16)0x80ff, 0x0940, 6, 2, 3, 0, 2,
                       1,      0, 255};
    TestCnkModel model = {.vlist = points, .plist = strips};
    ShineHwList list = SHINE_HW_LIST_TRANS_POLY;
    uint32_t *start = shine_hw_list_cursor(list);
    draw_toon_model(&model);
    uint32_t *after = shine_hw_list_cursor(list);
    assert(after == start + 4 * 8);
    uint32_t *limit = after + shine_hw_list_room(list, after) / 4U;
    uint32_t *tail = limit - 2 * 8;
    shine_hw_list_commit(list, tail);
    ninja_pull_cursors();
    tail[0] = limit[0] = 0xfeed1234U;
    draw_toon_model(&model);
    assert(shine_hw_stats()->list_faults != 0);
    assert(shine_hw_list_cursor(list) == tail);
    assert(tail[0] == 0xfeed1234U && limit[0] == 0xfeed1234U);
    njExitSystem();
}

static void test_scaled_sphere_and_toon_capacity(void)
{
    test_init_and_xform();
    njClearMatrix();
    TestCnkModel model = {.center = {0, 0, 0}, .r = 1.0F};
    njTranslate(NULL, 14.0F, 0, 10.0F);
    assert(njCnkModelClip(&model));
    njScale(NULL, -6.0F, 1.0F, 1.0F);
    assert(!njCnkModelClip(&model));
    njClearMatrix();

    /* A conservative estimate should not discard a complete strip that
     * fits the last 31 packets. Leave a sentinel in the reserved EOL. */
    shine_hw_begin_scene();
    ninja_push_cursors();
    njControl3D(0);
    ShineHwList list = SHINE_HW_LIST_TRANS_POLY;
    uint32_t *base = shine_hw_list_cursor(list);
    uint32_t room = shine_hw_list_room(list, base) / 32U;
    assert(room > 226);
    uint32_t *tail = base + 8U * (room - 31U);
    shine_hw_list_commit(list, tail);
    ninja_pull_cursors();
    tail[31 * 8] = 0xfeed1234U;
    ShineSqStream stream;
    ShineHwList actual;
    assert(ninja_open_bounded_stream(list, 226, &stream, &actual));
    assert(actual == list && stream.sq != tail);
    for (unsigned i = 0; i < 31 * 8; ++i) {
        *stream.sq++ = i;
    }
    ninja_close_bounded_stream(actual, &stream);
    ninja_flush_stream();
    assert(shine_hw_list_cursor(list) == tail + 31 * 8);
    assert(shine_hw_stats()->list_faults == 0U);
    for (unsigned i = 0; i < 31 * 8; ++i) {
        assert(tail[i] == i);
    }
    assert(ninja_open_bounded_stream(list, 5, &stream, &actual));
    stream.sq += 8;
    ninja_close_bounded_stream(actual, &stream);
    assert(tail[31 * 8] == 0xfeed1234U);
    assert(shine_hw_stats()->list_faults != 0U);
    njExitSystem();
}

static void test_model_stream_switches(void)
{
    test_init_and_xform();
    shine_hw_begin_scene();
    ninja_push_cursors();
    njControl3D(0);
    ShineHwList list = SHINE_HW_LIST_TRANS_POLY, actual;
    uint32_t *base = shine_hw_list_cursor(list);
    unsigned room = shine_hw_list_room(list, base) / 32U;
    assert(room > 100U);
    uint32_t *tail = base + (room - 40U) * 8U;
    shine_hw_list_commit(list, tail);
    ninja_pull_cursors();
    tail[40 * 8] = 0xfefefefeU;

    /* A wheel can extend an open list only if the cursor and submission
     * epoch still match. */
    ShineSqStream *direct =
        ninja_model_stream(SHINE_HW_LIST_OPAQUE_POLY, 8, &actual);
    assert(direct && actual == SHINE_HW_LIST_OPAQUE_POLY);
    uint32_t *at = direct->sq;
    uint32_t epoch = ninja_stream_epoch[actual];
    assert(ninja_continue_opaque(at, epoch) == direct);
    direct->sq += 8;
    assert(!ninja_continue_opaque(at, epoch));
    assert(ninja_continue_opaque(at + 8, epoch) == direct);
    assert(ninja_model_stream(actual, 8, &actual) == direct);
    assert(!ninja_continue_opaque(at + 8, epoch));
    epoch = ninja_stream_epoch[actual];
    assert(ninja_continue_opaque(at + 8, epoch) == direct);
    ninja_flush_stream();
    assert(!ninja_continue_opaque(at + 8, epoch));

    /* A following contour sees the first joint's consumption before the
     * entire skater is published. Room includes the driver's EOL slot. */
    uint32_t *om = shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD);
    uint32_t first = ninja_opaque_modifier_room();
    assert(first == shine_hw_list_room(SHINE_HW_LIST_OPAQUE_MOD, om));
    ShineSqStream *stream =
        ninja_model_stream(SHINE_HW_LIST_OPAQUE_MOD, 42, &actual);
    assert(stream && actual == SHINE_HW_LIST_OPAQUE_MOD);
    assert(!ninja_continue_opaque(stream->sq, ninja_stream_epoch[actual]));
    stream->sq += 42 * 8;
    assert(ninja_opaque_modifier_room() == first - 42 * 32);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) == om);
    stream = ninja_model_stream(list, 16, &actual);
    assert(shine_hw_list_cursor(SHINE_HW_LIST_OPAQUE_MOD) == om + 42 * 8);
    assert(ninja_opaque_modifier_room() == first - 42 * 32);
    assert(stream && actual == list && stream->sq == tail);
    stream->sq += 16 * 8;
    stream = ninja_model_stream(list, 8, &actual);
    assert(stream && actual == list && stream->sq == tail + 16 * 8);
    assert(shine_hw_list_cursor(list) == tail);
    stream->sq += 8 * 8;

    /* The estimate is larger than the previous 1024-packet staging arena.
     * A different writer must see the actual 16 packets committed first. */
    stream = ninja_model_stream(list, 7729, &actual);
    assert(stream && actual == list && stream->sq != tail + 24 * 8);
    for (unsigned i = 0; i < 16 * 8; ++i) {
        *stream->sq++ = i;
    }
    ShineSqStream other;
    assert(ninja_open_stream(SHINE_HW_LIST_OPAQUE_POLY, 1, &other, &actual));
    assert(actual == SHINE_HW_LIST_OPAQUE_POLY);
    assert(shine_hw_list_cursor(list) == tail + 40 * 8);
    assert(!shine_hw_stats()->list_faults);
    for (unsigned i = 0; i < 16 * 8; ++i) {
        assert(tail[24 * 8 + i] == i);
    }
    ninja_close_stream(actual, &other);
    assert(tail[40 * 8] == 0xfefefefeU);
    assert(ninja_open_bounded_stream(list, 1025, &other, &actual));
    ninja_cancel_stream();
    assert(!ninja_open_bounded_stream(list, UINT32_MAX, &other, &actual));
    assert(shine_hw_stats()->list_faults);
    assert(tail[40 * 8] == 0xfefefefeU);
    njExitSystem();
}

int main(void)
{
    test_init_and_xform();
    test_textures_and_compaction();
    test_material_channels();
    test_cnk_models_toon_and_hw_sprites();
    test_projected_near_clips();
    test_overlap_wall_and_trans_mod_culling();
    test_pro_review_regressions();
    test_model_programs();
    test_skater_binding();
    test_compiled_crowd();
    test_model_stream_switches();
    test_short_toon_strip_bounds();
    test_scaled_sphere_and_toon_capacity();
    return 0;
}
