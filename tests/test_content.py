"""Check game data layouts, generated initializers and available disc bytes."""
import os
from pathlib import Path
import re
from struct import pack
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import content


RELEASE = content.disc.RELEASE
GAME = content.disc.ORIG / RELEASE.game
DEFINES = [] if RELEASE.region == 'us' else ['-DJGR_' + RELEASE.region.upper()]
if RELEASE.game == 'JET_PAL.BIN':
    DEFINES.append('-DJGR_PAL50')


class GameContent(unittest.TestCase):
    def test_manifest_rejects_invalid_spans(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / 'content.txt'
            for row in ('../escape 8c105008 1 i32', 'a 8c105008 1 i32',
                        'b 8c105004 1 i32', 'b 8c21c1ff 1 i32', 'b 8c105008 0 i32',
                        'b 8c105008 2 text 3', 'b 8c105008 2 text', 'b 8c105008 1 pointer'):
                with self.subTest(row=row), self.assertRaises(ValueError):
                    path.write_text('a 8c105000 2 i32\n' + row + '\n')
                    content.entries(path)

    def test_rejects_another_release_before_writing(self):
        with TemporaryDirectory() as folder:
            with self.assertRaisesRegex(ValueError, GAME.name):
                content.generate(Path(folder), bytes(256))
            self.assertFalse(list(Path(folder).iterdir()))

    def test_removed_span_leaves_an_unexpected_include(self):
        items = [content.Entry(name, content.LOAD_ADDRESS + i * 4, 1, 'u32')
                 for i, name in enumerate(('first', 'second'))]
        with TemporaryDirectory() as folder, patch.object(content, 'entries', return_value=items):
            out = Path(folder)
            content.generate(out, None)
            items.pop()
            old = out/'content/second.inc'
            before = old.read_bytes()
            with self.assertRaisesRegex(ValueError, 'second.inc'):
                content.generate(out, None)
            self.assertEqual(old.read_bytes(), before)

    def test_invalid_last_span_preserves_previous_outputs(self):
        items = [content.Entry('first', content.LOAD_ADDRESS, 1, 'u32'),
                 content.Entry('last', content.LOAD_ADDRESS + 4, 2, 'text', 1)]
        with (TemporaryDirectory() as folder, patch.object(content, 'entries', return_value=items),
              patch.object(content.disc, 'checked')):
            out = Path(folder)
            content.generate(out, b'\x01\0\0\0a\0')
            first = out/'content/first.inc'
            before = first.read_bytes()
            with self.assertRaisesRegex(ValueError, 'last: unexpected string'):
                content.generate(out, b'\x02\0\0\0ab')
            self.assertEqual(first.read_bytes(), before)

    def test_every_include_has_one_consumer_and_compiles_without_disc(self):
        sources = []
        names = []
        for source in Path('src').rglob('*.c'):
            includes = re.findall(rb'#include "content/([^"]+)\.inc"', source.read_bytes())
            if includes:
                sources.append(source)
                names.extend(name.decode() for name in includes)
        if RELEASE.region == 'jp':
            names = [name for name in names if not name.startswith('stage6_steps_')]
        self.assertCountEqual(names, [item.name for item in content.entries()])
        with TemporaryDirectory() as folder:
            root = Path(folder)
            self.assertEqual(content.generate(root, None), 0)
            files = list((root / 'content').glob('*.inc'))
            self.assertCountEqual(names, [path.stem for path in files])
            subprocess.run(['cc', '-std=c99', '-fsyntax-only', '-Isrc', *DEFINES,
                            '-I' + folder, *sources], check=True)
            # A missing include must be restored without touching unrelated units.
            os.utime(files[0], (10, 10))
            files[1].unlink()
            content.generate(root, None)
            self.assertEqual(files[0].stat().st_mtime, 10)
            self.assertTrue(files[1].is_file())

    def test_regional_layouts(self):
        with patch.object(content.disc, 'RELEASE', content.disc.RELEASES['jp']):
            jp = {item.name: item for item in content.entries()}
            self.assertNotIn('stage6_steps_0', jp)
            self.assertEqual(jp['player_names'].strings, 15)
            self.assertEqual(jp['demo_replay_steps'].address, 0x8c1e78f8)
            self.assertEqual(jp['save_prompts'].address, 0x8c2143ac)
        with patch.object(content.disc, 'RELEASE', content.disc.RELEASES['eu']):
            with self.assertRaisesRegex(ValueError, '1ST_READ'):
                content.entries(program='1ST_READ.BIN')
            ntsc = {item.name: item for item in content.entries(program='JET.BIN')}
            pal = {item.name: item for item in content.entries(program='JET_PAL.BIN')}
            self.assertEqual(ntsc['skater_settings'].address, 0x8c180f0c)
            self.assertEqual(pal['skater_settings'].address, 0x8c18136c)
            self.assertEqual(pal['stage6_steps_12'].address, 0x8c20df04)
        for tables in (jp, ntsc, pal):
            self.assertEqual(tables['editor_latin_keys'].count, 20)
            self.assertEqual(tables['music_entries'].count, 199)
            self.assertEqual(tables['music_clips'].count, 922)
            self.assertEqual(tables['save_prompts'].strings, 15)

    def test_music_pointers_are_relative_to_the_clip_array(self):
        base = content.LOAD_ADDRESS
        clips = content.Entry('music_clips', base, 2, 'clip')
        songs = content.Entry('music_entries', base + 16, 1, 'playlist')
        data = pack('<iIiIIii', 2, base + 8, 5, 0, base, 2, 0)
        self.assertEqual(content.initializer(clips, data, clips).strip(),
                         '{2, {&clips[1]}},\n    {5, {0}},')
        self.assertEqual(content.initializer(songs, data, clips).strip(), '{&clips[0], 2, 0},')
        for offset in (-8, 1, 16):
            bad = data[:16] + pack('<Iii', base + offset, 0, 0)
            with self.assertRaisesRegex(ValueError, 'invalid music clip'):
                content.initializer(songs, bad, clips)

    def test_archive_pointers_are_relative_to_their_load_buffers(self):
        def table(kind, *words):
            item = content.Entry('table', content.LOAD_ADDRESS, len(words), kind)
            return content.initializer(item, pack(f'<{len(words)}I', *words)).strip()

        self.assertEqual(table('stage_model', 0x8cb43e74), '(Model *)(stage_buffer + 0x43e74),')
        self.assertEqual(table('placement_list', 0x8cdbfec0), '(Placement **)(stage_buffer + 0x2bfec0),')
        self.assertEqual(table('pedestrian_model', 0x8cad11f4), '(Model *)(enemy_buffer + 0xd11f4),')
        self.assertEqual(table('enemy_motion', 0x8ca09fb4, 0xffffffff, 0),
                         '(Motion *)(enemy_buffer + 0x9fb4),\n    UNUSED_MOTION,\n    0,')
        for kind, address in (('stage_model', 0x8caffffc), ('stage_track', 0x8cde0000),
                              ('stage_collision', 0x8cb00001), ('enemy_model', 0xffffffff),
                              ('enemy_motion', 0x8ca31000), ('pedestrian_motion', 0x8ca09fb4)):
            with self.subTest(kind=kind, address=address), self.assertRaisesRegex(ValueError, 'table: invalid'):
                table(kind, address)

    def test_text_preserves_encoded_bytes_and_empty_fields(self):
        item = content.Entry('names', content.LOAD_ADDRESS, 4, 'text', 2)
        self.assertEqual(content.initializer(item, b'\x83\x5c\0\0').split(),
                         [r'"\x83\x5c",', '"",'])
        self.assertEqual(content.initializer(item, None).split(), ['"",', '"",'])
        with self.assertRaisesRegex(ValueError, 'boundaries'):
            content.initializer(item, b'abc\0')

    def test_cells_and_motion_records(self):
        item = content.Entry('visible', content.LOAD_ADDRESS, 3, 'cells')
        self.assertEqual(content.initializer(item, None).strip(), '-1, -1, -1,')
        with self.assertRaisesRegex(ValueError, 'unterminated'):
            content.initializer(item, pack('<3i', 0, -1, 2))
        item = content.Entry('step', content.LOAD_ADDRESS, 1, 'scroll')
        with self.assertRaisesRegex(ValueError, 'short'):
            content.initializer(item, bytes(15))
        data = pack('<2f2i', -0.0, -3.25, 15, 0)
        self.assertEqual(content.initializer(item, data).strip(), '{-0.0F, -3.25F, 15, 0},')
        for value in (float('inf'), float('-inf'), float('nan')):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, 'step: nonfinite'):
                content.initializer(item, pack('<2f2i', value, 0, 0, 0))

    @unittest.skipUnless(GAME.is_file() and sys.byteorder == 'little', 'needs game and little-endian host')
    def test_compiled_data_matches_disc(self):
        # Read typed C objects back through the host compiler. Include the
        # units directly so this also exercises file-local arrays.
        units = ('stages/shibuya/visibility_data', 'stages/kogane/volumes',
                 'player/player_motion', 'stages/grind_square/scroll', 'event/events',
                 'hud/trick_names', 'object/object_lights', 'vmu/lcd_images', 'save/icons',
                 'menu/player_select', 'hud/font3d', 'sound/music/stream_files', 'text/save_text',
                 'sound/test/sound_test_name')
        objects = {
            'stage1_visible': 'visible_cells',
            'stage1_quad_data': 'quads',
            'stage1_region_data': 'regions',
            'stage1_lights': 'stage1_lights',
            'stage1_color_lights': 'stage1_color_lights',
            'stage2_plane_3': 'stage2_plane_3',
            'stage2_volumes': 'volumes',
            'player_motion_choices': 'player_motion_choices',
            'player_actions': 'player_actions',
            'stage6_steps_12': 'steps_12',
            'events': 'events',
            'trick_text': 'trick_text',
            'object_lights_sets': 'object_lights_sets',
            'object_light_directions_sets': 'object_light_directions_sets',
            'lcd_images': 'lcd_images',
            'small_palette': 'small_palette',
            'small_icon': 'small_icon',
            'player_names': 'names',
            'font3d_english_codes': 'font3d_english_codes',
            'music_files': 'music_files',
            'save_prompts': 'save_prompts',
            'sound_test_strings': 'sound_test_strings',
        }
        if RELEASE.region == 'jp':
            del objects['stage6_steps_12']
        source = '#include <stdio.h>\n' + ''.join(f'#include "{unit}.c"\n' for unit in units)
        source += 'unsigned char game_buffer[1024] = {0}, demo_buffer[0x30000] = {0};\n'
        source += 'int main(void) {\n'
        source += ''.join(f'fwrite(&{obj}, sizeof({obj}), 1, stdout);\n' for obj in objects.values())
        source += 'return 0;\n}\n'

        image = GAME.read_bytes()
        entries = {item.name: item for item in content.entries()}
        with TemporaryDirectory() as folder:
            exe = Path(folder) / 'dump'
            size = content.generate(Path(folder), image)
            self.assertEqual(size, sum(item.size for item in entries.values()))
            subprocess.run(['cc', '-std=c99', '-Isrc', *DEFINES, '-I' + folder,
                            '-x', 'c', '-', '-o', exe], input=source.encode(), check=True)
            payload = subprocess.check_output([exe])
        for name in objects:
            item = entries[name]
            offset = item.address - content.LOAD_ADDRESS
            self.assertTrue(payload[:item.size] == image[offset:offset + item.size], name)
            payload = payload[item.size:]
        self.assertFalse(payload)


if __name__ == '__main__':
    unittest.main()
