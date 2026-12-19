from hashlib import sha256
from pathlib import Path
from struct import pack
import os
import re
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import build
import disc
import native
import rof
import rswap
import sh_elf


class CompilerTest(unittest.TestCase):
    def test_r11b_comparisons_can_skip_register_swaps(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run') as run:
            out = Path(folder)
            for source in sorted(rswap.SOURCES):
                with self.subTest(source=source), patch.object(rswap, 'apply', return_value=1) as apply:
                    obj = native.codewarrior(source, out, adjust=False)
                    apply.assert_not_called()
                    stock = run.call_args
                    self.assertEqual(stock.args[0], native.MWSHC)
                    self.assertIn('-O4', stock.args)
                    self.assertIn('-Ibuild/gen', stock.args)
                    self.assertEqual('-sym' in stock.args, source.name == 'jpeg_decode.c')
                    self.assertEqual(build.code_kind(source), 'rswap')
                    run.reset_mock()
                    self.assertEqual(native.codewarrior(source.absolute(), out), obj)
                    run.assert_called_once_with(*stock.args, **stock.kwargs)
                    apply.assert_called_once_with(obj)

    def test_parent_relative_source_keeps_its_compiler(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run') as run:
            native.codewarrior(Path('src/text/../text/make_kana.c'), Path(folder))
            args = run.call_args.args
            self.assertEqual(args[0], native.MWSHC)
            self.assertEqual(args[-1], Path('src/text/make_kana.c'))

    def test_selector_disc_loader_uses_shc_r32(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run') as run:
            native.compile_unit(Path('sdk/shinobi/ginsu.c'), Path(folder),
                                defines=('JGR_EU', 'JGR_SELECTOR'), inputs=set())
            args = run.call_args.args
            self.assertEqual(args[0], native.R32/'shc.exe')
            self.assertIn('-define=JGR_EU,JGR_SELECTOR', args)
            self.assertIn('-speed', args)
            self.assertIn('-extra=a=800', args)
            self.assertNotIn('-size', args)

    def test_retail_toon_vertices_use_store_queues(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run') as run:
            native.compile_unit(Path('src/motion/chunk_vertices.src'), Path(folder))
            self.assertIn('-define=SHINE_SCENERY=0', run.call_args.args)

    def test_register_swap_rule_must_change_the_object(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run'):
            with patch.object(rswap, 'apply', return_value=0), self.assertRaisesRegex(ValueError, 'no register swaps'):
                native.codewarrior(Path('src/system/jpeg_decode.c'), Path(folder))

    def test_generated_inputs_are_cached_for_both_game_compilers(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)/'src'
            generated = Path(folder)/'build/gen'
            (generated/'content').mkdir(parents=True)
            (root/'sound').mkdir(parents=True)
            table = generated/'content'/'test.inc'
            table.write_text('1,\n')
            with patch.object(native, 'GENERATED', generated):
                for unit in (root/'test.c', root/'sound'/'test.c'):
                    unit.write_text('#include "content/test.inc"\n')
                    self.assertEqual(build.game_inputs(unit, root), {unit, table})
                    unit.write_text('#define TABLE "content/test.inc"\n#include TABLE\n')
                    self.assertIn(table, build.game_inputs(unit, root))

    def test_macro_include_keeps_tracking_literal_siblings(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)/'tree'
            root.mkdir()
            source, local, shared = root/'unit.c', root/'local.h', root.parent/'shared.h'
            source.write_text('#define H "local.h"\n#include H\n#include "../shared.h"\n')
            local.touch()
            shared.touch()
            self.assertEqual(native.include_inputs(source, [root], [root]), {source, local, shared})
            source.write_text('#define H "local.h"\n#include H\n')
            local.write_text('#include "..\\\\shared.h"\n')
            self.assertEqual(native.include_inputs(source, [root], [root]), {source, local, shared})

    def test_compilation_tree(self):
        for source, tree in [('src/game.c', 'src'), ('src/motion/game.c', 'src'),
                             ('src/stages/shibuya/maps.c', 'src_shc'), ('sdk/ninja/foo.c', 'sdk'),
                             ('src/motion/vector.src', 'asmsh')]:
            with self.subTest(source=source):
                self.assertEqual(build.compilation_tree(Path(source)), tree)

    def test_cache_tracks_wrapped_implementations_and_initializers(self):
        with tempfile.TemporaryDirectory() as folder:
            tree = Path(folder)
            wrapper = tree / 'wrapper.c'
            nested = tree / 'nested'
            nested.mkdir()
            body = nested / 'body.c'
            shared = tree / 'shared.c'
            table = nested / 'table.inc'
            wrapper.write_text('#include "nested/body.c"\n')
            body.write_text('#include <shared.c>\n#include "table.inc"\n')
            shared.write_text('int shared;\n')
            table.write_text('42,\n')
            inputs = build.unit_inputs(wrapper, tree)
            self.assertEqual(inputs, {wrapper, body, shared, table})
            before = build.fingerprint(inputs)
            table.write_text('43,\n')
            self.assertNotEqual(before, build.fingerprint(inputs))

    def test_sdk_headers_track_included_code_and_inline_assembly(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root/'include').mkdir()
            source = root/'unit.c'
            header = root/'include'/'helper.h'
            shared = root/'helper.c'
            source.write_text('#include <helper.h>\n')
            header.write_text('#pragma inline_\\\nasm\n#include "../helper.c"\n')
            shared.write_text('int value;\n')
            inputs = build.unit_inputs(source, root)
            self.assertEqual(inputs, {source, header, shared})
            with patch.object(build, 'compilation_tree', return_value=str(root)):
                self.assertEqual(build.code_kind(source), 'mixed')
            with patch.object(native, 'run') as run:
                native.compile_unit(source, root/'out', root=root)
                shc, assembler = run.call_args_list
                self.assertIn('-code=asmcode', shc.args)
                self.assertEqual(assembler.args[0], native.R32/'asmsh.exe')
            before = build.fingerprint(inputs)
            shared.write_text('int updated_value;\n')
            self.assertNotEqual(build.fingerprint(inputs), before)

    def test_comments_before_includes_and_assembly_in_comments(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(native, 'run') as run:
            root = Path(folder)
            source = root/'unit.c'
            table = root/'table.inc'
            source.write_text('const char *s = "/*";\nconst char *t = "asm {";\n# /* table\n*/ include "table.inc"\n'
                              '/*\n#pragma asm\n#include "missing.h"\n*/\n')
            table.write_text('int v = 1;\n')
            listing = root/'out'/'unit.src'
            listing.parent.mkdir()
            listing.write_text('keep')
            inputs = build.game_inputs(source, root)
            self.assertEqual(inputs, {source, table})
            before = build.fingerprint(inputs)
            table.write_text('int v = 2;\n')
            self.assertNotEqual(before, build.fingerprint(inputs))
            native.compile_unit(source, listing.parent, root=root)
            run.assert_called_once()
            self.assertIn('-code=machinecode', run.call_args.args)
            self.assertEqual(listing.read_text(), 'keep')

    def test_game_headers_track_both_compilers_and_stop_at_cycles(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            game = root / 'tasks'
            data = root / 'event'
            game.mkdir()
            data.mkdir(parents=True)
            shared = game / 'shared.h'
            nested = game / 'nested.h'
            shared.write_text('#include "nested.h"\n')
            nested.write_text('#include "tasks/shared.h"\n')
            table = data / 'array.inc'
            table.write_text('#include "../tasks/shared.h"\n')
            cw = game / 'update.c'
            shc = data / 'array.c'
            cw.write_text('#include "shared.h"\n')
            shc.write_text('#include "event/array.inc"\n')
            self.assertEqual(build.game_inputs(cw, root), {cw, shared, nested})
            self.assertEqual(build.game_inputs(shc, root), {shc, table, shared, nested})

            def keys():
                return [build.fingerprint(build.game_inputs(src, root)) for src in (cw, shc)]
            before = keys()
            (root / 'unrelated.h').write_text('int dummy;\n')
            self.assertEqual(before, keys())
            nested.write_text('int changed;\n')
            for old, new in zip(before, keys()):
                self.assertNotEqual(old, new)

    def test_game_cache_covers_shadowed_and_macro_includes(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = root / 'menu' / 'menu.c'
            source.parent.mkdir()
            common = root / 'types.h'
            local = source.parent / 'types.h'
            common.touch()
            source.write_text('#include "types.h"\n')
            self.assertEqual(build.game_inputs(source, root), {source, common})
            local.touch()
            self.assertEqual(build.game_inputs(source, root), {source, common, local})
            source.write_text('#define TYPES "types.h"\n#include TYPES\n')
            self.assertIn(local, build.game_inputs(source, root))


class LinkTest(unittest.TestCase):
    def setUp(self):
        self.src = Path('src/example.c')
        self.image = build.Image('test.bin', 0x1000, [(0x1000, 0x1008)],
                                 {self.src: {'.text': 0x1004}}, {'external': 0x12345678})
        self.text = rof.Section(4, 4, True)
        self.text.write(0, bytes(4))
        self.text.relocs[0] = ('external', -4)
        obj = SimpleNamespace(sections={'.text': self.text}, imports=['external'],
                              exports={'function': ('.text', 0)})
        self.objects = {self.src: (Path('unit.o'), obj, True)}
        self.ref = b'abcd\x74\x56\x34\x12data'
        digest = sha256(self.ref).hexdigest()
        patcher = patch.dict(disc.DIGESTS, {self.image.file: digest})
        patcher.start()
        self.addCleanup(patcher.stop)

    def compose(self, kind='C'):
        sym = build.bindings(self.image, self.objects)
        self.assertEqual(sym['function'], 0x1004)
        linked = {src: build.link_unit(self.image, src, item, sym, False)
                  for src, item in self.objects.items()}
        with patch.object(build, 'code_kind', return_value=kind):
            return build.compose(self.image, self.objects, linked, self.ref, sym)

    def test_import_cannot_replace_a_section_address(self):
        self.objects[self.src][1].imports.append('.text')
        self.image.symbols['.text'] = 0x2000
        self.text.relocs[0] = ('.text', 0)
        with self.assertRaisesRegex(ValueError, r'src/example.c: import conflicts with section \.text'):
            self.compose()

    def test_intervals_and_little_endian_relocation(self):
        image, counts, report = self.compose()
        self.assertEqual(image, self.ref)
        self.assertEqual(counts, {'C': 4})
        self.assertEqual(report, ['00001000 00001004 disc', '00001004 00001008 src/example.c .text',
                                  '00001008 0000100c disc'])

    def test_disc_gaps_fail_completion_gate(self):
        image, counts, _ = self.compose()
        stats = build.progress(self.image, self.objects, counts, len(image))
        self.assertEqual(stats['by_group']['application'], 4)
        self.assertEqual(stats['disc_bytes'], 8)
        self.assertEqual(stats['disc_code'], 4)
        with self.assertRaisesRegex(ValueError, '8 bytes still copied'):
            build.require_source(self.image.file, stats)

    def test_adjusted_code_and_generated_data_are_counted_once(self):
        data = rof.Section(4, 4, False)
        data.write(0, b'data')
        self.objects[self.src][1].sections['.data'] = data
        self.image.units[self.src]['.data'] = 0x1008
        self.image.base = 0x1004
        self.image.ranges = [(0x1004, 0x1008)]
        self.ref = self.ref[4:]
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        image, counts, _ = self.compose('rswap')
        stats = build.progress(self.image, self.objects, counts, len(image), extracted_data=3)
        self.assertEqual(stats['by_language']['rswap'], 4)
        self.assertEqual(stats['by_language']['C'], 0)
        self.assertEqual(stats['matched_code'], 4)
        self.assertEqual(stats['matched_data'], 1)
        self.assertEqual(stats['extracted_data'], 3)
        self.assertEqual(stats['disc_bytes'], 0)
        build.require_source(self.image.file, stats)
        with self.assertRaisesRegex(ValueError, 'exceeds linked data'):
            build.progress(self.image, self.objects, counts, len(image), extracted_data=5)

    def test_game_application_code_excludes_sdk_and_data_gaps(self):
        self.image.file = '1ST_READ.BIN'
        # Two SDK bytes and two game bytes precede the linked function.
        # A separate data gap follows it.
        with patch.dict(disc.DIGESTS, {self.image.file: sha256(self.ref).hexdigest()}), \
             patch.object(build, 'APPLICATION_RANGES', [(0x1002, 0x100c)]):
            image, counts, _ = self.compose()
            stats = build.progress(self.image, self.objects, counts, len(image))
        self.assertEqual(stats['by_group']['application'], 4)
        self.assertEqual(stats['disc_application'], 2)
        self.assertEqual(stats['disc_code'], 4)
        self.assertEqual(stats['disc_bytes'], 8)

    def test_unidentified_zeros_require_a_linked_section_without_data_credit(self):
        unknown = Path('src/unidentified_zeros.c')
        self.ref = self.ref[:8] + bytes(4)
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        # Unclaimed zeros still come from the disc.
        output, counts, _ = self.compose()
        before = build.progress(self.image, self.objects, counts, len(output))
        self.assertEqual(before['disc_bytes'], 8)

        data = rof.Section(4, 1, False)
        data.write(0, bytes(4))
        obj = SimpleNamespace(sections={'.data': data}, imports=[], exports={})
        self.image.units[unknown] = {'.data': 0x1008}
        self.objects[unknown] = (Path('zeros.o'), obj, True)
        output, counts, report = self.compose()
        self.assertEqual(report[-1], f'00001008 0000100c {unknown} .data')
        result = build.progress(self.image, self.objects, counts, len(output))
        self.assertEqual(result['unidentified_zero_fill'], 4)
        self.assertEqual(result['disc_bytes'], 4)
        for key in ('matched_code', 'matched_data', 'disc_code', 'padding', 'zero_fill'):
            self.assertEqual(result[key], before[key])
        with self.assertRaisesRegex(ValueError, '4 bytes still copied'):
            build.require_source(self.image.file, result)

        data.data[0] = 1
        with self.assertRaisesRegex(ValueError, 'compiled 01, disc 00'):
            self.compose()
        with self.assertRaisesRegex(ValueError, 'expected only private'):
            build.progress(self.image, self.objects, counts, len(output))

    def test_game_zero_interval_is_outside_all_code(self):
        game, = build.images('1ST_READ.BIN')
        start = game.units[Path('src/unidentified_zeros.c')]['.data']
        end = game.units[Path('src/motion/matrix.src')]['P']
        self.assertEqual(start, game.units[Path('src/system/jpeg_markers.c')]['.data'] + 2)
        self.assertEqual(end - start, 86)
        self.assertEqual(build.overlap_size(start, end, game.ranges), 0)

    def test_game_code_boundaries(self):
        game, = build.images('1ST_READ.BIN')
        last = game.base
        for lo, hi in build.APPLICATION_RANGES:
            self.assertLessEqual(last, lo)
            self.assertLess(lo, hi)
            self.assertEqual(build.overlap_size(lo, hi, game.ranges), hi - lo)
            last = hi
        for source, sections in game.units.items():
            for start in sections.values():
                if not build.overlap_size(start, start + 1, game.ranges):
                    continue
                application = source.parts[0] == 'src' and source.parent != Path('src/system')
                self.assertEqual(build.overlap_size(start, start + 1, build.APPLICATION_RANGES),
                                 int(application), source)

    def test_only_source_and_zero_fill_pass_completion(self):
        self.ref = self.ref[4:8] + bytes(4)
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        self.image.base = 0x1004
        self.image.ranges = [(0x1004, 0x1008)]
        self.image.symbols['end'] = 0x100c
        self.image.aliases['start'] = 'code_end'
        self.image.zero_fill = ('start', 'end')
        obj = self.objects[self.src][1]
        obj.exports['code_end'] = ('.text', 4)
        image, counts, report = self.compose()
        stats = build.progress(self.image, self.objects, counts, len(image))
        self.assertEqual(stats['zero_fill'], 4)
        self.assertEqual(stats['matched_data'], 0)
        self.assertEqual(stats['matched_code'], 4)
        self.assertEqual(stats['disc_bytes'], 0)
        self.assertIn('zero-fill', report[-1])
        build.require_source(self.image.file, stats)

    def add_prefix(self, raw):
        self.ref = b'ab' + raw + self.ref[4:8]
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        prefix = rof.Section(2, 2, True)
        prefix.write(0, b'ab')
        self.image.units[self.src]['prefix'] = 0x1000
        self.objects[self.src][1].sections['prefix'] = prefix

    def test_section_alignment_is_generated_without_source_credit(self):
        self.add_prefix(bytes(2))
        image, counts, report = self.compose()
        stats = build.progress(self.image, self.objects, counts, len(image))
        self.assertEqual(report[1], '00001002 00001004 align 4')
        self.assertEqual(stats['matched_code'], 6)
        self.assertEqual(stats['code_bytes'], 6)
        self.assertEqual(stats['code_padding'], 2)
        self.assertEqual(stats['padding'], 2)
        self.assertEqual(stats['disc_bytes'], 0)
        build.require_source(self.image.file, stats)

    def test_assembled_nop_tail_is_checked_and_excluded_from_code(self):
        unit = self.src.with_suffix('.src')
        self.image.units[unit] = self.image.units.pop(self.src)
        self.objects[unit] = self.objects.pop(self.src)
        self.src = unit
        pad = rof.Section(4, 4, True)
        pad.write(0, b'\x09\x00' * 2)
        self.objects[unit][1].sections['NOP_PAD'] = pad
        self.image.units[unit]['NOP_PAD'] = 0x1008
        self.image.ranges = [(0x1000, 0x100c)]
        self.ref = self.ref[:8] + bytes(pad.data)
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        output, counts, report = self.compose()
        stats = build.progress(self.image, self.objects, counts, len(output))
        self.assertEqual(stats['matched_code'], 4)
        self.assertEqual(stats['code_padding'], 4)
        self.assertEqual(stats['code_bytes'], 8)
        self.assertEqual(stats['disc_bytes'], 4)
        self.assertTrue(report[-1].endswith(' NOP_PAD'))
        pad.data[0] = 0x0b  # Replace the low byte of the NOP to form RTS (0x000b).
        with self.assertRaisesRegex(ValueError, 'invalid SH-4 NOP padding'):
            self.compose()

    def test_native_katana_input_alignment(self):
        linker = native.MWASM.with_name('mwldshx.exe')
        script = native.KATANA / 'Katana-R11b/Include/linker.lcf'
        if not all(tool.is_file() for tool in (native.WIBO, native.MWASM, linker, script)):
            self.skipTest('Katana assembler, linker and control file required')
        # Each input object requests only four-byte alignment. Let the stock
        # linker control file place three consecutive members of each class.
        keys = ('C', '.data', 'D', 'CSG', 'DSG', 'DSG32')
        records = ''.join(f'        .section {key},4,1,2\n        .long 1\n' for key in keys)
        entry = ('        .section .text,4,1,6\n        .global _start\n'
                 '_start:\n        rts\n        nop\n')
        with tempfile.TemporaryDirectory(dir='.') as tmp:
            tmp = os.path.relpath(tmp)
            inputs = []
            for name in ('a', 'b', 'c'):
                source = Path(tmp) / f'{name}.s'
                source.write_text(records + (entry if not inputs else '') + '        .end\n')
                inputs.append(source.with_suffix('.o'))
                native.run(native.MWASM, '-little', '-c', '-o', inputs[-1], source)
            out = Path(tmp) / 'alignment.elf'
            native.run(linker, '-nostdlib', '-nodead', '-endian', 'little', '-o', out,
                       os.path.relpath(script), *inputs, '-map')
            report = out.with_suffix('.elf.xMAP').read_text()
        self.image.file = '1ST_READ.BIN'
        for key in keys:
            with self.subTest(section=key):
                pattern = rf'^\s*([0-9A-Fa-f]+)\s+00000004\s+{re.escape(key)}\s'
                addresses = [int(addr, 16) for addr in re.findall(pattern, report, re.M)]
                self.assertEqual(len(addresses), 3)
                step = build.section_alignment(self.image, self.src, key, rof.Section(4, 4, False))
                self.assertEqual(addresses[0] % step, 0)
                self.assertEqual(addresses, [addresses[0] + i * step for i in range(3)])

    def test_array_handlers_follow_packed_exception_records(self):
        handlers = Path('src/system/cpp_array_unwind.c')
        data = rof.Section(4, 4, False)
        for name in ('1ST_READ.BIN', 'JET.BIN', 'JET_PAL.BIN'):
            image = build.Image(name, 0, [], {}, {})
            self.assertEqual(build.section_alignment(image, handlers, '.data', data), 4)

    def test_katana_data_blocks_use_linker_alignment(self):
        src = Path('sdk/runtime/state.c')
        starts = {'D': 0x1000, 'C': 0x1008, 'CSG': 0x1010, 'DSG': 0x1018, 'DSG32': 0x1020}
        image = build.Image('1ST_READ.BIN', 0x1000, [], {src: starts}, {})
        sections = {key: rof.Section(4, 4, False) for key in starts}
        obj = SimpleNamespace(sections=sections, imports=[], exports={})
        objects = {src: (Path('unit.obj'), obj, True)}
        linked = {src: {key: b'data' for key in starts}}
        ref = (b'data' + bytes(4)) * 4 + b'data'
        with patch.dict(disc.DIGESTS, {image.file: sha256(ref).hexdigest()}):
            output, counts, report = build.compose(image, objects, linked, ref, {})
        self.assertEqual(output, ref)
        self.assertEqual(counts, {'data': 20, 'padding': 16, 'code_padding': 0})
        self.assertEqual(report[1], '00001004 00001008 align 8')
        self.assertEqual(report[-2], '0000101c 00001020 align 32')
        starts['DSG32'] = 0x1028
        with self.assertRaisesRegex(ValueError, 'DSG32 needs 32-byte alignment'):
            build.bindings(image, objects)
        image.file = 'other.bin'
        self.assertEqual(build.bindings(image, objects), {})

    def test_katana_alignment_respects_code_and_stricter_input_alignment(self):
        self.image.file = '1ST_READ.BIN'
        self.assertEqual(build.section_alignment(self.image, self.src, '.text', self.text), 4)
        data = rof.Section(4, 4, False)
        self.assertEqual(build.section_alignment(self.image, self.src, '.data', data), 8)
        data.align = 16
        self.assertEqual(build.section_alignment(self.image, self.src, '.data', data), 16)
        self.assertEqual(build.section_alignment(self.image, self.src, '.bss', self.text), 4)

    def test_fill_generated_for_configured_alignment(self):
        self.image.fill = 0xff
        self.add_prefix(b'\xff\xff')
        output, counts, _ = self.compose()
        self.assertEqual(output, self.ref)
        self.assertEqual(counts['padding'], 2)

    def test_reserved_fill_leaves_explicit_zero_and_relocations_alone(self):
        text = rof.Section(8, 4, True)
        text.write(0, b'\0')
        text.write(3, bytes(5))
        text.relocs[4] = ('external', 0)
        expected = b'\0\xff\xff\0\x78\x56\x34\x12'
        self.assertEqual(text.linked(self.image.symbols, 0xff), expected)
        self.assertEqual(text.linked(self.image.symbols)[:4], bytes(4))
        self.image.fill = 0xff
        self.objects[self.src][1].sections['.text'] = text
        records = {0x1004 + i: byte for i, byte in enumerate(expected) if i not in (1, 2)}
        with patch.object(sh_elf, 'native_link', return_value=records.copy()):
            result = build.link_unit(self.image, self.src, self.objects[self.src],
                                     self.image.symbols, True)
        self.assertEqual(result['.text'], expected)
        del records[0x1004]
        with patch.object(sh_elf, 'native_link', return_value=records):
            with self.assertRaisesRegex(ValueError, 'missing byte at 00001004'):
                build.link_unit(self.image, self.src, self.objects[self.src],
                                self.image.symbols, True)

    def test_padding_mismatch_cannot_fall_back_to_disc(self):
        self.add_prefix(b'cd')
        with self.assertRaisesRegex(ValueError, 'incorrect alignment padding at 00001002'):
            self.compose()

    def test_larger_gap_is_still_disc_backed(self):
        self.add_prefix(bytes(2))
        self.text.align = 2
        image, counts, report = self.compose()
        stats = build.progress(self.image, self.objects, counts, len(image))
        self.assertEqual(report[1], '00001002 00001004 disc')
        self.assertEqual(stats['padding'], 0)
        self.assertEqual(stats['disc_bytes'], 2)
        self.assertEqual(stats['disc_code'], 2)

    def test_zero_fill_rejects_initialized_bytes(self):
        self.image.symbols.update(start=0x1008, end=0x100c)
        self.image.zero_fill = ('start', 'end')
        self.objects[self.src][1].imports.extend(['start', 'end'])
        with self.assertRaisesRegex(ValueError, 'zero-fill'):
            self.compose()

    def test_bss_assignments_stay_in_their_own_startup_clear_range(self):
        self.ref = self.ref[:8] + bytes(4)
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        self.image.symbols.update(start=0x1008, end=0x100c, _sdk_bss_start=0x100c, _sdk_bss32_end=0x1010)
        self.image.zero_fill = ('start', 'end')
        self.objects[self.src][1].imports.extend(['start', 'end', '_sdk_bss_start', '_sdk_bss32_end'])
        for src, valid, other in ((Path('src/stages/state.c'), 0x1008, 0x100c),
                                  (Path('sdk/state.c'), 0x100c, 0x1008)):
            if src.parts[0] == 'sdk':
                self.objects[self.src][1].imports.remove('_sdk_bss_start')
                self.objects[self.src][1].imports.remove('_sdk_bss32_end')
            obj = SimpleNamespace(sections={'BSG': rof.Section(4, 4, False)}, imports=[], exports={})
            self.objects[src] = (None, obj, True)
            for addr in (0x1000, other):
                self.image.units[src] = {'BSG': addr}
                with self.assertRaisesRegex(ValueError, 'outside BSS'):
                    self.compose()
            self.image.units[src] = {'BSG': valid}
            _, counts, _ = self.compose()
            self.assertEqual(counts['zero_fill'], 4)
            del self.image.units[src], self.objects[src]

    def test_sdk_alias_tracks_object_placement(self):
        self.image.symbols.clear()
        self.image.aliases['external'] = 'function'
        for address in (0x1004, 0x1010):
            self.image.units[self.src]['.text'] = address
            symbols = build.bindings(self.image, self.objects)
            self.assertEqual(symbols['external'], address)

    def test_sdk_alias_requires_a_direct_export(self):
        self.image.aliases['other'] = 'external'
        with self.assertRaisesRegex(ValueError, 'requires object export'):
            build.bindings(self.image, self.objects)
        self.image.aliases['external'] = 'function'
        self.image.symbols.clear()
        with self.assertRaisesRegex(ValueError, 'requires object export'):
            build.bindings(self.image, self.objects)

    def test_sdk_alias_rejects_conflicts_and_unused_names(self):
        self.image.aliases['external'] = 'function'
        with self.assertRaisesRegex(ValueError, 'duplicate definition'):
            build.bindings(self.image, self.objects)
        self.image.aliases = {'unused_name': 'function'}
        with self.assertRaisesRegex(ValueError, 'unused_name'):
            build.bindings(self.image, self.objects)

    def test_wrong_relocation_cannot_fall_back_to_disc(self):
        self.image.symbols['external'] += 1
        with self.assertRaisesRegex(ValueError, '00001004: compiled 75, disc 74'):
            self.compose()

    def test_overlap(self):
        other = Path('other.c')
        self.image.units[other] = {'.text': 0x1004}
        obj = SimpleNamespace(sections={'.text': self.text}, imports=['external'], exports={})
        self.objects[other] = (None, obj, True)
        with self.assertRaisesRegex(ValueError, 'overlap'):
            self.compose()
        self.image.units[other]['.text'] = 0x1000
        self.ref = self.ref[4:8] + self.ref[4:]
        disc.DIGESTS[self.image.file] = sha256(self.ref).hexdigest()
        self.assertEqual(self.compose()[1]['C'], 8)

    def test_missing_section(self):
        self.image.units[self.src].clear()
        with self.assertRaisesRegex(ValueError, 'sections differ'):
            self.compose()

    def test_unresolved(self):
        self.image.symbols.clear()
        with self.assertRaisesRegex(ValueError, 'unresolved'):
            self.compose()

    def test_truncated_original(self):
        with self.assertRaises(ValueError):
            disc.checked(self.image.file, self.ref[:-1])

    def test_code_in_data(self):
        self.image.ranges = [(0x1000, 0x1004)]
        with self.assertRaisesRegex(ValueError, 'outside code'):
            self.compose()


class FormatTest(unittest.TestCase):
    def test_srecord(self):
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder)/'link.mot'
            file.write_text('S1051234ABCD3C\nS9030000FC\n')
            self.assertEqual(native.motorola(file), {0x1234: 0xab, 0x1235: 0xcd})
            file.write_text('S1051234ABCD3D\nS9030000FC\n')
            with self.assertRaisesRegex(ValueError, 'checksum'):
                native.motorola(file)

    def test_sysrof(self):
        self.assertEqual(list(rof.records(bytes.fromhex('ff03fd'))), [])
        with self.assertRaisesRegex(ValueError, 'bad record'):
            list(rof.records(bytes.fromhex('ff03fe')))

    def sysrof(self, size, *records):
        section = bytes(5) + pack('>II', size, 4) + bytes(3) + b'\x01P'
        with patch.object(rof, 'records', return_value=[(8, section), *records]):
            return rof.Object(b'')

    def test_sysrof_record_bounds(self):
        self.assertEqual(self.sysrof(4, (0x1a, bytes(4))).sections['P'].size, 4)
        for kind, body in [(0x1a, bytes(3)), (0x1a, bytes(5)), (0x1a, pack('>I', 1)),
                           (0x1c, b'\xc0' + bytes(5)), (32, b'\x34'), (20, bytes(1)),
                           (0x55, b''), (0x55, b'text')]:
            with self.subTest(kind=kind, body=body), self.assertRaises(ValueError):
                self.sysrof(4, (kind, body))
        with self.assertRaisesRegex(ValueError, 'oversized section'):
            self.sysrof(0xffffffff)

    def test_empty_text_keeps_bss_uninitialized(self):
        for body in (pack('>BIB', 0x80, 4, 0), pack('>BIIBB', 0xc0, 4, 0, 1, 0xff)):
            section = self.sysrof(4, (0x1a, bytes(4)), (0x1c, body)).sections['P']
            self.assertFalse(section.data)

    def test_sysrof_section_end(self):
        def export(offset):
            return 20, pack('>HBI', 0, 0, offset) + b'\x01x'

        self.assertEqual(self.sysrof(4, export(4)).exports['x'], ('P', 4))
        with self.assertRaisesRegex(ValueError, 'invalid section'):
            self.sysrof(4, export(5))
        select = (0x1a, bytes(4))
        self.assertFalse(self.sysrof(0, select, (0x1c, b'\x80' + bytes(5))).sections['P'].data)
        with self.assertRaisesRegex(ValueError, 'invalid text length'):
            self.sysrof(0, select, (0x1c, b'\x80' + bytes(4) + b'\x01x'))

    def test_sysrof_relocation_with_and_without_site_addend(self):
        text = (0x1c, b'\x80' + bytes(4) + b'\x04' + pack('<I', 4))
        expression = bytes.fromhex('000000 03040000000c 20ff')
        for tag, value in ((0x34, 0x1010), (0x35, 0x100c)):
            record = pack('>BI', tag, 0) + bytes.fromhex('1808100808080008')
            record += bytes([len(expression)]) + expression
            obj = self.sysrof(4, (0x1a, bytes(4)), text, (32, record))
            self.assertEqual(obj.sections['P'].linked({'P': 0x1000}), pack('<I', value))

    def test_sysrof_addition(self):
        for ref, name in [('000000', 'PSG'), ('020001', 'target')]:
            for terms in [ref + '03040000000c', '03040000000c' + ref]:
                expr = bytes.fromhex(terms + '20ff')
                self.assertEqual(rof.relocation_expression(expr, ['PSG'], ['other', 'target']),
                                 (name, 12))

    def test_sysrof_invalid_addition(self):
        for expr in ['03040000000c02000021ff', '03040000000c0200002000',
                     '03040000000c03000020ff', '03040000000c02000120ff',
                     '02000003020000000c20ff', '03040000000c02000020']:
            with self.subTest(expr=expr), self.assertRaises(ValueError):
                rof.relocation_expression(bytes.fromhex(expr), ['PSG'], ['target'])

    def test_sysrof_library_member(self):
        def record(kind, body):
            raw = bytes([kind, len(body) + 3]) + body
            return raw + bytes([255 - (sum(raw) & 255)])

        obj = (record(0x80, b'') + record(0x84, bytes(28) + b'\x05test_') +
               record(0x86, bytes.fromhex('ff03fd')) + record(0xff, b''))
        archive = bytes(256) + obj + bytes(128)
        self.assertEqual(rof.library_member(archive, 256, 'test'), obj)
        self.assertEqual(rof.library_member(archive, 256, 'test_'), obj)
        with self.assertRaisesRegex(ValueError, 'unexpected module'):
            rof.library_member(archive, 256, 'different')
        with self.assertRaisesRegex(ValueError, 'no SYSROF header'):
            rof.library_member(archive, 0, 'test')
        with self.assertRaisesRegex(ValueError, 'truncated'):
            rof.library_member(obj[:-1], 0, 'test')
        with self.assertRaisesRegex(ValueError, 'bad record'):
            rof.library_member(obj[:-1] + bytes(1), 0, 'test')

    def test_elf_machine(self):
        with self.assertRaisesRegex(ValueError, 'SH ELF'):
            sh_elf.Object(b'\x7fELF\1\1\1' + bytes(50))

    def test_mwasm_file_and_unaligned_reference(self):
        strings = b'unit.s\0type\0'
        table = [('strtab', 3, 0, 0, 0, len(strings), 0, 0, 1, 0),
                 ('symtab', 2, 0, 0, len(strings), 32, 0, 0, 4, 16),
                 ('.exception', 1, 2, 0, len(strings)+32, 5, 0, 0, 1, 0),
                 ('.rela.exception', 4, 0, 0, len(strings)+37, 12, 1, 2, 4, 12)]
        data = strings + pack('<IIIBBH', 0, 0, 0, 4, 0, 0xfff1)
        data += pack('<IIIBBH', 7, 0, 0, 16, 0, 0) + b'!' + bytes(4)
        with patch.object(sh_elf, 'tables', return_value=table):
            obj = sh_elf.Object(data + pack('<IIi', 1, 0x101, 0))
            self.assertEqual(obj.imports, ['type'])
            section = obj.sections['.exception']
            self.assertEqual(section.align, 1)
            self.assertEqual(section.linked({'type': 123}), b'!' + pack('<I', 123))
            with self.assertRaisesRegex(ValueError, 'file symbol'):
                sh_elf.Object(data + pack('<IIi', 1, 1, 0))

    def test_cw_debug_sections_are_not_linked(self):
        strings = b'\0external\0'
        table = [('strtab', 3, 0, 0, 0, 10, 0, 0, 1, 0),
                 ('symtab', 2, 0, 0, 10, 48, 0, 0, 4, 16),
                 ('.debug', 1, 0, 0, 58, 4, 0, 0, 1, 0),
                 ('.line', 1, 0, 0, 62, 4, 0, 0, 1, 0),
                 ('.text', 1, 6, 0, 66, 4, 0, 0, 4, 0),
                 ('.rela.debug', 4, 0, 0, 70, 12, 1, 2, 4, 12),
                 ('.rela.line', 4, 0, 0, 82, 12, 1, 3, 4, 12),
                 ('.rela.text', 4, 0, 0, 94, 12, 1, 4, 4, 12)]
        data = strings + pack('<IIIBBH', 0, 0, 0, 3, 0, 2)
        data += pack('<IIIBBH', 0, 0, 0, 3, 0, 3)
        data += pack('<IIIBBH', 1, 0, 0, 16, 0, 0) + bytes(12)
        data += pack('<IIiIIi', 0, 0x101, 0, 0, 1, 0)
        with patch.object(sh_elf, 'tables', return_value=table):
            obj = sh_elf.Object(data + pack('<IIi', 0, 0x201, 4))
            self.assertEqual(list(obj.sections), ['.text'])
            self.assertEqual(obj.imports, ['external'])
            self.assertEqual(obj.sections['.text'].linked({'external': 100}), pack('<I', 104))
            # A reference in linked code must still resolve to a real address.
            with self.assertRaisesRegex(ValueError, 'debug section'):
                sh_elf.Object(data + pack('<IIi', 0, 0x101, 0))

    def test_gnu_sh_addends(self):
        # Two jump targets share a symbol. GNU ld must see distinct offsets.
        entries = pack('<IIiIIi', 0, 0x301, 56, 4, 0x301, -4)
        text = ('.text', 1, 6, 0, 0, 8, 0, 0, 4, 0)
        rela = ('.rela.text', 4, 0, 0, 8, 24, 0, 0, 4, 12)
        with patch.object(sh_elf, 'tables', return_value=[text, rela]):
            self.assertEqual(sh_elf.for_binutils(bytes(8) + entries),
                             pack('<ii', 56, -4) + pack('<IIiIIi', 0, 0x301, 0, 4, 0x301, 0))
            with self.assertRaisesRegex(ValueError, 'DIR32 slot'):
                sh_elf.for_binutils(bytes([1]) + bytes(7) + entries)

    def test_game_target_reads_only_the_game_manifest(self):
        with patch.object(build, 'lines', wraps=build.lines) as calls:
            game, = build.images('1ST_READ.BIN')
        self.assertEqual(game.file, '1ST_READ.BIN')
        self.assertIn(Path('sdk/network/sg_dpldr.c'), game.units)
        self.assertEqual([args[0].name for args, kwargs in calls.call_args_list],
                         ['images.txt', '1ST_READ.units', '1ST_READ.symbols'])
        with self.assertRaisesRegex(ValueError, 'unknown image'):
            build.images('unlisted.bin')

    def test_register_adjustment_uses_canonical_unit_paths(self):
        rows = [[['1ST_READ.BIN', '1000']], [['src/system/../system/jpeg_decode.c', '.text=1000']], []]
        with patch.object(build, 'lines', side_effect=rows):
            game, = build.images('1ST_READ.BIN')
        source, = game.units
        self.assertEqual(source, Path('src/system/jpeg_decode.c'))
        self.assertEqual(build.code_kind(source), 'rswap')

    def test_duplicate_image_options(self):
        for a, b in [('fill=00', 'fill=ff'), ('bss=a,b', 'bss=c,d')]:
            rows = [['sample.bin', '1000', a, b]]
            with patch.object(build, 'lines', return_value=rows), self.assertRaisesRegex(ValueError, 'duplicate'):
                build.images()

    def test_manifest(self):
        sources = {p for p in Path('src').rglob('*') if p.suffix in ('.c', '.s', '.src')}
        selector = {p for p in sources if p.parent == Path('src/selector')}
        selector.add(Path('sdk/shinobi/ginsu.c'))
        assigned = set()
        for region, release in disc.RELEASES.items():
            digests = disc.checksums(release.sums, release)
            with patch.multiple(disc, RELEASE=release, DIGESTS=digests):
                for image in build.images():
                    with self.subTest(region=region, image=image.file):
                        self.assertTrue(image.units)
                        for src in image.units:
                            self.assertTrue(src.is_file(), src)
                        boot = region == 'eu' and image.file == disc.BOOT
                        self.assertEqual(selector.intersection(image.units), selector if boot else set())
                        self.assertEqual('JGR_SELECTOR' in build.program_defines(image.file), boot)
                        assigned.update(p for p in image.units if p.parts[0] == 'src')
        self.assertEqual(assigned, sources)
