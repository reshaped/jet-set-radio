#include <assert.h>
#include <ninja.h>

struct NJS_VERTEX_BUF {
    int slot;
};
NJS_VERTEX_BUF *_nj_vertex_buf_;
Int _nj_vertex_num_;
Uint32 _nj_control_3d_flag_;
Uint32 _nj_constant_attr_and_, _nj_constant_attr_or_;
NJS_ARGB _nj_constant_material_;
Float _nj_depth_near_, _nj_depth_far_, _nj_depth_range_;

int main(void)
{
    NJS_VERTEX_BUF buffer;
    NJS_ARGB color = {128, 16, 32, 64};
    njControl3D(0x4010);
    njSetConstantAttr(0xf0ff, 0x0200);
    njSetConstantMaterial(&color);
    assert(_nj_control_3d_flag_ == 0x4010);
    assert(_nj_constant_attr_and_ == 0xf0ff && _nj_constant_attr_or_ == 0x0200);
    assert(_nj_constant_material_.a == 128 && _nj_constant_material_.r == 16);
    assert(_nj_constant_material_.g == 32 && _nj_constant_material_.b == 64);

    njInit3D(&buffer, 1024);
    assert(_nj_vertex_buf_ == &buffer && _nj_vertex_num_ == 1024);
    assert(!_nj_control_3d_flag_);
    assert(_nj_constant_attr_and_ == 0xffffffffUL && !_nj_constant_attr_or_);
    assert(_nj_constant_material_.a == 255 && !_nj_constant_material_.r);
    assert(!_nj_constant_material_.g && !_nj_constant_material_.b);

    njSetDepthQueue(-8, -40);
    assert(_nj_depth_near_ == 8 && _nj_depth_far_ == 40);
    assert(_nj_depth_range_ == 1.0F / 32.0F);
    return 0;
}
