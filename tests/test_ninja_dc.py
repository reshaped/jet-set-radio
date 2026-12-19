"""Exercise the Ninja layer over Shine on host and SH-4."""
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import unittest

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
sys.path.insert(0, str(TESTS))
sys.path.insert(0, str(ROOT / 'tools'))

import gcc as dc_gcc
from test_shine_models import example, shadow_example, triangles
import test_shine_skaters as skaters
import test_zam as zam


class NinjaLayerTest(unittest.TestCase):
    def test_pvr_tex_xform_cnk_and_mod2d_on_host(self):
        shine = Path(os.environ.get('SHINE', 'external/shine'))
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'ninja_dc'
            catalog = example()
            catalog.add(skaters.PLAYER, 0, skaters.fixture())
            (Path(folder) / 'shine_models.inc').write_text(catalog.emit())
            (Path(folder) / 'shine_crowds.inc').write_text(
                '#define CROWD_CLIP_SLOTS 0U\n'
                'extern const CrowdBody *crowd_models[4][59];\n')
            shadows = shadow_example()
            shadows.add('triangles', 0, triangles())
            (Path(folder) / 'shine_contours.inc').write_text(shadows.emit_contours())
            (Path(folder) / 'shine_skaters.inc').write_text(skaters.ss.emit(catalog.skaters))
            subprocess.run([
                *shlex.split(os.environ.get('CC', 'cc')),
                '-std=gnu17', '-O2', '-ffast-math', '-fno-strict-aliasing',
                '-Wall', '-Wextra', '-Werror', '-Wno-unknown-pragmas',
                '-ffunction-sections', '-fdata-sections', strip,
                '-DMACHINE_H', '-DNINJA_DC_HOST_TEST', '-DSHINE_SCENERY=1',
                '-DNONMATCHING', '-I' + folder,
                '-Iengine/dc', '-Isrc', '-Isdk', '-I' + str(shine / 'include'),
                '-isystem', 'external/sh4zam/include',
                '-idirafter', 'sdk/include',
                'tests/ninja_dc.c',
                'engine/dc/ninja_pvr.c',
                'engine/dc/ninja_tex.c',
                'engine/dc/ninja_xform.c',
                'engine/dc/ninja_cnk.c',
                'engine/dc/ninja_mod2d.c',
                'engine/dc/font.c',
                'engine/dc/math.c',
                'engine/dc/xmtrx.c',
                shine / 'src/pvr/hw_dc.c',
                'external/sh4zam/source/sw/shz_xmtrx_sw.c',
                '-lm', '-o', exe,
            ], check=True, cwd=ROOT)
            subprocess.run([exe], check=True, timeout=15)

    @unittest.skipUnless(zam.SH_PREFIX, 'sh-elf toolchain unavailable')
    def test_xform_compiled_for_sh4_on_machine(self):
        """Compile engine/dc/ninja_xform.c with sh-elf-gcc -O3 and execute on SH-4."""
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            src = ROOT / 'engine/dc/ninja_xform.c'
            xmtrx = ROOT / 'engine/dc/xmtrx.c'
            math_src = ROOT / 'engine/dc/math.c'
            shz_mat = ROOT / 'external/sh4zam/source/sh4/shz_matrix_sh4.c'
            shz_xm = ROOT / 'external/sh4zam/source/sh4/shz_xmtrx_sh4.s'
            globals_src = work / 'globals.c'
            globals_src.write_text(
                '#include <ninja.h>\n'
                'NJS_SCREEN _nj_screen_;\n'
                'Float _nj_scr_aspect_x_ = 1.0f, _nj_scr_aspect_y_ = 1.0f;\n'
                'Float _nj_near_clip_ = 1.0f, _nj_far_clip_ = 60000.0f;\n')
            gcc = f'{zam.SH_PREFIX}gcc'
            builtin = subprocess.check_output(
                [gcc, '-print-file-name=include'], text=True).strip()
            objs = []
            for unit in (src, xmtrx, math_src, shz_mat, shz_xm):
                flags = [f for f in dc_gcc.switches(unit.relative_to(ROOT), work)
                         if f not in ('-flto', '-ffat-lto-objects')]
                if unit.suffix == '.c':
                    flags += ['-nostdinc', '-idirafter', builtin]
                obj = work / (unit.stem + '.o')
                subprocess.run([gcc, *flags, '-c', unit, '-o', obj], check=True, cwd=ROOT)
                objs.append(obj)
            gflags = [f for f in dc_gcc.switches(Path('engine/dc/ninja_pvr.c'), work)
                      if f not in ('-flto', '-ffat-lto-objects')]
            gflags += ['-nostdinc', '-idirafter', builtin]
            gobj = work / 'globals.o'
            subprocess.run([gcc, *gflags, '-c', globals_src, '-o', gobj], check=True, cwd=ROOT)
            objs.append(gobj)
            elf = work / 'xform.elf'
            subprocess.run([
                gcc, '-ml', '-m4-single-only', '-nostdlib',
                '-Wl,-Ttext=0x0c010000,-e,_njInitMatrix',
                *objs, '-lgcc', '-o', elf,
            ], check=True, cwd=ROOT)
            nm_out = subprocess.check_output(
                [f'{zam.SH_PREFIX}nm', '--defined-only', elf], text=True)
            syms = {
                parts[2]: int(parts[0], 16)
                for line in nm_out.splitlines()
                if len(parts := line.split()) == 3
            }

            fpu = zam.build_console(work)
            m = zam.ExtendedMachine(fpu)
            m.load_elf(f'{zam.SH_PREFIX}objdump', elf)

            stack_buf = 0x0c200000
            pt_in = 0x0c201000
            pt_out = 0x0c201020
            m.run(syms['_njInitMatrix'], arguments=(stack_buf, 8, 0))
            self.assertEqual(m.run(syms['_njPushMatrixEx']), 1)
            m.run(syms['_njTranslate'],
                  arguments=(0,),
                  floats=(zam.f32_to_bits(3.0), zam.f32_to_bits(-4.0), zam.f32_to_bits(12.0)))
            m.write_floats(pt_in, [2.0, 1.0, 5.0])
            m.run(syms['_njCalcPoint'], arguments=(0, pt_in, pt_out))
            out = m.read_floats(pt_out, 3)
            self.assertAlmostEqual(out[0], -5.0, places=4)
            self.assertAlmostEqual(out[1], 3.0, places=4)
            self.assertAlmostEqual(out[2], 17.0, places=4)
            self.assertEqual(m.run(syms['_njPopMatrixEx']), 1)

    @unittest.skipUnless(zam.SH_PREFIX, 'sh-elf toolchain unavailable')
    def test_shine_sq_writers_on_sh4_machine(self):
        """Verify SH-4 FMOV.D pair word order in sq.h and strip.h on ExtendedMachine."""
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            probe = work / 'sq_probe.c'
            probe.write_text(
                '#include <shine/pvr/sq.h>\n'
                '#include <shine/pvr/strip.h>\n'
                'void probe_sq(uint32_t *dst) {\n'
                '    dst = shine_sq_emit_vtx_offset(dst, 0xe0000000u, 10.0f, 20.0f, 0.25f, 0.5f, 0.75f, 0x11223344u, 0x55667788u);\n'
                '    dst = shine_sq_emit_vtx(dst, 0xf0000000u, 11.0f, 22.0f, 0.5f, 0.125f, 0.875f, 0xaabbccddu);\n'
                '    dst = shine_sq_emit_vtx16(dst, 0xe0000000u, 12.0f, 24.0f, 0.125f, 0x3c003800u, 0xdeadbeefu);\n'
                '    dst = shine_sq_emit_vtx_plain(dst, 0xf0000000u, 13.0f, 26.0f, 0.75f, 0xcafebabeu);\n'
                '    ShinePvrStrip st = {.uv_scale = 1.0f, .ambient = 0.0f, .shading = SHINE_PVR_PACKED_COLORS};\n'
                '    float vpack[5] = {14.0f, 28.0f, 0.5f, 0.0f, 0.0f};\n'
                '    uint32_t *vw = (uint32_t *)(void *)vpack;\n'
                '    vw[3] = 0x12345678u; vw[4] = 0x9abcdef0u;\n'
                '    int16_t uv[2] = {2, 3};\n'
                '    shine_pvr_uv_corner((ShinePvrVertex *)dst, &st, vpack, uv, false, 0xe0000000u);\n'
                '    st.shading = SHINE_PVR_INTENSITY;\n'
                '    float vint[5] = {15.0f, 30.0f, 0.25f, 0.75f, 0.0f};\n'
                '    shine_pvr_uv_corner((ShinePvrVertex *)(dst + 8), &st, vint, uv, false, 0xf0000000u);\n'
                '}\n')
            gcc = f'{zam.SH_PREFIX}gcc'
            builtin = subprocess.check_output(
                [gcc, '-print-file-name=include'], text=True).strip()
            flags = [f for f in dc_gcc.switches(Path('engine/dc/ninja_pvr.c'), work)
                     if f not in ('-flto', '-ffat-lto-objects')]
            flags += ['-nostdinc', '-idirafter', builtin]
            elf = work / 'sq_probe.elf'
            subprocess.run([
                gcc, *flags, '-nostdlib', '-Wl,-Ttext=0x0c010000,-e,_probe_sq',
                probe, '-lgcc', '-o', elf,
            ], check=True, cwd=ROOT)
            nm_out = subprocess.check_output(
                [f'{zam.SH_PREFIX}nm', '--defined-only', elf], text=True)
            syms = {
                parts[2]: int(parts[0], 16)
                for line in nm_out.splitlines()
                if len(parts := line.split()) == 3
            }
            fpu = zam.build_console(work)
            m = zam.ExtendedMachine(fpu)
            m.load_elf(f'{zam.SH_PREFIX}objdump', elf)
            buf = 0x0c200000
            m.run(syms['_probe_sq'], arguments=(buf,))

            def w(idx):
                return m.load(buf + idx * 4)

            self.assertEqual([w(i) for i in range(8)], [
                0xe0000000, zam.f32_to_bits(10.0), zam.f32_to_bits(20.0), zam.f32_to_bits(0.25),
                zam.f32_to_bits(0.5), zam.f32_to_bits(0.75), 0x11223344, 0x55667788,
            ])
            self.assertEqual([w(8 + i) for i in range(7)], [
                0xf0000000, zam.f32_to_bits(11.0), zam.f32_to_bits(22.0), zam.f32_to_bits(0.5),
                zam.f32_to_bits(0.125), zam.f32_to_bits(0.875), 0xaabbccdd,
            ])
            self.assertEqual([w(16), w(17), w(18), w(19), w(20), w(22)], [
                0xe0000000, zam.f32_to_bits(12.0), zam.f32_to_bits(24.0), zam.f32_to_bits(0.125),
                0x3c003800, 0xdeadbeef,
            ])
            self.assertEqual([w(24), w(25), w(26), w(27), w(30)], [
                0xf0000000, zam.f32_to_bits(13.0), zam.f32_to_bits(26.0), zam.f32_to_bits(0.75),
                0xcafebabe,
            ])
            self.assertEqual([w(32 + i) for i in range(8)], [
                0xe0000000, zam.f32_to_bits(14.0), zam.f32_to_bits(28.0), zam.f32_to_bits(0.5),
                zam.f32_to_bits(2.0), zam.f32_to_bits(3.0), 0x12345678, 0x9abcdef0,
            ])
            self.assertEqual([w(40 + i) for i in range(8)], [
                0xf0000000, zam.f32_to_bits(15.0), zam.f32_to_bits(30.0), zam.f32_to_bits(0.25),
                zam.f32_to_bits(2.0), zam.f32_to_bits(3.0), zam.f32_to_bits(0.75), zam.f32_to_bits(-0.25),
            ])


if __name__ == '__main__':
    unittest.main()
