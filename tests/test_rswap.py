"""Exercise the register exchange with small SH-4 objects built in memory."""
from pathlib import Path
from struct import pack, pack_into, unpack_from
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import rswap


def object_bytes(words, relocs=(), debug=()):
    """Build an ELF function with optional (site, target) pairs in .text."""
    data = bytearray(52)
    headers = [bytes(40)]
    names = b'\0.strtab\0.text\0.symtab\0.rela.text\0.debug\0function\0'

    def section(name, kind, body, flags=0, link=0, info=0, step=0):
        data.extend(bytes(-len(data) % 4))
        headers.append(pack('<10I', names.index(name), kind, flags, 0, len(data),
                            len(body), link, info, 4, step))
        data.extend(body)

    text = pack(f'<{len(words)}H', *words)
    symbol = pack('<IIIBBH', names.index(b'function'), 0, len(text), 0x12, 0, 2)
    entries = b''.join(pack('<IIi', site, 0x101, target) for site, target in relocs)
    section(b'.strtab', 3, names)
    section(b'.text', 1, text, flags=6)
    section(b'.symtab', 2, bytes(16) + symbol, link=1, info=1, step=16)
    section(b'.rela.text', 4, entries, link=3, info=2, step=12)
    section(b'.debug', 1, pack(f'<{len(debug)}H', *debug))
    pack_into('<16sHH5I6H', data, 0, b'\x7fELF\1\1\1', 1, 42, 1, 0, 0, len(data),
              0, 52, 0, 0, 40, len(headers), 1)
    return bytes(data) + b''.join(headers)


class RegisterSwapTest(unittest.TestCase):
    def assert_exchange(self, words, expected, relocs=()):
        # Even an identical sequence of words in .debug must stay intact.
        original = object_bytes(words, relocs, debug=words)
        actual = rswap.exchange(original)
        self.assertEqual(actual, object_bytes(expected, relocs, debug=words))
        self.assertEqual(rswap.exchange(actual), original)

    def test_operands_leave_displacements_immediates_and_fr_registers_alone(self):
        self.assert_exchange(
            [0x2122, 0x1121, 0x8121, 0x8412, 0x4111, 0x4215, 0xe112, 0x7221,
             0x8812, 0xf128, 0xf12b, 0xf121, 0xf12c, 0xf12d, 0x000b, 0x6123],
            [0x2212, 0x1211, 0x8111, 0x8422, 0x4211, 0x4115, 0xe212, 0x7121,
             0x8812, 0xf118, 0xf22b, 0xf121, 0xf12c, 0xf12d, 0x000b, 0x6213])

    def test_pc_relative_pools_can_look_like_instructions(self):
        # The word at 10 and the long at 12 contain register-shaped nibbles.
        self.assert_exchange(
            [0x9103, 0xd202, 0xa004, 0x6213, 0, 0x2122, 0xe122, 0x4111, 0x000b, 0x0009],
            [0x9203, 0xd102, 0xa004, 0x6123, 0, 0x2122, 0xe122, 0x4111, 0x000b, 0x0009])

    def test_call_and_conditional_delay_slots(self):
        # BT/S takes the early return or falls through to a call and a loop.
        self.assert_exchange(
            [0x8d03, 0xe112, 0x420b, 0x312c, 0x8bfa, 0x000b, 0x4111],
            [0x8d03, 0xe212, 0x410b, 0x321c, 0x8bfa, 0x000b, 0x4211])

    def test_switch_table_relocations_lead_to_distinct_cases(self):
        # Check a two-entry switch with a default return and two case returns.
        bounds = [0xe004, 0x3207, 0x8908, 0xe003, 0x3203, 0x8b05, 0x3208, 0x4208]
        adjusted = [0xe004, 0x3107, 0x8908, 0xe003, 0x3103, 0x8b05, 0x3108, 0x4108]
        self.assert_exchange(
            bounds + [0xc702, 0x012e, 0x412b, 0x0009, 0x000b, 9, 0, 0, 0, 0, 0x000b, 0x6213, 0x000b, 0x2122],
            adjusted + [0xc702, 0x021e, 0x422b, 0x0009, 0x000b, 9, 0, 0, 0, 0, 0x000b, 0x6123, 0x000b, 0x2212],
            [(28, 36), (32, 40)])

    def test_switch_bounds_use_comparison_signedness(self):
        # The lower bound (-129) comes from a literal and the upper (-128)
        # fits in MOV's immediate byte. Both share a 32-bit register.
        words = [0xe080, 0x3207, 0x8908, 0xd009, 0x3203, 0x8b05, 0x3208, 0x4208,
                 0xc702, 0x012e, 0x412b, 9, 0x000b, 9, 0, 0, 0, 0, 0x000b, 9,
                 0x000b, 9, 0xff7f, 0xffff]
        relocs = {28: ('.text', 36), 32: ('.text', 40)}
        for signed in (True, False):
            words[1], words[4] = (0x3207, 0x3203) if signed else (0x3206, 0x3202)
            cases = rswap.switch_cases(20, lambda pc: words[pc // 2], relocs)
            self.assertEqual(list(cases), [36, 40])

    def test_no_branch_can_bypass_the_switch_load(self):
        words = [0xe004, 0x3207, 0x8908, 0xe003, 0x3203, 0x8b05, 0x3208, 0x4208,
                 0xc702, 0x012e, 0x412b, 9, 0x000b, 9, 0, 0, 0, 0, 0x000b, 9, 0x000b, 9]
        unchecked = words.copy()
        unchecked[5] = 0x8bff
        with self.assertRaisesRegex(ValueError, 'bypasses switch bounds'):
            rswap.exchange(object_bytes(unchecked, [(28, 36), (32, 40)]))
        for bypass in (18, 20):
            with self.subTest(bypass=bypass), self.assertRaisesRegex(ValueError, 'bypasses'):
                rswap.exchange(object_bytes(words, [(28, 36), (32, bypass)]))

    def test_invalid_jump_register_and_case_address(self):
        words = [0xe004, 0x3207, 0x8908, 0xe003, 0x3203, 0x8b05, 0x3208, 0x4208,
                 0xc702, 0x012e, 0x412b, 9, 0x000b, 9, 0, 0, 0, 0, 0x000b, 9, 0x000b, 9]
        with self.assertRaisesRegex(ValueError, 'invalid .text offset'):
            rswap.exchange(object_bytes(words, [(28, 36), (32, 41)]))
        words[10] = 0x422b
        with self.assertRaisesRegex(ValueError, 'unrecognized indirect jump'):
            rswap.exchange(object_bytes(words, [(28, 36), (32, 40)]))

    def test_switch_extent_excludes_adjacent_local_pointer(self):
        words = [0xe003, 0x3207, 0x8908, 0xe003, 0x3203, 0x8b05, 0x3208, 0x4208,
                 0xc702, 0x012e, 0x412b, 9, 0x000b, 9, 0, 0, 0, 0, 0xe101, 0x000b, 9]
        with self.assertRaisesRegex(ValueError, 'local relocation'):
            rswap.exchange(object_bytes(words, [(28, 24), (32, 36)]))

    def test_metadata_cannot_alias_code(self):
        data = bytearray(object_bytes([0x000b, 0x2122], debug=[0, 0]))
        headers = unpack_from('<I', data, 32)[0]
        # Point section five (.debug) at the same bytes as section two (.text).
        text = unpack_from('<I', data, headers + 2 * 40 + 16)[0]
        pack_into('<I', data, headers + 5 * 40 + 16, text)
        with self.assertRaisesRegex(ValueError, 'overlaps .debug'):
            rswap.exchange(bytes(data))

    def test_invalid_code_or_ambiguous_data_leave_the_file_untouched(self):
        cases = [
            ([0xe101, 0xffff, 0x000b, 0x0009], []),  # Unsupported instruction.
            ([0x000b], []),                         # No delay slot.
            ([0x000b, 0x8900], []),                 # Branch in a delay slot.
            ([0xa000, 0x0009], []),                 # Target at the first byte after .text.
            ([0x8dff, 0x0009, 0x000b, 0x0009], []),  # Branch into its own slot.
            ([0xd100, 0x000b, 0x6213, 0], []),      # Literal overlaps the return slot.
            ([0x91ff, 0x000b, 0x0009], []),         # Out-of-bounds literal.
            ([0x000b, 0x0009, 0x6213], []),         # Unexplained trailing word.
            ([0x000b, 0x0009, 0, 0], [(4, 2)]),    # Pointer into a delay slot.
            ([0xc701, 0x012e, 0x412b, 0x0009, 0, 0], []),  # No switch targets.
        ]
        with TemporaryDirectory() as folder:
            path = Path(folder)/'unit.o'
            for words, relocs in cases:
                with self.subTest(words=words):
                    data = object_bytes(words, relocs)
                    path.write_bytes(data)
                    with self.assertRaises(ValueError):
                        rswap.apply(path)
                    self.assertEqual(path.read_bytes(), data)

    def test_count_is_per_instruction(self):
        with TemporaryDirectory() as folder:
            path = Path(folder)/'unit.o'
            words = [0x9102, 0xf128, 0x000b, 0x6123, 0xe101]
            data = object_bytes(words, debug=words)
            path.write_bytes(data)
            self.assertEqual(rswap.apply(path), 3)
            expected = [0x9202, 0xf118, 0x000b, 0x6213, 0xe101]
            self.assertEqual(path.read_bytes(), object_bytes(expected, debug=words))
