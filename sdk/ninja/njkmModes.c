/* setters for the fields of _nj_parameterkm_'s header words, and a chunk
 * model's texture and blend selection. njkmPolygonCullingSize sets Kamui's
 * culling register instead.
 *
 * a field's setter takes mode as the field's value, already in its place in
 * the word. mode must have no bit outside the field: the setter ORs it in
 * unmasked. a one-bit setter takes TRUE or FALSE, and any other mode changes
 * nothing */
#include "ninja/njkamui.h"

/* _nj_control_3d_flag_'s bit under which njSetkmCnkBlendMode takes the word
 * njSetCnkBlendMode stored in place of its attr */
#define CONTROL_3D_CNK_BLEND_MODE 0x8000

void njTextureFilterkmMode(Uint32 mode)
{
    _nj_parameterkm_.TSPPARAMBUFFER =
        (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_FILTER) | mode;
}

void njSuperSamplekmMode(Int mode)
{
    switch (mode) {
    case TRUE:
        _nj_parameterkm_.TSPPARAMBUFFER |= TSP_SUPERSAMPLE;
        break;
    case FALSE:
        _nj_parameterkm_.TSPPARAMBUFFER &= ~TSP_SUPERSAMPLE;
        break;
    }
}

void njTextureClampkmMode(Uint32 mode)
{
    _nj_parameterkm_.TSPPARAMBUFFER =
        (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_CLAMP) | mode;
}

void njTextureFlipkmMode(Uint32 mode)
{
    _nj_parameterkm_.TSPPARAMBUFFER =
        (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_FLIP) | mode;
}

void njkmPolygonCullingSize(Float size)
{
    kmSetCullingRegister(size);
}

void njPolygonCullingkmMode(Uint32 mode)
{
    _nj_parameterkm_.ISPPARAMBUFFER =
        (_nj_parameterkm_.ISPPARAMBUFFER & ~ISP_CULL) | mode;
}

/* a blend mode's bit that says the mode holds both factors */
#define BOTH_FACTORS 1

/* set the TSP word's blend factors from mode, which holds them in their
 * places. a mode with BOTH_FACTORS replaces both factors. any other mode
 * replaces one factor: the source for target NJD_SOURCE_COLOR, the
 * destination for any other target */
void njColorBlendingkmMode(Int target, Uint32 mode)
{
    if (mode & BOTH_FACTORS) {
        /* @bug mode is ORed in unmasked, so BOTH_FACTORS itself is set in the
         * TSP word, where it is the low bit of TSP_UV_SIZE's V size */
        _nj_parameterkm_.TSPPARAMBUFFER =
            (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_FACTORS) | mode;
    } else if (target == NJD_SOURCE_COLOR) {
        _nj_parameterkm_.TSPPARAMBUFFER =
            (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_SRC) | (mode & TSP_SRC);
    } else {
        _nj_parameterkm_.TSPPARAMBUFFER =
            (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_DST) | (mode & TSP_DST);
    }
}

void njSpecularkmMode(Int mode)
{
    switch (mode) {
    case TRUE:
        _nj_parameterkm_.GLOBALPARAMBUFFER |= PCW_OFFSET;
        break;
    case FALSE:
        _nj_parameterkm_.GLOBALPARAMBUFFER &= ~PCW_OFFSET;
        break;
    }
}

void njAlphakmMode(Int mode)
{
    switch (mode) {
    case TRUE:
        _nj_parameterkm_.TSPPARAMBUFFER |= TSP_ALPHA;
        break;
    case FALSE:
        _nj_parameterkm_.TSPPARAMBUFFER &= ~TSP_ALPHA;
        break;
    }
}

void njIgnoreTextureAlphakmMode(Int mode)
{
    switch (mode) {
    case TRUE:
        _nj_parameterkm_.TSPPARAMBUFFER |= TSP_IGNORE_ALPHA;
        break;
    case FALSE:
        _nj_parameterkm_.TSPPARAMBUFFER &= ~TSP_IGNORE_ALPHA;
        break;
    }
}

void njTextureShadingkmMode(Uint32 mode)
{
    _nj_parameterkm_.TSPPARAMBUFFER =
        (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_SHADING) | mode;
}

/* a chunk's texture number: the texture's index in the current texture list,
 * and two flags above it. CNK_SUPERSAMPLE sits CNK_FLAG_SHIFT bits above
 * TSP_SUPERSAMPLE, and CNK_BILINEAR as far above TSP_BILINEAR */
#define CNK_SUPERSAMPLE 0x2000
#define CNK_BILINEAR 0x4000
#define CNK_INDEX 0x1fff
#define CNK_FLAG_SHIFT 1
/* the clamp and flip bits of a chunk's header word, which sit
 * CNK_CLAMP_FLIP_SHIFT bits below the TSP word's */
#define CNK_CLAMP_FLIP_SHIFT 3
#define CNK_CLAMP_FLIP ((TSP_FLIP | TSP_CLAMP) >> CNK_CLAMP_FLIP_SHIFT)
/* the TSP fields a chunk's texture selection replaces */
#define CNK_TSP                                                                \
    (TSP_FLIP | TSP_CLAMP | TSP_FILTER | TSP_SUPERSAMPLE | TSP_MIPMAP_D)

/* select the texture a chunk model's texture chunk names. attr is the chunk's
 * header word, and n the texture number after it. n's CNK_INDEX bits index the
 * current texture list, whose entry is selected as njSetkmTextureNum selects
 * one. the TSP word's CNK_TSP fields are then replaced, on every call. clamp,
 * flip and the mipmap D adjust come from attr, and supersampling and bilinear
 * filtering from n. it returns the selected texture's format */
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n)
{
    NJS_TEXMEMLIST *tex =
        (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n & CNK_INDEX].texaddr;
    register Uint32 tsp;

    if (tex->globalIndex != _nj_current_texture ||
        _nj_current_texture_bank != tex->bank) {
        _nj_current_texture = tex->globalIndex;
        _nj_current_texture_bank = tex->bank;
        tsp = _nj_parameterkm_.TSPPARAMBUFFER;
        tsp &= ~TSP_UV_SIZE;
        tsp |= tex->tspparambuffer & TSP_UV_SIZE;
        _nj_parameterkm_.TSPPARAMBUFFER = tsp;
        _nj_parameterkm_.TexturePARAMBUFFER = tex->texparambuffer;
        _nj_texglobal_color_ =
            tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    }
    tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~CNK_TSP;
    tsp |= (attr & CNK_CLAMP_FLIP) << CNK_CLAMP_FLIP_SHIFT;
    tsp |= attr & TSP_MIPMAP_D;
    tsp |= (n & CNK_SUPERSAMPLE) >> CNK_FLAG_SHIFT;
    tsp |= (n & CNK_BILINEAR) >> CNK_FLAG_SHIFT;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
    return _nj_texglobal_color_;
}

/* a chunk's header word holds its blend factors CNK_BLEND_SHIFT bits below
 * the TSP word's */
#define CNK_BLEND_SHIFT 18

/* set the TSP word's blend factors from a chunk's header word. the word is
 * attr, or under CONTROL_3D_CNK_BLEND_MODE the one njSetCnkBlendMode stored */
void njSetkmCnkBlendMode(Uint32 attr)
{
    Uint32 tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~TSP_FACTORS;

    if (_nj_control_3d_flag_ & CONTROL_3D_CNK_BLEND_MODE) {
        attr = _nj_cnk_blend_mode_;
    }
    tsp |= (attr << CNK_BLEND_SHIFT) & TSP_FACTORS;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
}

void njSetCnkBlendMode(Uint32 attr)
{
    _nj_cnk_blend_mode_ = attr;
}

/* njSetkmCnkBlendMode, whatever _nj_control_3d_flag_ holds */
void njSetkmCellBlendMode(Uint32 attr)
{
    Uint32 tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~TSP_FACTORS;

    tsp |= (attr << CNK_BLEND_SHIFT) & TSP_FACTORS;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
}
