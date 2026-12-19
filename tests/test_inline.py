"""Exercise the forms of asmsh embedded in the two SDKs."""
import io
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import inline


class ExpansionTest(unittest.TestCase):
    def test_nested_calls_repeat_and_comments(self):
        rows = r""".MACRO INNER x,y
pair \x,\y ; \unused
.ENDM
.MACRO OUTER arg
.AREPEAT 2
INNER \arg,other
.AENDR
.ENDM
OUTER first
OUTER second""".splitlines()
        self.assertEqual(inline.expand(rows), [r'pair first,other ; \unused'] * 2 +
                         [r'pair second,other ; \unused'] * 2)

    def test_nested_repeats(self):
        rows = ['.AREPEAT 2', '.AREPEAT 3', 'NOP', '.AENDR', '.AENDR']
        self.assertEqual(inline.expand(rows), ['NOP'] * 6)

    def test_conditional_in_macro(self):
        rows = ['.MACRO WRITE', '.AIF CACHED EQ 1', 'MOVCA.L R0,@R2', '.AENDI',
                '.AIF CACHED EQ 0', 'PREF @R2', '.AENDI', '.ENDM', 'WRITE']
        self.assertEqual(inline.expand(rows, ['-DCACHED=1']), ['MOVCA.L R0,@R2'])
        self.assertEqual(inline.expand(rows, ['-DCACHED']), ['MOVCA.L R0,@R2'])
        self.assertEqual(inline.expand(rows, ['-DCACHED=0']), ['PREF @R2'])
        with self.assertRaisesRegex(ValueError, 'unsupported assembly condition'):
            inline.expand(rows)

    def test_entry_follows_first_code_section(self):
        source = """#pragma inline_asm(f)
int f(void)
{
.SECTION P,CODE
MOV #1,R0
.SECTION P,CODE
RTS
NOP
}"""
        _, rows, _ = inline.bodies(source)
        self.assertEqual(rows[1:4], ['.SECTION P,CODE', '_f:', 'MOV #1,R0'])

    def test_late_section_cannot_move_entry_past_an_instruction(self):
        source = """#pragma inline_asm(f)
int f(void)
{
MOV #1,R0
.SECTION P,CODE
RTS
NOP
}"""
        _, rows, _ = inline.bodies(source)
        self.assertEqual(rows[1:3], ['_f:', 'MOV #1,R0'])

    def test_shared_prototype_keeps_other_functions_private(self):
        for declaration, expected in [
            ('f(void), g(void)', 'extern void f(void); static void g(void);'),
            ('g(int x, int y), f(void)', 'static void g(int x, int y); extern void f(void);'),
        ]:
            with self.subTest(declaration=declaration):
                source = (f'static void {declaration};\n#pragma inline_asm(f)\n'
                          'static void f(void)\n{\nRTS\nNOP\n}\n')
                c, _, _ = inline.bodies(source)
                self.assertIn(expected, c)
                self.assertEqual(c.count('extern void f(void)'), 2)

    def test_private_variable_after_assembly_prototype(self):
        result = inline.external_declarations('static int f(void), count;\n', ['f'])
        self.assertEqual(result, 'extern int f(void); static int count;\n')

    def test_private_declarations_keep_their_specifiers(self):
        for specifiers in ('int static', 'static\nint'):
            header = specifiers + ' f(void)'
            source = f'{header};\n#pragma inline_asm(f)\n{header}\n{{\nRTS\nNOP\n}}'
            c, rows, _ = inline.bodies(source)
            self.assertEqual(c.count(header.replace('static', 'extern')), 2)
            self.assertNotIn('.EXPORT', ''.join(rows))

    def test_latin1_preserves_utf8_bytes_in_strings(self):
        source = 'const char *s = "Å";\n'.encode()
        c, _, _ = inline.bodies(source.decode('latin-1'))
        self.assertEqual(c.encode('latin-1'), source)

    def test_bad_arguments_and_unbalanced_blocks(self):
        cases = [
            ['.MACRO M a,b', '.ENDM', 'M x'],
            ['.MACRO M a,b', '.ENDM', 'M x,'],
            ['.MACRO M a,a', '.ENDM'],
            ['.MACRO M', r'pair \unknown', '.ENDM', 'M'],
            ['.MACRO A', 'B', '.ENDM', '.MACRO B', 'A', '.ENDM', 'A'],
            ['.MACRO M'],
            ['.AREPEAT -1', '.AENDR'],
            ['.AREPEAT 32'],
            ['.ENDM'],
        ]
        for rows in cases:
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                inline.expand(rows)

    def test_definition_follows_data_reservation(self):
        body = """#pragma inline_asm(calc_matrices)
void calc_matrices(void)
{
        .SECTION    BSG,DATA,ALIGN=4
light_to_view_matrix:
        .RES.L      16
        .SECTION    PSG,CODE,ALIGN=4
        rts
        nop
}"""
        _, rows, names = inline.bodies(body)
        self.assertEqual(names, ['calc_matrices'])
        label = rows.index('_calc_matrices:')
        self.assertIn('PSG,CODE', rows[label - 1])
        self.assertLess(rows.index('light_to_view_matrix:'), label)

    def test_reject_unmatched_or_partial_bodies(self):
        for text in [
            '#pragma inline_asm(a)\nvoid b(void)\n{\n}',
            '#pragma inline_asm(a)\nvoid a(void)\n{',
            '#pragma asm\n.IMPORT _name',
            '#pragma endasm',
            'void a(void)\n{\n#pragma asm\npart\n#pragma endasm\nreturn;\n}',
            'void a(void)\n{\ncall();\n#pragma asm\npart\n#pragma endasm\n}',
            '#pragma inline_asm(a)\nvoid a(void)\n{\n.END\n}',
        ]:
            with self.subTest(source=text), self.assertRaises(ValueError):
                inline.bodies(text)


@unittest.skipUnless(shutil.which('cc'), 'host C compiler unavailable')
class TranslationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(temp.cleanup)
        cls.shckit = Path(temp.name)/'shckit'
        subprocess.run(['cc', '-std=c99', 'tools/shckit/main.c', 'tools/shckit/shckit.c',
                        '-o', cls.shckit], check=True)

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.out = self.root/'mixed unit'
        self.flags = ['-Isdk/include', '-Isdk', '-DDREAMCAST']

    def test_asmsh_repeats(self):
        translated = inline.split(Path('sdk/msl/divide.src'), self.out, self.shckit)
        self.assertEqual(translated.suffix, '.s')
        code = translated.read_text()
        self.assertNotIn('.AREPEAT', code)
        self.assertIn('__l_divs:', code)
        self.assertEqual(code.split('__l_divu:')[0].count('DIV1'), 32)

    def test_toon_vertex_stores(self):
        source = Path('src/motion/chunk_vertices.src')
        for cached in (0, 1):
            path = inline.split(source, self.out, self.shckit,
                                flags=[f'-DSHINE_SCENERY={cached}'])
            code = path.read_text()
            for label in ('lit_vertex', 'plain_vertex'):
                with self.subTest(cached=cached, loop=label):
                    loop = code.split(label + ':')[1].split('BF/S')[0]
                    # The lit loop opens a cache line with its light bit.
                    first = cached and label == 'lit_vertex'
                    self.assertEqual(loop.count('@-R2'), 7 if first else 8)
                    self.assertEqual(loop.count('MOVCA.L'), cached)
                    self.assertEqual(loop.count('OCBI'), 1 - cached)
                    self.assertEqual(len(re.findall(r'PREF\s+@R2', loop)), 1 - cached)

    def test_never_replace_input(self):
        source = self.root/'inline.src'
        original = Path('sdk/msl/divide.src').read_bytes()
        source.write_bytes(original)
        with self.assertRaises(ValueError):
            inline.split(source, self.root, self.shckit)
        self.assertEqual(source.read_bytes(), original)

    def test_hard_link_to_input(self):
        self.out.mkdir()
        source = self.root/'input.src'
        original = b'.AREPEAT 2\nNOP\n.AENDR\n'
        source.write_bytes(original)
        os.link(source, self.out/'inline.src')
        with self.assertRaisesRegex(ValueError, 'replace its source'):
            inline.split(source, self.out, self.shckit)
        self.assertEqual(source.read_bytes(), original)

    def test_werror_preserves_preprocessor_diagnostics(self):
        source = self.root/'literal.c'
        source.write_text("#pragma inline_asm(f)\nint f(void)\n{\n        MOV #H'7F,R0\n}\n")
        relative = Path(os.path.relpath(self.out))
        path = inline.split(source, relative, self.shckit, gcc='cc', flags=['-Werror'])
        self.assertIn(str(self.out.resolve()/'inline.s'), path.read_text())
        source.write_text('#warning check configuration\n' + source.read_text())
        with patch('inline.sys.stderr', buffer=io.BytesIO()) as stderr:
            with self.assertRaises(subprocess.CalledProcessError):
                inline.split(source, self.out, self.shckit, gcc='cc', flags=['-Werror'])
            self.assertIn(b'check configuration', stderr.buffer.getvalue())

    def test_header_macros_and_function_scope_asm(self):
        source = Path('sdk/ninja/njCnkSimpleTextureD8Env.c')
        dep = self.out/'unit.d'
        path = inline.split(source, self.out, self.shckit, gcc='cc', flags=self.flags, depfile=dep)
        self.assertEqual(path.suffix, '.i')
        c = path.read_text()
        self.assertNotIn('#pragma asm', c)
        self.assertIn('":"(_njCnkSimpleTextureD8Env)', c)
        self.assertIn('unit.o:', dep.read_text())
        self.assertIn('njcnksimpleenv.h', dep.read_text())
        asm = (self.out/'inline.s').read_text()
        self.assertIn('__njCnkSimpleTextureD8Env:', asm)
        for token in ['.MACRO', 'START_STRIPS', 'ENV_BEGIN', 'READ_NORMAL']:
            self.assertNotIn(token, asm)

    def test_disabled_bodies_need_no_translator(self):
        source = self.root/'guard.c'
        source.write_text('#ifndef NONMATCHING\n#pragma inline_asm(foo)\n#endif\nint marker;\n')
        path = inline.split(source, self.out, self.root/'missing', gcc='cc', flags=['-DNONMATCHING'])
        self.assertIn('int marker;', path.read_text())
        self.assertNotIn('inline_asm', path.read_text())
        self.assertFalse((self.out/'inline.s').exists())

    def test_assembly_entry_visibility(self):
        source = Path('sdk/shinobi/syIntCtrl.c')
        path = inline.split(source, self.out, self.shckit, gcc='cc', flags=self.flags)
        c = path.read_text()
        self.assertIn('extern void purge_lines(', c)
        self.assertNotIn('static void purge_lines(', c)
        asm = (self.out/'inline.s').read_text()
        self.assertIn('_purge_lines:', asm)
        self.assertNotRegex(asm, r'\.global\s+_purge_lines\b')
        self.assertRegex(asm, r'\.global\s+_syIntEnableInt\b')

    @unittest.skipUnless(shutil.which(os.environ.get('SH_PREFIX', 'sh-elf-') + 'gcc'),
                         'SuperH GCC unavailable')
    @unittest.skipUnless(Path('external/sh4zam/include/sh4zam/shz_vector.h').is_file(),
                         'SH4ZAM unavailable')
    def test_gcc_links_private_calls_within_one_object(self):
        prefix = os.environ.get('SH_PREFIX', 'sh-elf-')
        source = Path('sdk/shinobi/syIntCtrl.c')
        flags = self.flags + ['-ml', '-m4-single-only', '-Os', '-std=gnu17', '-ffreestanding',
                              '-DNONMATCHING', '-isystem', 'external/sh4zam/include']
        path = inline.split(source, self.out, self.shckit, gcc=prefix+'gcc', flags=flags)
        obj = self.out/'unit.o'
        subprocess.run([prefix+'gcc', *flags, '-c', path, '-o', obj], check=True)
        symbols = subprocess.check_output([prefix+'nm', obj], text=True)
        self.assertRegex(symbols, r'(?m) t _purge_lines$')
        self.assertRegex(symbols, r'(?m) T _syIntEnableInt$')


if __name__ == '__main__':
    unittest.main()
