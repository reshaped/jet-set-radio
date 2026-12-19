"""Compile the port's Ninja and SH4ZAM routines and run them on the SH-4 model."""

import ctypes
from fractions import Fraction
import math
import os
from pathlib import Path
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
sys.path.insert(0, str(TESTS))
sys.path.insert(0, str(ROOT / 'tools'))

import gcc as dc_gcc
import inline
import sh4


SH4ZAM = ROOT / 'external/sh4zam'
RETURN = 0xfffffff0
STACK_TOP = 0x0c0f0000
STEPS = 200000
NAN_BITS = 0x7fbfffff


def find_sh_prefix():
    """Locate the sh-elf- toolchain prefix, or return None if unavailable."""
    env_prefix = os.environ.get('SH_PREFIX')
    if env_prefix and Path(f'{env_prefix}gcc').is_file():
        return env_prefix
    env_root = os.environ.get('SH_ELF')
    if env_root:
        candidate = Path(env_root) / 'bin/sh-elf-'
        if Path(f'{candidate}gcc').is_file():
            return str(candidate)
    local = ROOT / 'tools/sh-elf/bin/sh-elf-'
    if Path(f'{local}gcc').is_file():
        return str(local)
    on_path = shutil.which('sh-elf-gcc')
    if on_path:
        return on_path[:-3]
    return None


SH_PREFIX = find_sh_prefix()


def f32_to_bits(value):
    return struct.unpack('<I', struct.pack('<f', float(value)))[0]


def bits_to_f32(bits):
    return struct.unpack('<f', struct.pack('<I', bits & 0xffffffff))[0]


def signed32(word):
    word &= 0xffffffff
    return word - 0x100000000 if word & 0x80000000 else word


def fsqrt_bits(a):
    value = sh4.exact(a)
    if value == 0:
        return a & sh4.SIGN
    if value < 0:
        return NAN_BITS
    # Exact square root rounded toward zero: floor(sqrt(num * den * 2^256)) / (den * 2^128).
    root = Fraction(math.isqrt(value.numerator * value.denominator * (1 << 256)),
                    value.denominator * (1 << 128))
    return sh4.toward_zero(root, 0)


def ffloat_bits(word):
    return sh4.toward_zero(Fraction(signed32(word)), 0)


def ftrc_bits(bits):
    val = sh4.exact(bits)
    truncated = int(val)
    if truncated >= 0x7fffffff:
        return 0x7fffffff
    if truncated <= -0x80000000:
        return 0x80000000
    return truncated & 0xffffffff


class ConsoleFpu:
    """Host wrapper around tests/kernels/console.c for bit-exact SH-4 FPU ops."""

    def __init__(self, lib):
        self.lib = lib
        u32 = ctypes.c_uint32
        self._fipr = lib.console_fipr
        self._fipr.argtypes = [ctypes.POINTER(u32), ctypes.POINTER(u32)]
        self._fipr.restype = u32
        self._ftrv = lib.console_ftrv
        self._ftrv.argtypes = [ctypes.POINTER(u32), ctypes.POINTER(u32)]
        self._ftrv.restype = None
        self._fsca = lib.console_fsca
        self._fsca.argtypes = [u32, ctypes.POINTER(u32)]
        self._fsca.restype = None
        self._fsrra = lib.console_fsrra
        self._fsrra.argtypes = [u32]
        self._fsrra.restype = u32

    def fipr(self, m, n):
        am = (ctypes.c_uint32 * 4)(*m)
        an = (ctypes.c_uint32 * 4)(*n)
        return self._fipr(am, an)

    def ftrv(self, xmtrx, vec):
        ax = (ctypes.c_uint32 * 16)(*xmtrx)
        av = (ctypes.c_uint32 * 4)(*vec)
        self._ftrv(ax, av)
        return list(av)

    def fsca(self, angle):
        pair = (ctypes.c_uint32 * 2)()
        self._fsca(angle & 0xffffffff, pair)
        return pair[0], pair[1]

    def fsrra(self, x):
        return self._fsrra(x & 0xffffffff)


class ExtendedMachine(sh4.Machine):
    """Run linked GCC code and check the SH-4 calling convention."""

    def __init__(self, fpu, *, forbid_p2_movca=True):
        super().__init__(fpu)
        self.pc = 0
        self.code = {}
        self.bank_swaps = set()
        self.movca_addrs = []
        self.forbid_p2_movca = forbid_p2_movca

    def load_elf(self, objdump, elf_path):
        """Load code instructions and all allocatable sections from a linked ELF."""
        self.code.clear()
        dis = subprocess.run([str(objdump), '-d', str(elf_path)],
                             stdout=subprocess.PIPE, check=True, text=True).stdout
        for line in dis.splitlines():
            row = sh4.LINE.match(line)
            if row:
                operands = re.sub(r'\s*<[^>]*>', '', re.sub(r'\s*!.*', '', row[5])).strip()
                ops = [part.strip() for part in sh4.OPERANDS.split(operands)] if operands else []
                self.code[int(row[1], 16)] = (row[4], ops)
        # Load all section bytes (.text pools, .rodata, .data) via objdump -s.
        proc = subprocess.run(
            [str(objdump), '-s', '-j', '.text', '-j', '.rodata', '-j', '.data',
             str(elf_path)],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        for line in proc.stdout.splitlines():
            m = re.match(r'\s*([0-9a-f]+)\s+((?:[0-9a-f]{8}\s+){0,3}[0-9a-f]{2,8})\s{2,}', line)
            if not m:
                continue
            base = int(m[1], 16)
            raw = bytes.fromhex(''.join(m[2].split()))
            for i, b in enumerate(raw):
                self.memory[base + i] = b
        # Also include disassembly bytes (in case .text had zero runs).
        for addr, b in sh4.image(objdump, elf_path).items():
            self.memory[addr] = b

    def run(self, entry, arguments=(), floats=(), stacked=()):
        """Call entry following SH-4 GCC ABI and verify callee-saved invariants."""
        self.written.clear()
        self.movca_addrs.clear()
        self.counted = 0
        self.sz = 0
        self.r[15] = STACK_TOP
        # Populate sentinel values in callee-saved registers.
        saved_r = {i: 0x51a00000 | i for i in range(8, 15)}
        for reg, val in saved_r.items():
            self.r[reg] = val
        saved_fr = {i: f32_to_bits(100.0 + i) for i in range(12, 16)}
        for reg, val in saved_fr.items():
            self.front[reg] = val

        for i, arg in enumerate(arguments):
            self.r[4 + i] = arg & 0xffffffff
        for i, flt in enumerate(floats):
            self.front[4 + i] = flt & 0xffffffff
        for i, word in enumerate(stacked):
            self.store(self.r[15] + 4 * i, word)
        self.written.clear()

        entry_bank = self.fr
        self.pr = RETURN
        pc = entry
        while pc != RETURN:
            if self.counted > STEPS:
                raise sh4.Unmodeled(f'exceeded {STEPS} instructions at {pc:#x}')
            taken = self.execute(pc)
            if taken is None:
                pc += 2
            elif taken[0] == 'now':
                pc = taken[1]
            else:
                slot_mnem, slot_ops = self.code.get(pc + 2, ('', ()))
                sh4.slotted(pc + 2, slot_mnem, slot_ops)
                if self.execute(pc + 2) is not None:
                    raise sh4.Unmodeled(f'{pc + 2:#x}: branch in delay slot')
                pc = pc + 4 if taken[0] == 'past' else taken[1]

        if self.pr != RETURN:
            raise AssertionError(f'PR corrupted on return: {self.pr:#x}')
        if self.fr != entry_bank and entry not in self.bank_swaps:
            raise AssertionError('FPSCR.FR changed on return')
        if self.sz != 0:
            raise AssertionError(
                f'FPSCR.SZ corrupted on return: SZ={self.sz}')
        if self.r[15] != STACK_TOP:
            raise AssertionError(
                f'R15 unbalanced: got {self.r[15]:#x}, expected {STACK_TOP:#x}')
        for reg, expected in saved_r.items():
            if self.r[reg] != expected:
                raise AssertionError(
                    f'callee-saved R{reg} clobbered: {self.r[reg]:#x} != {expected:#x}')
        for reg, expected in saved_fr.items():
            if self.front[reg] != expected:
                raise AssertionError(
                    f'callee-saved FR{reg} clobbered: {self.front[reg]:#x} != {expected:#x}')
        return self.r[0]

    def execute(self, pc):
        self.pc = pc
        if pc not in self.code:
            raise sh4.Unmodeled(f'no instruction at {pc:#x}')
        mnem, ops = self.code[pc]
        return self.step((pc, mnem, ops))

    def read_words(self, addr, count):
        return [self.load(addr + 4 * i) for i in range(count)]

    def write_words(self, addr, words):
        for i, w in enumerate(words):
            self.store(addr + 4 * i, w)

    def read_floats(self, addr, count):
        return [bits_to_f32(w) for w in self.read_words(addr, count)]

    def write_floats(self, addr, vals):
        self.write_words(addr, [f32_to_bits(v) for v in vals])

    def read_bytes(self, addr, count):
        return bytes(self.memory.get(addr + i, 0) for i in range(count))

    def write_bytes(self, addr, data):
        for i, b in enumerate(data):
            self.memory[addr + i] = b

    def load_sized(self, address, size):
        if address % size:
            raise sh4.Unmodeled(f'unaligned {size}-byte load at {address:#x}')
        return int.from_bytes(
            bytes(self.memory.get(address + i, 0) for i in range(size)), 'little')

    def store_sized(self, address, word, size):
        if address % size:
            raise sh4.Unmodeled(f'unaligned {size}-byte store at {address:#x}')
        for i, byte in enumerate((word & ((1 << 8 * size) - 1)).to_bytes(size, 'little')):
            self.memory[address + i] = byte
            self.written.add(address + i)

    def move_sized(self, source, target, size):
        if target.startswith('@'):
            word = self.r[self.number(source)]
            self.store_sized(self.address(target, size), word, size)
            return
        loaded = self.load_sized(self.address(source, size), size)
        top = 1 << (8 * size - 1)
        self.r[self.number(target)] = (
            loaded - 2 * top if loaded & top else loaded) & 0xffffffff

    def do_mov_l(self, source, target):
        self.move_sized(source, target, 4)

    def do_mov_w(self, source, target):
        self.move_sized(source, target, 2)

    def do_mov_b(self, source, target):
        self.move_sized(source, target, 1)

    def do_movca_l(self, source, target):
        addr = self.r[self.number(target)]
        self.movca_addrs.append(addr)
        if self.forbid_p2_movca and 0xa0000000 <= addr < 0xc0000000:
            raise AssertionError(f'MOVCA.L executed on P2 uncached address {addr:#x}')
        super().do_movca_l(source, target)

    def do_sts(self, source, target):
        if source == 'pr':
            self.r[self.number(target)] = self.pr
        else:
            super().do_sts(source, target)

    def do_sts_l(self, source, target):
        self.store(self.address(target, 4),
                   {'pr': self.pr, 'fpul': self.fpul, 'macl': self.macl}[source])

    def do_lds_l(self, source, target):
        loaded = self.load(self.address(source, 4))
        if target == 'pr':
            self.pr = loaded
        elif target == 'fpul':
            self.fpul = loaded
        elif target == 'fpscr':
            self.fpscr = loaded
        else:
            raise sh4.Unmodeled(f'lds.l {source},{target}')

    def do_jsr(self, target):
        self.pr = (self.pc + 4) & 0xffffffff
        return ('slot', self.r[self.number(target)])

    def do_jmp(self, target):
        return ('slot', self.r[self.number(target)])

    def do_bsr(self, target):
        self.pr = (self.pc + 4) & 0xffffffff
        return ('slot', int(target, 16))

    def _arith(self, target, val):
        self.r[self.number(target)] = val & 0xffffffff

    def do_sub(self, source, target):
        self._arith(target, self.r[self.number(target)] - self.value(source))

    def do_not(self, source, target):
        self._arith(target, ~self.value(source))

    def do_addc(self, source, target):
        total = self.r[self.number(target)] + self.value(source) + self.t
        self._arith(target, total)
        self.t = (total >> 32) & 1

    def do_subc(self, source, target):
        total = self.r[self.number(target)] - self.value(source) - self.t
        self._arith(target, total)
        self.t = int(total < 0)

    def do_negc(self, source, target):
        total = -self.value(source) - self.t
        self._arith(target, total)
        self.t = int(total < 0)

    def do_extu_w(self, source, target):
        self._arith(target, self.value(source) & 0xffff)

    def do_exts_w(self, source, target):
        self._arith(target, ((self.value(source) & 0xffff) ^ 0x8000) - 0x8000)

    def do_exts_b(self, source, target):
        self._arith(target, ((self.value(source) & 0xff) ^ 0x80) - 0x80)

    def do_swap_b(self, source, target):
        v = self.value(source)
        self._arith(target, (v & 0xffff0000) | ((v & 0xff) << 8) | ((v >> 8) & 0xff))

    def do_swap_w(self, source, target):
        v = self.value(source)
        self._arith(target, ((v & 0xffff) << 16) | ((v >> 16) & 0xffff))

    def do_shll(self, target):
        n = self.number(target)
        self.t = self.r[n] >> 31
        self._arith(target, self.r[n] << 1)

    do_shal = do_shll

    def do_shlr(self, target):
        n = self.number(target)
        self.t = self.r[n] & 1
        self._arith(target, self.r[n] >> 1)

    def do_shar(self, target):
        n = self.number(target)
        self.t = self.r[n] & 1
        self._arith(target, signed32(self.r[n]) >> 1)

    def do_shad(self, source, target):
        count, n = self.r[self.number(source)], self.number(target)
        if count & sh4.SIGN:
            shift = 1 + (~count & 31)
            self._arith(target, signed32(self.r[n]) >> shift)
        else:
            self._arith(target, self.r[n] << (count & 31))

    def do_shll2(self, target):
        self._arith(target, self.r[self.number(target)] << 2)

    def do_shll8(self, target):
        self._arith(target, self.r[self.number(target)] << 8)

    def do_shll16(self, target):
        self._arith(target, self.r[self.number(target)] << 16)

    def do_shlr2(self, target):
        self._arith(target, self.r[self.number(target)] >> 2)

    def do_shlr8(self, target):
        self._arith(target, self.r[self.number(target)] >> 8)

    def do_shlr16(self, target):
        self._arith(target, self.r[self.number(target)] >> 16)

    def do_sett(self):
        self.t = 1

    def do_clrt(self):
        self.t = 0

    def do_tst(self, first, second):
        self.t = int((self.value(first) & self.r[self.number(second)]) == 0)

    def do_cmp_gt(self, first, second):
        self.t = int(signed32(self.r[self.number(second)]) > signed32(self.value(first)))

    def do_cmp_ge(self, first, second):
        self.t = int(signed32(self.r[self.number(second)]) >= signed32(self.value(first)))

    def do_cmp_hs(self, first, second):
        self.t = int(self.r[self.number(second)] >= self.value(first))

    def do_cmp_pl(self, target):
        self.t = int(signed32(self.r[self.number(target)]) > 0)

    def do_cmp_pz(self, target):
        self.t = int(signed32(self.r[self.number(target)]) >= 0)

    def do_fsqrt(self, target):
        n = self.number(target)
        self.front[n] = fsqrt_bits(self.front[n])

    def do_fabs(self, target):
        self.front[self.number(target)] &= ~sh4.SIGN

    def do_float(self, source, target):
        self.front[self.number(target)] = ffloat_bits(self.fpul)

    def do_ftrc(self, source, target):
        self.fpul = ftrc_bits(self.front[self.number(source)])

    def do_fcmp_gt(self, source, target):
        a = bits_to_f32(self.front[self.number(target)])
        b = bits_to_f32(self.front[self.number(source)])
        self.t = int(a > b)

    def do_fcmp_eq(self, source, target):
        a = bits_to_f32(self.front[self.number(target)])
        b = bits_to_f32(self.front[self.number(source)])
        self.t = int(a == b)


# Reference matrix math in Ninja row-major layout (m[row*4 + col]).
# XMTRX stores the transpose of the Ninja matrix (column c = Ninja row c).
def mat_identity():
    return [1.0, 0.0, 0.0, 0.0,
            0.0, 1.0, 0.0, 0.0,
            0.0, 0.0, 1.0, 0.0,
            0.0, 0.0, 0.0, 1.0]


def mat_mul_ninja(md, ms):
    """Ninja njMultiMatrix(md, ms): md = ms * md in Ninja row-major form,
    equivalently row_i(out) = sum_k ms[i,k] * md[k,j] (post-multiply XMTRX by ms^T)."""
    out = [0.0] * 16
    for r in range(4):
        for c in range(4):
            out[r * 4 + c] = sum(ms[r * 4 + k] * md[k * 4 + c] for k in range(4))
    return out


def mat_translate(m, x, y, z):
    t = mat_identity()
    t[12], t[13], t[14] = x, y, z
    return mat_mul_ninja(m, t)


def mat_scale(m, sx, sy, sz):
    s = mat_identity()
    s[0], s[5], s[10] = sx, sy, sz
    return mat_mul_ninja(m, s)


def mat_rot_x(m, ang):
    rad = (ang & 0xffff) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(rad), math.cos(rad)
    r = mat_identity()
    r[5], r[6] = c, s
    r[9], r[10] = -s, c
    return mat_mul_ninja(m, r)


def mat_rot_y(m, ang):
    rad = (ang & 0xffff) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(rad), math.cos(rad)
    r = mat_identity()
    r[0], r[2] = c, -s
    r[8], r[10] = s, c
    return mat_mul_ninja(m, r)


def mat_rot_z(m, ang):
    rad = (ang & 0xffff) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(rad), math.cos(rad)
    r = mat_identity()
    r[0], r[1] = c, s
    r[4], r[5] = -s, c
    return mat_mul_ninja(m, r)


def mat_rot_quat(m, w, x, y, z):
    r = [
        1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + w * z), 2.0 * (x * z - w * y), 0.0,
        2.0 * (x * y - w * z), 1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + w * x), 0.0,
        2.0 * (x * z + w * y), 2.0 * (y * z - w * x), 1.0 - 2.0 * (x * x + y * y), 0.0,
        0.0, 0.0, 0.0, 1.0,
    ]
    return mat_mul_ninja(m, r)


def mat_transform_point(m, p):
    x, y, z = p
    return (
        m[0] * x + m[4] * y + m[8] * z + m[12],
        m[1] * x + m[5] * y + m[9] * z + m[13],
        m[2] * x + m[6] * y + m[10] * z + m[14],
    )


def mat_transform_vector(m, v):
    x, y, z = v
    return (
        m[0] * x + m[4] * y + m[8] * z,
        m[1] * x + m[5] * y + m[9] * z,
        m[2] * x + m[6] * y + m[10] * z,
    )


def random_matrix(rng):
    return [rng.uniform(-3.0, 3.0) for _ in range(16)]


def symbols_of(nm_tool, elf_path):
    """Map C symbol names (leading underscore stripped) to linked addresses."""
    out = subprocess.run([str(nm_tool), '-n', str(elf_path)],
                         stdout=subprocess.PIPE, check=True, text=True).stdout
    result = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2].startswith('_'):
            result[parts[2][1:]] = int(parts[0], 16)
    return result


def build_console(workdir):
    ext = '.dylib' if sys.platform == 'darwin' else '.so'
    so = workdir / f'libconsole{ext}'
    cc = os.environ.get('CC', 'cc')
    subprocess.run(
        [cc, '-O2', '-std=c99', '-shared', '-fPIC',
         str(TESTS / 'kernels/console.c'), '-o', str(so)],
        check=True)
    return ConsoleFpu(ctypes.CDLL(str(so)))


class Sh4Harness:
    """Builds console.c on host and links SH-4 test ELFs against SH4ZAM."""

    def __init__(self, workdir):
        self.workdir = Path(workdir)
        self.gcc = f'{SH_PREFIX}gcc'
        self.ar = f'{SH_PREFIX}ar'
        self.nm = f'{SH_PREFIX}nm'
        self.objdump = f'{SH_PREFIX}objdump'
        self.fpu = build_console(self.workdir)
        self.sh4zam_a = self._build_sh4zam()

    def _build_sh4zam(self):
        objs = []
        for src in sorted((SH4ZAM / 'source/sh4').glob('*')):
            if src.suffix in ('.c', '.s'):
                objs.append(self.compile_unit(src, name=f'shz_{src.stem}_{src.suffix[1:]}'))
        archive = self.workdir / 'libsh4zam.a'
        subprocess.run([self.ar, 'rcs', str(archive), *objs], check=True)
        return archive

    def compile_unit(self, src, name):
        obj = self.workdir / f'{name}.o'
        # Keep individual entry points callable in the instruction tests.
        unit = src.relative_to(ROOT)
        flags = dc_gcc.switches(unit, self.workdir)
        flags = [flag for flag in flags if flag not in dc_gcc.LTO]
        subprocess.run([self.gcc, *flags, '-c', str(src), '-o', str(obj)],
                       cwd=ROOT, check=True)
        return obj

    def compile_c_text(self, text, name):
        src = self.workdir / f'{name}.c'
        obj = src.with_suffix('.o')
        src.write_text(text)
        flags = dc_gcc.switches(Path('sdk/ninja') / src.name, self.workdir)
        subprocess.run([self.gcc, *flags, '-Isrc', '-Iengine/dc', '-I' + str(dc_gcc.SHINE / 'src/pvr'),
                        '-c', str(src), '-o', str(obj)],
                       cwd=ROOT, check=True)
        return obj

    def assemble_shine(self, source):
        translator = self.workdir / 'shckit'
        if not translator.exists():
            subprocess.run(['cc', '-std=c99', 'tools/shckit/main.c', 'tools/shckit/shckit.c',
                            '-o', translator], cwd=ROOT, check=True)
        flags = dc_gcc.switches(source, self.workdir)
        flags = [f for f in flags if not f.startswith('-DSHINE_SCENERY=')]
        flags.append('-DSHINE_SCENERY=1')
        asm = inline.split(ROOT / source, self.workdir / source.stem, translator,
                           gcc=self.gcc, flags=flags)
        obj = asm.with_suffix('.o')
        subprocess.run([self.gcc, *flags, '-c', asm, '-o', obj], cwd=ROOT, check=True)
        return obj

    def link(self, objs, name, *, entry='njUnitMatrix'):
        ld = self.workdir / f'{name}.ld'
        ld.write_text(
            'SECTIONS {\n'
            '  . = 0x0c800000;\n'
            '  .text : { *(.text .text.*) }\n'
            '  .rodata : ALIGN(8) { *(.rodata .rodata.*) }\n'
            '  .data : ALIGN(8) { *(.data .data.*) }\n'
            '  .bss : ALIGN(8) { *(.bss .bss.* COMMON) }\n'
            '}\n'
        )
        elf = self.workdir / f'{name}.elf'
        subprocess.run(
            [self.gcc, *dc_gcc.TARGET, '-nostdlib', '-T', str(ld),
             '-Wl,--no-warn-rwx-segments,-e,_' + entry,
             *(str(o) for o in objs), str(self.sh4zam_a), '-lgcc',
             '-o', str(elf)],
            cwd=ROOT, check=True)
        return elf, symbols_of(self.nm, elf)


class ConsoleModelHostTest(unittest.TestCase):
    """Host-side sanity checks that always run even without sh-elf-gcc."""

    def test_return_delay_slot_preserves_call_state(self):
        for slot, register in [(('frchg', []), 'FPSCR.FR'),
                               (('lds.l', ['@r1+', 'pr']), 'PR')]:
            machine = ExtendedMachine(None)
            machine.code = {0: ('rts', []), 2: slot}
            with self.assertRaisesRegex(AssertionError, register):
                machine.run(0)

    def test_console_fpu_models_basic_ops(self):
        with tempfile.TemporaryDirectory() as tmp:
            fpu = build_console(Path(tmp))
            # Real SH-4 FSCA(0) yields sin=0, cos=0x3f7fffff (1.0 - 1 ULP); FSCA(0x4000) ~= (1, 0)
            s0, c0 = fpu.fsca(0)
            self.assertEqual((s0, c0), (0, 0x3f7fffff))
            s1, c1 = fpu.fsca(0x4000)
            self.assertAlmostEqual(bits_to_f32(s1), 1.0, places=5)
            self.assertAlmostEqual(bits_to_f32(c1), 0.0, places=5)
            # FSRRA(4.0) ~= 0.5
            r = bits_to_f32(fpu.fsrra(f32_to_bits(4.0)))
            self.assertAlmostEqual(r, 0.5, places=4)
            # FIPR((1,2,3,0), (4,5,6,0)) = 32
            a = [f32_to_bits(x) for x in (1.0, 2.0, 3.0, 0.0)]
            b = [f32_to_bits(x) for x in (4.0, 5.0, 6.0, 0.0)]
            self.assertEqual(bits_to_f32(fpu.fipr(a, b)), 32.0)


@unittest.skipUnless(SH_PREFIX, 'sh-elf-gcc toolchain not available')
class Sh4ZamVerification(unittest.TestCase):
    """Compile and execute JSR's SH4ZAM units on the SH-4 ISA model."""

    @classmethod
    def setUpClass(cls):
        cls._tmp = tempfile.TemporaryDirectory()
        cls.harness = Sh4Harness(cls._tmp.name)

    @classmethod
    def tearDownClass(cls):
        cls._tmp.cleanup()

    def assertFloatsClose(self, actual, expected, *, rel=1e-4, abs_tol=2e-4, msg=''):
        self.assertEqual(len(actual), len(expected), msg)
        for i, (a, e) in enumerate(zip(actual, expected)):
            tol = max(abs_tol, rel * max(abs(a), abs(e)))
            self.assertLessEqual(
                abs(a - e), tol,
                f'{msg} index {i}: actual={a!r} expected={e!r} diff={abs(a - e):.3e} > {tol:.3e}')

    def test_zam_header_rejects_m4_single_double_mode(self):
        src = Path(self._tmp.name) / 'bad_fpu.c'
        src.write_text('#include <zam.h>\nint x = 1;\n')
        res = subprocess.run(
            [self.harness.gcc, '-ml', '-m4-single', '-std=gnu17',
             '-ffreestanding', '-DDREAMCAST', '-DNONMATCHING',
             '-isystem', str(SH4ZAM / 'include'), '-Isdk/include',
             '-c', str(src), '-o', str(Path(self._tmp.name) / 'bad_fpu.o')],
            cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.assertNotEqual(res.returncode, 0)
        self.assertIn('-m4-single-only', res.stderr)

    def test_hot_ninja_calls_inline(self):
        ninja_probe = '''\
#include <ninja.h>
#include "ninja/njcnkmotion.h"

Float probe_ninja(NJS_MATRIX *m, NJS_POINT3 *p, NJS_VECTOR *v1, NJS_VECTOR *v2,
                  Angle *ang, NJS_QUATERNION *q, Float x)
{
    Float acc = 0.0F;
    njPushMatrixEx();
    njUnitMatrix(0);
    njGetMatrix(m);
    njSetMatrix(0, m);
    njMultiMatrix(0, m);
    njTranslate(0, x, 1.0F, 2.0F);
    njScale(0, 2.0F, 3.0F, 4.0F);
    njRotateX(0, 0x1000);
    njRotateY(0, 0x2000);
    njRotateZ(0, 0x3000);
    njRotateXYZ(0, 0x1000, 0x2000, 0x3000);
    njRotateZXY(0, 0x1000, 0x2000, 0x3000);
    njUnitRotPortion(0);
    njUnitTransPortion(0);
    njTranslateEx(v1);
    njScaleEx(v1);
    njRotateEx(ang, 0);
    njRotateEx(ang, 1);
    njQuaternionEx(q);
    njCalcPoint(0, p, p);
    njCalcVector(0, v1, v2);
    acc += njInnerProduct(v1, v2);
    njOuterProduct(v1, v2, v2);
    acc += njScalor(v1);
    acc += njScalor2(v1);
    njAddVector(v1, v2);
    njSubVector(v1, v2);
    acc += njUnitVector(v1);
    acc += njDistanceP2P(p, v2);
    acc += njSqrt(x);
    acc += njInvertSqrt(x);
    acc += njRoundOff(x);
    acc += njSin(0x1234) + njCos(0x1234) + njTan(0x1234);
    njPopMatrixEx();
    return acc;
}
'''
        game_probe = '''\
#include "draw/matrix.h"
#include "motion/motion.h"
#include "collision/motion.h"

void probe_game(NinjaMatrix *m, Vec3 *v, Angles *a, Quaternion *q)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njGetMatrix(m);
    njSetMatrix(0, m);
    njMultiMatrix(0, m);
    njTranslate(0, 1.0F, 2.0F, 3.0F);
    njScale(0, 2.0F, 2.0F, 2.0F);
    njRotateX(0, 0x1000);
    njRotateY(0, 0x2000);
    njRotateZ(0, 0x3000);
    njRotateXYZ(0, 0x1000, 0x2000, 0x3000);
    njRotateZXY(0, 0x1000, 0x2000, 0x3000);
    njUnitRotPortion(0);
    njUnitTransPortion(0);
    njTranslateEx(v);
    njScaleEx(v);
    njRotateEx(a, 0);
    njQuaternionEx(q);
    njCalcPoint(0, v, v);
    njCalcVector(0, v, v);
    njPopMatrixEx();
}
'''
        for label, code in (('probe_ninja', ninja_probe), ('probe_game', game_probe)):
            obj = self.harness.compile_c_text(code, label)
            nm_out = subprocess.run([self.harness.nm, '-u', str(obj)],
                                    stdout=subprocess.PIPE, check=True, text=True).stdout
            undefs = {line.split()[-1] for line in nm_out.splitlines() if line.strip()}
            forbidden = {s for s in undefs if s.startswith('_nj')}
            self.assertEqual(forbidden, set(),
                             f'{label} still has non-inlined Ninja calls: {sorted(forbidden)}')

    def test_matrix_stack_xmtrx_and_alignment_safety(self):
        globals_c = '''\
#include <ninja.h>
NJS_MATRIX *_nj_current_matrix_ptr_;
NJS_MATRIX *_nj_base_matrix_ptr_;
Int _nj_stack_size_;
Int _nj_max_stack_size_;
Int _nj_matrix_flag_;
NJS_MATRIX _nj_unit_matrix_ = {
    1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
};
'''
        units = [
            'engine/dc/xmtrx.c',
            'sdk/ninja/njPushMatrixEx.c', 'sdk/ninja/njPopMatrixEx.c',
            'sdk/ninja/njPushMatrix.c', 'sdk/ninja/njPopMatrix.c',
            'sdk/ninja/njUnitMatrix.c', 'sdk/ninja/njGetMatrix.c',
            'sdk/ninja/njSetMatrix.c', 'sdk/ninja/njMultiMatrix.c',
            'sdk/ninja/njTranslate.c', 'sdk/ninja/njScale.c',
            'sdk/ninja/njRotateX.c', 'sdk/ninja/njRotateY.c',
            'sdk/ninja/njRotateZ.c', 'sdk/ninja/njRotateXYZ.c',
            'sdk/ninja/njRotateZXY.c', 'sdk/ninja/njUnitRotPortion.c',
            'sdk/ninja/njUnitTransPortion.c', 'sdk/ninja/njQuaternionEx.c',
        ]
        objs = [self.harness.compile_c_text(globals_c, 'mat_globals')]
        objs += [self.harness.compile_unit(ROOT / u, name='m_' + Path(u).stem) for u in units]
        elf, syms = self.harness.link(objs, 'matrix_suite', entry='njUnitMatrix')

        m = ExtendedMachine(self.harness.fpu)
        m.load_elf(self.harness.objdump, elf)

        # SH4ZAM can leave the result in the other bank after a multiply or
        # a fused rotation. Saved FR values and the logical XMTRX still matter.
        m.bank_swaps = {syms[name] for name in
                        ('njMultiMatrix', 'njRotateXYZ', 'njRotateZXY', 'njQuaternionEx')}
        rng = random.Random(20261214)

        def setup_stack(base_addr, max_depth=8):
            m.store(syms['_nj_base_matrix_ptr_'], base_addr)
            m.store(syms['_nj_current_matrix_ptr_'], base_addr)
            m.store(syms['_nj_stack_size_'], 1)
            m.store(syms['_nj_max_stack_size_'], max_depth)

        # A push can claim cache lines only inside its 64-byte slot.
        stack_base = 0x8c020000
        setup_stack(stack_base, max_depth=3)
        guard_lo = stack_base - 64
        m.write_bytes(guard_lo, bytes([0x5a] * (64 + 64 * 4 + 64)))
        orig = random_matrix(rng)
        orig_bits = [f32_to_bits(v) for v in orig]
        m.xmtrx[:] = orig_bits

        # njPushMatrixEx saves XMTRX to slot 0 (base_addr) and increments stack_size (1 -> 2).
        ret = m.run(syms['njPushMatrixEx'])
        self.assertEqual(ret, 1)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 2)
        self.assertEqual(m.load(syms['_nj_current_matrix_ptr_']), stack_base + 64)
        self.assertEqual(m.xmtrx, orig_bits, 'njPushMatrixEx modified XMTRX')
        self.assertEqual(m.read_bytes(guard_lo, 64), bytes([0x5a] * 64))
        self.assertEqual(m.read_bytes(stack_base + 64, 64), bytes([0x5a] * 64))
        self.assertEqual(m.read_words(stack_base, 16), orig_bits)
        self.assertTrue(len(m.movca_addrs) > 0, 'expected MOVCA.L on 32-byte P1 stack')
        for a in m.movca_addrs:
            self.assertTrue(stack_base <= a < stack_base + 64,
                            f'MOVCA.L out of bounds: {a:#x}')

        # Push up to max_depth (2 -> 3), then verify overflow returns 0.
        self.assertEqual(m.run(syms['njPushMatrixEx']), 1)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 3)
        self.assertEqual(m.run(syms['njPushMatrixEx']), 0)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 3)

        # Pop twice back to depth 1 and verify XMTRX restored bit-for-bit.
        m.xmtrx[:] = [f32_to_bits(99.0)] * 16
        self.assertEqual(m.run(syms['njPopMatrixEx']), 1)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 2)
        self.assertEqual(m.run(syms['njPopMatrixEx']), 1)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 1)
        self.assertEqual(m.xmtrx, orig_bits)

        # Underflow from depth 1 returns 0 and leaves stack_size == 1.
        self.assertEqual(m.run(syms['njPopMatrixEx']), 0)
        self.assertEqual(m.load(syms['_nj_stack_size_']), 1)

        # njPushMatrix(m != NULL) pushes XMTRX and loads m (both 8-byte & 4-byte aligned m).
        for mat_addr in (0x8c030000, 0x8c030004):
            setup_stack(stack_base, max_depth=4)
            loaded = random_matrix(rng)
            loaded_bits = [f32_to_bits(v) for v in loaded]
            m.write_words(mat_addr, loaded_bits)
            m.xmtrx[:] = orig_bits
            self.assertEqual(m.run(syms['njPushMatrix'], [mat_addr]), 1)
            self.assertEqual(m.xmtrx, loaded_bits)
            self.assertEqual(m.read_words(stack_base, 16), orig_bits)
            self.assertEqual(m.run(syms['njPopMatrix'], [1]), 1)
            self.assertEqual(m.xmtrx, orig_bits)

        # Operations on aligned and packed matrices must leave XMTRX intact.
        sentinel_xmtrx = [f32_to_bits(rng.uniform(-5.0, 5.0)) for _ in range(16)]
        for base in (0x0c040000, 0x0c040004):
            addr_a = base
            addr_b = base + 64
            tag = f'addr={base:#x}'

            # njUnitMatrix(m)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, random_matrix(rng))
            m.run(syms['njUnitMatrix'], [addr_a])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njUnitMatrix clobbered XMTRX ({tag})')
            self.assertEqual(m.read_floats(addr_a, 16), mat_identity(), tag)

            # njSetMatrix(md, ms)
            src = random_matrix(rng)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_b, src)
            m.run(syms['njSetMatrix'], [addr_a, addr_b])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njSetMatrix clobbered XMTRX ({tag})')
            self.assertEqual(m.read_words(addr_a, 16), [f32_to_bits(v) for v in src], tag)

            # Multiply separate and aliased matrices.
            md_val = random_matrix(rng)
            ms_val = random_matrix(rng)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.write_floats(addr_b, ms_val)
            m.run(syms['njMultiMatrix'], [addr_a, addr_b])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njMultiMatrix clobbered XMTRX ({tag})')
            self.assertFloatsClose(m.read_floats(addr_a, 16), mat_mul_ninja(md_val, ms_val),
                                   msg=f'njMultiMatrix separate ({tag})')

            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.run(syms['njMultiMatrix'], [addr_a, addr_a])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njMultiMatrix alias clobbered XMTRX ({tag})')
            self.assertFloatsClose(m.read_floats(addr_a, 16), mat_mul_ninja(md_val, md_val),
                                   msg=f'njMultiMatrix alias ({tag})')

            # njTranslate(m, x, y, z)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.run(syms['njTranslate'], [addr_a], [f32_to_bits(1.5), f32_to_bits(-2.25), f32_to_bits(3.75)])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njTranslate clobbered XMTRX ({tag})')
            self.assertFloatsClose(m.read_floats(addr_a, 16), mat_translate(md_val, 1.5, -2.25, 3.75),
                                   msg=f'njTranslate ({tag})')

            # njScale(m, sx, sy, sz)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.run(syms['njScale'], [addr_a], [f32_to_bits(2.0), f32_to_bits(-0.5), f32_to_bits(3.0)])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njScale clobbered XMTRX ({tag})')
            self.assertFloatsClose(m.read_floats(addr_a, 16), mat_scale(md_val, 2.0, -0.5, 3.0),
                                   msg=f'njScale ({tag})')

            # njRotateX/Y/Z(m, ang)
            for fname, ref_fn, ang in (
                ('njRotateX', mat_rot_x, 0x1234),
                ('njRotateY', mat_rot_y, 0x5678),
                ('njRotateZ', mat_rot_z, 0x9abc),
            ):
                m.xmtrx[:] = sentinel_xmtrx
                m.write_floats(addr_a, md_val)
                m.run(syms[fname], [addr_a, ang])
                self.assertEqual(m.xmtrx, sentinel_xmtrx, f'{fname} clobbered XMTRX ({tag})')
                self.assertFloatsClose(m.read_floats(addr_a, 16), ref_fn(md_val, ang),
                                       msg=f'{fname} ({tag})')

            # Exercise each combination of active rotation axes.
            angle_combos = (
                (0, 0, 0),
                (0x1800, 0, 0),
                (0, 0x2400, 0),
                (0, 0, 0x3100),
                (0x1111, 0x2222, 0),
                (0x1111, 0, 0x3333),
                (0, 0x2222, 0x3333),
                (0x1357, 0x2468, 0xabcd),
            )
            for ax, ay, az in angle_combos:
                ref_xyz = mat_rot_x(mat_rot_y(mat_rot_z(md_val, az), ay), ax)
                m.xmtrx[:] = sentinel_xmtrx
                m.write_floats(addr_a, md_val)
                m.run(syms['njRotateXYZ'], [addr_a, ax, ay, az])
                self.assertEqual(m.xmtrx, sentinel_xmtrx,
                                 f'njRotateXYZ({ax:#x},{ay:#x},{az:#x}) clobbered XMTRX ({tag})')
                self.assertFloatsClose(m.read_floats(addr_a, 16), ref_xyz, rel=5e-4, abs_tol=1e-3,
                                       msg=f'njRotateXYZ mem ({ax:#x},{ay:#x},{az:#x}) {tag}')

                ref_zxy = mat_rot_z(mat_rot_x(mat_rot_y(md_val, ay), ax), az)
                m.xmtrx[:] = sentinel_xmtrx
                m.write_floats(addr_a, md_val)
                m.run(syms['njRotateZXY'], [addr_a, ax, ay, az])
                self.assertEqual(m.xmtrx, sentinel_xmtrx,
                                 f'njRotateZXY({ax:#x},{ay:#x},{az:#x}) clobbered XMTRX ({tag})')
                self.assertFloatsClose(m.read_floats(addr_a, 16), ref_zxy, rel=5e-4, abs_tol=1e-3,
                                       msg=f'njRotateZXY mem ({ax:#x},{ay:#x},{az:#x}) {tag}')

            # Preserve the fourth column and translation row.
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.run(syms['njUnitRotPortion'], [addr_a])
            self.assertEqual(m.xmtrx, sentinel_xmtrx)
            expected = list(md_val)
            expected[0:3] = [1.0, 0.0, 0.0]
            expected[4:7] = [0.0, 1.0, 0.0]
            expected[8:11] = [0.0, 0.0, 1.0]
            self.assertEqual(m.read_words(addr_a, 16), [f32_to_bits(v) for v in expected])

            # njUnitTransPortion(m)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(addr_a, md_val)
            m.run(syms['njUnitTransPortion'], [addr_a])
            self.assertEqual(m.xmtrx, sentinel_xmtrx)
            expected = list(md_val)
            expected[12:16] = [0.0, 0.0, 0.0, 1.0]
            self.assertEqual(m.read_words(addr_a, 16), [f32_to_bits(v) for v in expected])

        # Rotate the current matrix.
        base_m = random_matrix(rng)
        for ax, ay, az in ((0x1357, 0x2468, 0xabcd), (0, 0x4000, 0), (0x8000, 0, 0x2000)):
            m.xmtrx[:] = [f32_to_bits(v) for v in base_m]
            m.run(syms['njRotateXYZ'], [0, ax, ay, az])
            self.assertFloatsClose([bits_to_f32(w) for w in m.xmtrx],
                                   mat_rot_x(mat_rot_y(mat_rot_z(base_m, az), ay), ax),
                                   rel=5e-4, abs_tol=1e-3, msg='njRotateXYZ XMTRX')
            m.xmtrx[:] = [f32_to_bits(v) for v in base_m]
            m.run(syms['njRotateZXY'], [0, ax, ay, az])
            self.assertFloatsClose([bits_to_f32(w) for w in m.xmtrx],
                                   mat_rot_z(mat_rot_x(mat_rot_y(base_m, ay), ax), az),
                                   rel=5e-4, abs_tol=1e-3, msg='njRotateZXY XMTRX')

        # njQuaternionEx
        qw, qx, qy, qz = 0.5, 0.5, -0.5, 0.5
        m.xmtrx[:] = [f32_to_bits(v) for v in base_m]
        m.write_floats(0x0c040100, [qw, qx, qy, qz])
        m.run(syms['njQuaternionEx'], [0x0c040100])
        self.assertFloatsClose([bits_to_f32(w) for w in m.xmtrx],
                               mat_rot_quat(base_m, qw, qx, qy, qz),
                               rel=5e-4, abs_tol=1e-3, msg='njQuaternionEx')

    def test_toon_cache_lines(self):
        """The first word of each projected vertex doubles as the lighting test."""
        h = self.harness
        obj = h.assemble_shine(Path('src/motion/chunk_vertices.src'))
        m = ExtendedMachine(h.fpu)
        m.load_elf(h.objdump, obj)
        entry = symbols_of(h.nm, obj)['transform_lit_chunk_vertices']
        args, src, dst = 0x0c100000, 0x0c200000, 0x0c300000
        identity = list(map(f32_to_bits, mat_identity()))
        m.xmtrx[:] = identity
        # Make the normal's Y the light response. Alternate both tests
        # independently, including equality at the near plane and at zero.
        points = [(2., 1.), (1., -1.), (0.5, 1.), (4., 0.), (-2., 0.), (8., -1.)]
        m.write_floats(args, [0., 1., 0., 1., 0.])
        m.write_words(args + 20, [len(points), src, dst, dst])
        m.write_floats(args + 36, [256., 128., 320., 240.])
        for i, (depth, light) in enumerate(points):
            m.write_floats(src + 24 * i, [1., -1., depth, 0., light, 0.])
        self.assertEqual(m.run(entry, [args]), 3)
        self.assertEqual(m.xmtrx, identity)
        self.assertEqual(m.movca_addrs, [dst + 32 * i for i in range(len(points))])
        for i, (depth, light) in enumerate(points):
            line = dst + 32 * i
            self.assertEqual(m.load(line), int(light > 0))
            self.assertEqual(m.read_floats(line + 4, 7),
                             [320 + 256 / depth, 240 - 128 / depth, 1 / depth,
                              light, 1., -1., depth])

    def test_stage_projection_pairs(self):
        """The pair loop owns whole cache lines. The caller handles the odd point."""
        h = self.harness
        obj = h.compile_c_text("""
#include "world_stream.h"
void project(const ShineWorldPos *in, ShineScreenPos *out, unsigned count,
             float cx, float cy)
{
    world_project_pairs(in, out, count, cx, cy);
}
""", 'world_pairs')
        elf, syms = h.link([obj], 'pairs', entry='project')
        m = ExtendedMachine(h.fpu)
        m.load_elf(h.objdump, elf)
        m.xmtrx[:] = list(map(f32_to_bits, mat_identity()))
        src, dst = 0x0c100000, 0x0c200000
        points = [(i - 52., 7. - i, float(1 << (i % 5))) for i in range(128)]
        for i, point in enumerate(points):
            m.write_floats(src + 12 * i, point)
        for n in (0, 1, 2, 3, 6, 31, 127, 128):
            end = dst + 32 * (n // 2)
            m.write_words(end, [0xdeadbeef] * 8)
            m.run(syms['project'], [src, dst, n], [f32_to_bits(320.), f32_to_bits(240.)])
            self.assertEqual(m.movca_addrs, list(range(dst, end, 32)))
            self.assertEqual(m.read_words(end, 8), [0xdeadbeef] * 8)
            for i, (x, y, z) in enumerate(points[:n & ~1]):
                self.assertFloatsClose(m.read_floats(dst + 16 * i, 4),
                                       [320 + x / z, 240 + y / z, 1 / z, z])

    def check_stage_packets(self, indexed):
        """Compare both direct paths and the projected path at each SQ flush."""
        h = self.harness
        obj = h.compile_c_text("""
#include "world_stream.h"
uint32_t *screen(uint32_t *sq, const ShineScreenPos *points, const void *src,
                 unsigned count, const uint32_t *palette)
{
    return world_screen_span(sq, points, src, count, palette);
}

uint32_t *direct(uint32_t *sq, const ShineWorldPos *points, const void *src,
                 unsigned count, const uint32_t *palette, int linear,
                 float cx, float cy)
{
    return world_direct_span(sq, points, src, count, palette, cx, cy, linear);
}
""", 'world_spans')
        elf, syms = h.link([obj], 'spans', entry='screen')
        src, points, lut, dst = 0x0c10001c, 0x0c200000, 0x0c300000, 0xe0000000

        class VertexQueue(ExtendedMachine):
            def do_pref(self, target):
                addr = self.r[self.number(target)]
                if addr < dst:
                    return super().do_pref(target)
                # Word 7 is unused. UV16 also leaves word 5 unspecified.
                words = (0, 1, 2, 3, 4, 6) if indexed else range(7)
                packet = []
                for w in words:
                    offset = addr + 4 * w
                    if not self.written.issuperset(range(offset, offset + 4)):
                        raise AssertionError(f'unwritten word at {offset:#x}')
                    packet.append(self.load(offset))
                if addr != dst + 32 * len(self.packets):
                    raise AssertionError(f'out-of-order packet at {addr:#x}')
                self.packets.append(packet)

        m = VertexQueue(h.fpu)
        m.load_elf(h.objdump, elf)
        m.xmtrx[:] = list(map(f32_to_bits, mat_identity()))
        palette = [0xff123456 ^ (i * 0x10101) for i in range(256)]
        m.write_words(lut, palette)
        center = [f32_to_bits(320.), f32_to_bits(240.)]
        for path in ('screen', 'direct', 'linear'):
            for count in (0, 3, 4, 7, 30, 79, 128):
                expected = []
                corners = []
                for i in range(count):
                    j = i if path == 'linear' else (127 - 17 * i) % 128
                    x, y, z = j - 64., 32. - j, float(1 << (j % 4))
                    inv = bits_to_f32(h.fpu.fsrra(f32_to_bits(z * z)))
                    screen = [320 + inv * x, 240 + inv * y, inv]
                    if path == 'screen':
                        m.write_floats(points + j * 16, [*screen, z])
                    else:
                        m.write_floats(points + j * 12, [x, y, z])
                    flags = 0x2000 | (0x1000 if i == count - 1 or i == 2 and count >= 6 else 0)
                    color = (i * 11) % 256
                    uv = [0x3f003f00 + i] if indexed else [f32_to_bits(i / 128), f32_to_bits(-i / 64)]
                    if indexed:
                        corners.extend([j * 16 | flags | color << 16, *uv])
                    else:
                        corners.extend([j * 16 | flags << 16, *uv, palette[color]])
                    cmd = 0xe0000000 | ((flags & 0x1000) << 16)
                    expected.append([cmd, *map(f32_to_bits, screen), *uv, palette[color]])
                m.write_words(src, corners)
                m.packets = []
                args = [dst, points, src, count]
                entry = syms['screen' if path == 'screen' else 'direct']
                end = m.run(entry, args, center, [lut if indexed else 0, path == 'linear'])
                self.assertEqual(end, dst + 32 * count)
                self.assertEqual(m.packets, expected, (path, count))

    def test_stage_palette_packets(self):
        self.check_stage_packets(True)

    def test_stage_float_uv_packets(self):
        self.check_stage_packets(False)

    def test_direction_and_interpolation(self):
        obj = self.harness.compile_unit(ROOT / 'engine/dc/math.c', 'motion_math')
        elf, syms = self.harness.link([obj], 'motion_math', entry='angles_to_vector')
        m = ExtendedMachine(self.harness.fpu)
        m.load_elf(self.harness.objdump, elf)
        a, b, out = 0x0c030000, 0x0c040000, 0x0c050000
        m.xmtrx[:] = [f32_to_bits(v) for v in mat_identity()]
        saved = m.xmtrx[:]
        for pitch, yaw in ((0, 0), (0, 0x4000), (0x2000, -0x2000), (-0x4000, 0)):
            m.write_words(a, [pitch, yaw, 0x1234])
            m.run(syms['angles_to_vector'], [a, out])
            p, y = pitch * math.pi / 32768, yaw * math.pi / 32768
            self.assertFloatsClose(m.read_floats(out, 3),
                                   [math.sin(y) * math.cos(p), math.sin(p), math.cos(y) * math.cos(p)])
            self.assertEqual(m.xmtrx, saved)

        m.write_floats(a, [1, 0, 0])
        for vector, expected in (([0, 0, 0], 0), ([0, 1, 0], 0x4000), ([-1, 0, 0], 0x8000)):
            m.write_floats(b, vector)
            angle = signed32(m.run(syms['angle_between_vectors'], [a, b]))
            self.assertLessEqual(abs(angle - expected), 1)

        m.write_floats(b, [0, 1, 0])
        m.run(syms['interpolate_vector'], [a, a, b], [f32_to_bits(.25)])
        self.assertEqual(m.read_floats(a, 3), [.75, .25, 0])
        m.write_bytes(a, struct.pack('<hhh', 32760, 10, 0))
        m.write_bytes(b, struct.pack('<hhh', -32760, 7, -32768))
        m.run(syms['interpolate_short_angles'], [out, a, b], [f32_to_bits(.5)])
        self.assertEqual(list(map(signed32, m.read_words(out, 3))), [32768, 9, -16384])

    def test_transforms_batch_kernels_and_game_xmtrx(self):
        globals_c = '''\
#include <ninja.h>
NJS_SCREEN _nj_screen_;
Float _nj_scr_aspect_x_, _nj_scr_aspect_y_;
NJS_MATRIX *_nj_current_matrix_ptr_;
NJS_MATRIX *_nj_base_matrix_ptr_;
Int _nj_stack_size_;
Int _nj_max_stack_size_;
Int _nj_matrix_flag_;
NJS_MATRIX _nj_unit_matrix_ = {
    1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
};
'''
        units = [
            'engine/dc/xmtrx.c',
            'sdk/ninja/njProjectScreen.c',
            'sdk/ninja/njCalcPoint.c',
            'sdk/ninja/njCalcPoints.c',
            'sdk/ninja/njCalcVector.c',
            'sdk/ninja/njCalcVectors.c',
        ]
        objs = [self.harness.compile_c_text(globals_c, 'xform_globals')]
        objs += [self.harness.compile_unit(ROOT / u, name='x_' + Path(u).stem) for u in units]
        elf, syms = self.harness.link(objs, 'xform_suite', entry='njCalcPoints')

        m = ExtendedMachine(self.harness.fpu)
        m.load_elf(self.harness.objdump, elf)
        rng = random.Random(991122)

        mat = random_matrix(rng)
        mat_bits = [f32_to_bits(v) for v in mat]
        sentinel_xmtrx = [f32_to_bits(rng.uniform(-4.0, 4.0)) for _ in range(16)]

        # Multiplying dist by 1/z first would overflow even though both
        # projected coordinates fit on screen.
        m.xmtrx[:] = [f32_to_bits(x) for x in mat_identity()]
        m.write_floats(syms['_nj_screen_'], [512, 640, 480, 320, 240])
        m.write_floats(syms['_nj_scr_aspect_x_'], [1])
        m.write_floats(syms['_nj_scr_aspect_y_'], [1])
        m.write_floats(0x0c050000, [-2**-122, 2**-123, 2**-120])
        m.run(syms['njProjectScreen'], [0, 0x0c050000, 0x0c051000])
        self.assertEqual(m.read_floats(0x0c051000, 2), [192, 304])

        # Packed batches with separate or coincident buffers.
        for count in (0, 1, 2, 3, 4, 7, 8, 9):
            pts = [(rng.uniform(-10.0, 10.0), rng.uniform(-10.0, 10.0), rng.uniform(-10.0, 10.0))
                   for _ in range(count)]
            flat = [c for p in pts for c in p]
            exp_pts = [c for p in pts for c in mat_transform_point(mat, p)]
            exp_vecs = [c for v in pts for c in mat_transform_vector(mat, v)]

            for src_addr, dst_addr in ((0x0c050000, 0x0c051000), (0x0c050000, 0x0c050000)):
                # njCalcPoints(NULL, ...)
                m.xmtrx[:] = mat_bits
                m.write_floats(src_addr, flat)
                m.run(syms['njCalcPoints'], [0, src_addr, dst_addr, count])
                self.assertEqual(m.xmtrx, mat_bits)
                self.assertFloatsClose(m.read_floats(dst_addr, count * 3), exp_pts,
                                       rel=2e-4, abs_tol=5e-4,
                                       msg=f'njCalcPoints NULL count={count}')

                # transform_points (engine/dc/xmtrx.c)
                m.xmtrx[:] = mat_bits
                m.write_floats(src_addr, flat)
                m.run(syms['transform_points'], [src_addr, dst_addr, count])
                self.assertEqual(m.xmtrx, mat_bits)
                self.assertFloatsClose(m.read_floats(dst_addr, count * 3), exp_pts,
                                       rel=2e-4, abs_tol=5e-4,
                                       msg=f'transform_points count={count}')

                # njCalcVectors(NULL, ...) with _nj_matrix_flag_ = 0
                m.store(syms['_nj_matrix_flag_'], 0)
                m.xmtrx[:] = mat_bits
                m.write_floats(src_addr, flat)
                m.run(syms['njCalcVectors'], [0, src_addr, dst_addr, count])
                self.assertEqual(m.xmtrx, mat_bits)
                self.assertFloatsClose(m.read_floats(dst_addr, count * 3), exp_vecs,
                                       rel=2e-4, abs_tol=5e-4,
                                       msg=f'njCalcVectors NULL count={count}')

                # transform_vectors (engine/dc/xmtrx.c)
                m.xmtrx[:] = mat_bits
                m.write_floats(src_addr, flat)
                m.run(syms['transform_vectors'], [src_addr, dst_addr, count])
                self.assertEqual(m.xmtrx, mat_bits)
                self.assertFloatsClose(m.read_floats(dst_addr, count * 3), exp_vecs,
                                       rel=2e-4, abs_tol=5e-4,
                                       msg=f'transform_vectors count={count}')

        # Exercise both aligned and packed matrices.
        for mat_addr in (0x0c060000, 0x0c060004):
            pts = [(1.5, -2.5, 3.0), (0.0, 0.0, 0.0), (-4.0, 0.5, 2.25)]
            flat = [c for p in pts for c in p]
            exp_pts = [c for p in pts for c in mat_transform_point(mat, p)]
            exp_vecs = [c for v in pts for c in mat_transform_vector(mat, v)]

            # Points
            m.write_words(mat_addr, mat_bits)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(0x0c061000, flat)
            m.run(syms['njCalcPoints'], [mat_addr, 0x0c061000, 0x0c061000, len(pts)])
            self.assertEqual(m.xmtrx, sentinel_xmtrx, f'njCalcPoints(m) clobbered XMTRX')
            self.assertFloatsClose(m.read_floats(0x0c061000, len(flat)), exp_pts,
                                   rel=2e-4, abs_tol=5e-4)

            # Single point aliased
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(0x0c061000, list(pts[0]))
            m.run(syms['njCalcPoint'], [mat_addr, 0x0c061000, 0x0c061000])
            self.assertEqual(m.xmtrx, sentinel_xmtrx)
            self.assertFloatsClose(m.read_floats(0x0c061000, 3), exp_pts[:3],
                                   rel=2e-4, abs_tol=5e-4)

            # Directions must ignore the translation row, even when it contains NaNs.
            poisoned = list(mat_bits)
            poisoned[12:16] = [NAN_BITS] * 4
            m.write_words(mat_addr, poisoned)
            m.store(syms['_nj_matrix_flag_'], 0)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(0x0c061000, flat)
            m.run(syms['njCalcVectors'], [mat_addr, 0x0c061000, 0x0c061000, len(pts)])
            self.assertEqual(m.xmtrx, sentinel_xmtrx)
            self.assertFloatsClose(m.read_floats(0x0c061000, len(flat)), exp_vecs,
                                   rel=2e-4, abs_tol=5e-4)

            # Normalizing the zero vector should leave it zero.
            m.store(syms['_nj_matrix_flag_'], 1)
            m.xmtrx[:] = sentinel_xmtrx
            m.write_floats(0x0c061000, flat)
            m.run(syms['njCalcVectors'], [mat_addr, 0x0c061000, 0x0c062000, len(pts)])
            self.assertEqual(m.xmtrx, sentinel_xmtrx)
            got = m.read_floats(0x0c062000, len(flat))
            # Zero vector stays (0,0,0), nonzero vectors have unit length
            self.assertEqual(got[3:6], [0.0, 0.0, 0.0])
            self.assertAlmostEqual(math.sqrt(sum(c * c for c in got[0:3])), 1.0, places=3)
            self.assertAlmostEqual(math.sqrt(sum(c * c for c in got[6:9])), 1.0, places=3)

        # The transformed diagonal contributes all four components to the radius.
        m.xmtrx[:] = mat_bits
        m.run(syms['transform_radius'], floats=[f32_to_bits(2)])
        diagonal = [sum(mat[j::4][:3]) * 2 * .5774 for j in range(4)]
        self.assertAlmostEqual(bits_to_f32(m.front[0]), math.hypot(*diagonal), places=4)
        self.assertEqual(m.xmtrx, mat_bits)

        # Game matrix stack and transforms.
        stack_base = 0x8c070000
        m.store(syms['_nj_base_matrix_ptr_'], stack_base)
        m.store(syms['_nj_current_matrix_ptr_'], stack_base)
        m.store(syms['_nj_stack_size_'], 1)
        m.store(syms['_nj_max_stack_size_'], 8)

        m.run(syms['matrix_identity'])
        self.assertEqual([bits_to_f32(w) for w in m.xmtrx], mat_identity())

        m.run(syms['translate'], [], [f32_to_bits(1.0), f32_to_bits(2.0), f32_to_bits(3.0)])
        m.run(syms['translate_x'], [], [f32_to_bits(0.5)])
        m.run(syms['translate_y'], [], [f32_to_bits(-0.5)])
        m.run(syms['translate_z'], [], [f32_to_bits(1.5)])
        m.run(syms['rotate_x'], [0x1000])
        m.run(syms['rotate_y'], [0x2000])
        m.run(syms['rotate_z'], [0x3000])
        m.run(syms['scale_matrix'], [], [f32_to_bits(2.0), f32_to_bits(3.0), f32_to_bits(4.0)])
        m.run(syms['scale_x'], [], [f32_to_bits(0.5)])
        m.run(syms['scale_y'], [], [f32_to_bits(0.5)])
        m.run(syms['scale_z'], [], [f32_to_bits(0.5)])

        ref = mat_identity()
        ref = mat_translate(ref, 1.0, 2.0, 3.0)
        ref = mat_translate(ref, 0.5, 0.0, 0.0)
        ref = mat_translate(ref, 0.0, -0.5, 0.0)
        ref = mat_translate(ref, 0.0, 0.0, 1.5)
        ref = mat_rot_x(ref, 0x1000)
        ref = mat_rot_y(ref, 0x2000)
        ref = mat_rot_z(ref, 0x3000)
        ref = mat_scale(ref, 2.0, 3.0, 4.0)
        ref = mat_scale(ref, 0.5, 1.0, 1.0)
        ref = mat_scale(ref, 1.0, 0.5, 1.0)
        ref = mat_scale(ref, 1.0, 1.0, 0.5)
        self.assertFloatsClose([bits_to_f32(w) for w in m.xmtrx], ref, rel=5e-4, abs_tol=1e-3)

        saved_xmtrx = list(m.xmtrx)
        m.run(syms['matrix_push_identity'])
        self.assertEqual([bits_to_f32(w) for w in m.xmtrx], mat_identity())
        self.assertTrue(len(m.movca_addrs) > 0)
        m.run(syms['matrix_pop'])
        self.assertEqual(m.xmtrx, saved_xmtrx)

        m.run(syms['matrix_push'])
        self.assertEqual(m.xmtrx, saved_xmtrx)
        m.run(syms['matrix_identity'])
        m.run(syms['matrix_pop'])
        self.assertEqual(m.xmtrx, saved_xmtrx)

        # normalize_vector returns magnitude in FR0 and normalizes in place (0 -> 0)
        m.write_floats(0x0c071000, [3.0, 4.0, 0.0])
        m.run(syms['normalize_vector'], [0x0c071000])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 5.0, places=3)
        self.assertFloatsClose(m.read_floats(0x0c071000, 3), [0.6, 0.8, 0.0], rel=1e-3, abs_tol=1e-3)

        m.write_floats(0x0c071000, [0.0, 0.0, 0.0])
        m.run(syms['normalize_vector'], [0x0c071000])
        self.assertEqual(bits_to_f32(m.front[0]), 0.0)
        self.assertEqual(m.read_floats(0x0c071000, 3), [0.0, 0.0, 0.0])

    def test_vector_scalar_and_trig_helpers(self):
        units = [
            'sdk/ninja/njInnerProduct.c', 'sdk/ninja/njOuterProduct.c',
            'sdk/ninja/njScalor.c', 'sdk/ninja/njScalor2.c',
            'sdk/ninja/njAddVector.c', 'sdk/ninja/njSubVector.c',
            'sdk/ninja/njUnitVector.c', 'sdk/ninja/njDistanceP2P.c',
            'sdk/ninja/njSqrt.c',
            'sdk/ninja/njRoundOff.c', 'sdk/ninja/njSin.c',
            'sdk/ninja/njCos.c', 'sdk/ninja/njTan.c',
        ]
        objs = [self.harness.compile_unit(ROOT / u, name='v_' + Path(u).stem) for u in units]
        elf, syms = self.harness.link(objs, 'vec_suite', entry='njInnerProduct')
        m = ExtendedMachine(self.harness.fpu)
        m.load_elf(self.harness.objdump, elf)

        a_addr, b_addr, o_addr = 0x0c080000, 0x0c080020, 0x0c080040
        m.write_floats(a_addr, [1.5, -2.0, 3.0])
        m.write_floats(b_addr, [-0.5, 4.0, 2.0])

        m.run(syms['njInnerProduct'], [a_addr, b_addr])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), -2.75, places=4)

        m.run(syms['njOuterProduct'], [a_addr, b_addr, o_addr])
        self.assertFloatsClose(m.read_floats(o_addr, 3), [-16.0, -4.5, 5.0])
        # Aliased out == v1
        m.run(syms['njOuterProduct'], [a_addr, b_addr, a_addr])
        self.assertFloatsClose(m.read_floats(a_addr, 3), [-16.0, -4.5, 5.0])

        m.write_floats(a_addr, [3.0, 4.0, 12.0])
        m.run(syms['njScalor2'], [a_addr])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 169.0, places=3)
        m.run(syms['njScalor'], [a_addr])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 13.0, places=3)
        m.run(syms['njUnitVector'], [a_addr])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 13.0, places=2)
        self.assertFloatsClose(m.read_floats(a_addr, 3), [3.0 / 13.0, 4.0 / 13.0, 12.0 / 13.0],
                               rel=1e-3, abs_tol=1e-3)

        for length in (2**-80, 2**80):
            m.write_floats(a_addr, [0, -length, 0])
            m.run(syms['njUnitVector'], [a_addr])
            self.assertAlmostEqual(bits_to_f32(m.front[0]) / length, 1, places=4)
            self.assertFloatsClose(m.read_floats(a_addr, 3), [0, -1, 0])

        m.write_floats(a_addr, [1.0, 2.0, 3.0])
        m.write_floats(b_addr, [4.0, 6.0, 3.0])
        m.run(syms['njDistanceP2P'], [a_addr, b_addr])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 5.0, places=3)

        m.run(syms['njAddVector'], [a_addr, b_addr])
        self.assertFloatsClose(m.read_floats(a_addr, 3), [5.0, 8.0, 6.0])
        m.run(syms['njSubVector'], [a_addr, b_addr])
        self.assertFloatsClose(m.read_floats(a_addr, 3), [1.0, 2.0, 3.0])

        m.run(syms['njSqrt'], [], [f32_to_bits(9.0)])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 3.0, places=3)
        m.run(syms['njInvertSqrt'], [], [f32_to_bits(4.0)])
        self.assertAlmostEqual(bits_to_f32(m.front[0]), 0.5, places=3)

        for x, expected in ((2.4, 2.0), (2.9, 2.0), (-2.4, -2.0), (-2.9, -2.0), (0.0, 0.0)):
            m.run(syms['njRoundOff'], [], [f32_to_bits(x)])
            self.assertEqual(bits_to_f32(m.front[0]), expected, f'njRoundOff({x})')

        for ang in (0, 0x1000, 0x2000, 0x4000, 0x6000, 0x8000, 0xd000):
            rad = ang * (2.0 * math.pi / 65536.0)
            m.run(syms['njSin'], [ang])
            self.assertAlmostEqual(bits_to_f32(m.front[0]), math.sin(rad), places=3)
            m.run(syms['njCos'], [ang])
            self.assertAlmostEqual(bits_to_f32(m.front[0]), math.cos(rad), places=3)
            if ang not in (0x4000, 0xc000):
                m.run(syms['njTan'], [ang])
                self.assertAlmostEqual(bits_to_f32(m.front[0]), math.tan(rad), places=2)

    def test_runtime_memcpy_and_memset_bounds_and_p2_safety(self):
        objs = [
            self.harness.compile_unit(ROOT / 'sdk/runtime/memcpy.c', name='rt_memcpy'),
            self.harness.compile_unit(ROOT / 'sdk/runtime/memset.c', name='rt_memset'),
        ]
        elf, syms = self.harness.link(objs, 'runtime_suite', entry='memcpy')
        m = ExtendedMachine(self.harness.fpu, forbid_p2_movca=True)
        m.load_elf(self.harness.objdump, elf)

        # memset across P1 cached RAM (MOVCA.L allowed strictly inside [dst, dst+n))
        # and P2 uncached RAM (MOVCA.L forbidden)
        for base in (0x8c090000, 0xac090000):
            for off in (0, 1, 2, 3, 4, 7):
                for length in (0, 1, 7, 11, 12, 15, 31, 32, 64, 95, 131):
                    dst = base + 64 + off
                    guard_lo = dst - 64
                    total = 64 + length + 64
                    m.write_bytes(guard_lo, bytes([0x33] * total))
                    ret = m.run(syms['memset'], [dst, 0x7e, length])
                    self.assertEqual(ret, dst)
                    self.assertEqual(m.read_bytes(guard_lo, 64), bytes([0x33] * 64))
                    self.assertEqual(m.read_bytes(dst, length), bytes([0x7e] * length))
                    self.assertEqual(m.read_bytes(dst + length, 64), bytes([0x33] * 64))
                    for a in m.movca_addrs:
                        self.assertTrue(dst <= (a & ~31) and (a & ~31) + 32 <= dst + length,
                                        f'memset MOVCA.L line {a & ~31:#x} escapes [{dst:#x}, {dst + length:#x})')

        # memcpy across P1 cached RAM, P2 uncached RAM, and overlapping ranges
        rng = random.Random(777)
        for src_base, dst_base in (
            (0x8c0a0000, 0x8c0b0000),  # P1 -> P1 (SH4ZAM path when aligned & n >= 32)
            (0xac0a0000, 0xac0b0000),  # P2 -> P2 (must never use MOVCA.L)
            (0x8c0a0000, 0xac0b0000),  # P1 -> P2 (must never use MOVCA.L)
        ):
            for src_off in (0, 1, 2, 4):
                for dst_off in (0, 1, 4):
                    for length in (0, 1, 15, 31, 32, 33, 64, 96, 131):
                        src = src_base + 64 + src_off
                        dst = dst_base + 64 + dst_off
                        payload = bytes(rng.randrange(256) for _ in range(length))
                        m.write_bytes(src, payload)
                        m.write_bytes(dst - 64, bytes([0x44] * (64 + length + 64)))
                        ret = m.run(syms['memcpy'], [dst, src, length])
                        self.assertEqual(ret, dst)
                        self.assertEqual(m.read_bytes(dst - 64, 64), bytes([0x44] * 64))
                        self.assertEqual(m.read_bytes(dst, length), payload)
                        self.assertEqual(m.read_bytes(dst + length, 64), bytes([0x44] * 64))

        # The SDK supports overlapping copies.
        base = 0x8c0c0000
        init = bytes(range(128))
        m.write_bytes(base, init)
        m.run(syms['memcpy'], [base + 16, base, 96])
        self.assertEqual(m.read_bytes(base + 16, 96), init[:96])


if __name__ == '__main__':
    unittest.main()
