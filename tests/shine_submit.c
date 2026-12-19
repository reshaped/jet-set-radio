/* The real game adapter with a host texture table and software TA cursors. */
#define MACHINE_H
#define NINJA_ZAM_H
#include <assert.h>
#include "../engine/dc/shine_submit.c"

static NJS_TEXMEMLIST slots[2];
static NJS_TEXNAME name;
static NJS_TEXLIST textures = {&name, 1};
static ShineResident banks[2];
static uint8_t prepared[2];
bool ninja_texture_bindings_dirty;
void shine_cache_forget_bindings(void)
{
    memset(prepared, 0, sizeof prepared);
}
static unsigned binds, faults, rejects, opaque, neon;
static PKMDWORD cursors[SHINE_HW_LIST_COUNT];
static _Alignas(32) uint32_t out[32 * 8];
static unsigned room = 32;
NJS_TEXMEMLIST *_nj_texmemlist = slots;
Uint32 _nj_texmemsize = 2, _nj_sq_base_, _nj_control_3d_flag_;
Float _nj_scr_aspect_x_ = 1, _nj_scr_aspect_y_ = -1, _nj_near_clip_ = 1;
NJS_SCREEN _nj_screen_ = {
    .w = 640, .h = 480, .dist = 320, .cx = 320, .cy = 240};
KMVERTEXBUFFDESC _nj_vertex_buffer_ = {.pCurrentPtr = cursors};

void *shine_texture_list(int stage, unsigned group, unsigned slot)
{
    assert(stage == 3 && !group && !slot);
    ++binds;
    return &textures;
}
ShineResident *shine_cache_bank(unsigned id)
{
    return banks + id;
}
unsigned shine_select_meshes(int stage, unsigned cell,
                             const ShineResident *bank,
                             const ShineSphereView *view, uint16_t *ids)
{
    (void)stage;
    (void)cell;
    (void)bank;
    (void)view;
    ids[0] = 0;
    return 1;
}
uint32_t ninja_stream_epoch[SHINE_HW_LIST_COUNT];
uint32_t shine_hw_list_room(ShineHwList list, const void *p)
{
    assert(list == SHINE_HW_LIST_OPAQUE_POLY);
    if (room == ~0U) {
        return UINT32_MAX;
    }
    return room ? (room - ((const uint32_t *)p - out) / 8) * 32U : 0U;
}
void shine_hw_list_commit(ShineHwList list, uint32_t *cursor)
{
    (void)list;
    (void)cursor;
}
void ninja_list_limit_fault(void)
{
    ++faults;
}
void shine_hw_reject_scene(void)
{
    ++rejects;
}
void shine_hw_mark_opaque_written(void)
{
    ++opaque;
}
void ninja_flush_stream(void)
{
}
void ninja_ensure_ta_ready(void)
{
}
void scene_wall_clear(void)
{
}
void scene_wall_set(const ShinePvrWall *wall)
{
    (void)wall;
}
void ninja_cover_tm_receiver(ShineReceiver bounds)
{
    (void)bounds;
}
void njControl3D(Uint32 flags)
{
    assert(flags == NJD_CONTROL_3D_SHADOW);
}
void shine_count_world(const ShineWorldStats *stats)
{
    (void)stats;
}
int shadow_ground_target(ShineOccluder **surfaces, unsigned **count,
                         unsigned *capacity, float *exit_y)
{
    (void)surfaces;
    (void)count;
    (void)capacity;
    (void)exit_y;
    return 0;
}
int shine_has_neon(unsigned cell)
{
    return cell == 1;
}
void draw_stage3_group4(int cell)
{
    assert(cell == 1 && cursors[0] == (void *)(out + 4 * 8));
    ++neon;
}

int main(void)
{
    shz_mat4x4_t m;
    shz_mat4x4_init_identity(&m);
    shz_xmtrx_load_4x4(&m);
    struct {
        ShineWorldPos pos[3];
        ShineWorldCorner16 corners[3];
    } data = {.pos = {{0, 0, 3}, {1, 0, 3}, {0, 1, 3}},
              .corners = {{0, 0, 0, ~0U},
                          {16, 0, 0, ~0U},
                          {32, SHINE_CORNER_EOL, 0, ~0U}}};
    const unsigned flags = SHINE_WFLAG_TEXTURED | SHINE_WFLAG_UV16;
    ShineWorldBlock block = {.low = {0, 0, 3},
                             .high = {1, 1, 3},
                             .pos_count = 3,
                             .corner_count = 3,
                             .flags = flags,
                             .corner_mode = SHINE_CORNER_UV16,
                             .corner_offset = sizeof data.pos};
    ShineWorldMaterialDesc material[2] = {
        {.pcw = 0x8080000b, .isp = 0xc2c00000, .flags = flags},
        {.pcw = 0x8080000b, .isp = 0xc2c00000, .flags = flags}};
    ShineWorldCell mesh = {.count = {2}};
    uint16_t refs[2] = {0}, stamps[2] = {0};
    ShinePvrHeader headers[2];
    for (unsigned i = 0; i < 2; ++i) {
        banks[i].bound_lists = &prepared[i];
        banks[i].scene = (ShineWorldScene){.blob = (void *)&data,
                                           .blocks = &block,
                                           .material_descs = material + i,
                                           .cells = &mesh,
                                           .refs = refs,
                                           .block_count = 1,
                                           .material_count = 1,
                                           .cell_count = 1,
                                           .ref_count = 2,
                                           .headers = headers + i,
                                           .stamps = stamps + i};
    }
    uint8_t cells[] = {0, 1, 2};
    ShineSelection s = {.count = 2,
                        .ids = {0, 1},
                        .owner = {0, 2},
                        .cells = cells,
                        .cell_count = 3};
    cursors[0] = (void *)out;
    name.texaddr = (uint32_t)(uintptr_t)&slots[1];
    slots[1].texparambuffer = 0x1234;
    slots[1].count = 1;
    /* A freed surface can retain its old hardware word. */
    assert(shine_submit(3, &s) == SHNW_TEXTURE);
    slots[1].texaddr = TEXMEM_LOADED;
    slots[1].count = 0;
    assert(shine_submit(3, &s) == SHNW_TEXTURE);
    slots[1].count = 1;
    ++name.texaddr;
    assert(shine_submit(3, &s) == SHNW_TEXTURE);
    --name.texaddr;
    material[1].tex_index = 1;
    assert(shine_submit(3, &s) == SHNW_TEXTURE);
    material[1].tex_index = 0;
    room = 0;
    assert(shine_submit(3, &s) == SHNW_FULL && faults == 1 && rejects == 1);
    assert(!opaque && !neon && !out[0] && cursors[0] == (void *)out);
    binds = 0;
    ninja_texture_bindings_dirty = true;
    room = 8;
    assert(shine_submit(3, &s) == SHNW_DRAWN);
    assert(neon == 1 && binds == 2 && cursors[0] == (void *)(out + 64));
    assert(out[3] == 0x1234 && out[35] == 0x1234);
    /* Both pictures share bindings. A VRAM move must refresh both even
     * though the game still passes the very same texture names. */
    assert(!ninja_texture_bindings_dirty);
    cursors[0] = (void *)out;
    assert(shine_submit(3, &s) == SHNW_DRAWN);
    assert(binds == 2 && neon == 2);
    ninja_texture_bindings_dirty = true;
    slots[1].texparambuffer = 0x5678;
    cursors[0] = (void *)out;
    room = 7;
    assert(shine_submit(3, &s) == (SHNW_DRAWN | SHNW_FULL));
    assert(binds == 4 && faults == 2 && rejects == 2 && out[3] == 0x5678 &&
           cursors[0] == (void *)(out + 32));
    /* Consecutive banks in one cell share the PVR header until a neon draw
     * interrupts them. */
    s.owner[1] = 0;
    s.cell_count = 1;
    cursors[0] = (void *)out;
    room = 8;
    assert(shine_submit(3, &s) == SHNW_DRAWN);
    assert(cursors[0] == (void *)(out + 56));
    cursors[0] = (void *)out;
    ninja_texture_bindings_dirty = true;
    slots[1].count = 0;
    assert(shine_submit(3, &s) == SHNW_TEXTURE);
    assert(cursors[0] == (void *)out && !prepared[0] && !prepared[1]);
    return 0;
}
