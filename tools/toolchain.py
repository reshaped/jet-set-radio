"""Build the freestanding SuperH toolchain used by the Dreamcast port."""
import argparse
import fcntl
from hashlib import sha256
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SUMS = ROOT/'tools/toolchain.sha256'
PREFIX = ROOT/'tools/sh-elf'
CACHE = ROOT/'local/toolchain'
GCC_VERSION = '16.2.0'
SOURCES = {
    'binutils': 'binutils/binutils-2.47.tar.xz',
    'gcc': f'gcc/gcc-{GCC_VERSION}/gcc-{GCC_VERSION}.tar.xz',
    'gcc/gmp': 'gmp/gmp-6.3.0.tar.xz',
    'gcc/mpc': 'mpc/mpc-1.3.1.tar.gz',
    'gcc/mpfr': 'mpfr/mpfr-4.2.1.tar.xz',
}
BINUTILS = [
    '--target=sh-elf', '--disable-nls', '--disable-werror', '--without-zstd',
    '--enable-deterministic-archives', '--enable-plugins',
]
GCC = [
    '--target=sh-elf', '--enable-languages=c', '--with-newlib', '--without-headers',
    '--with-endian=little', '--with-cpu=m4-single-only', '--disable-multilib',
    '--disable-nls', '--disable-shared', '--disable-threads', '--enable-lto',
    '--without-isl', '--without-zstd', '--disable-libssp', '--disable-libquadmath',
    '--disable-libgomp', '--with-debug-prefix-map=CHECKOUT=.',
]


def checksums(path):
    names = {Path(url).name for url in SOURCES.values()}
    result = {}
    for line in path.read_text().splitlines():
        digest, name = line.split()
        if (name not in names or len(digest) != 64 or
                any(c not in '0123456789abcdef' for c in digest)):
            raise ValueError(f'{path}: invalid or duplicate entry for {name}')
        names.remove(name)
        result[name] = digest
    if names:
        raise ValueError(f'{path}: missing {", ".join(sorted(names))}')
    return result


def digest(path):
    h = sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def archive(cache, source, expected):
    dest = cache/Path(source).name
    if dest.is_file() and digest(dest) == expected:
        return dest
    print(f'Fetching {dest.name}', flush=True)
    with tempfile.TemporaryDirectory(dir=cache) as tmp:
        part = Path(tmp)/dest.name
        subprocess.run(['curl', '--fail', '--silent', '--show-error', '--location',
                        '--retry', '3', '--output', part,
                        f'https://ftp.gnu.org/gnu/{source}'], check=True)
        if digest(part) != expected:
            raise ValueError(f'{dest.name}: SHA-256 mismatch')
        part.replace(dest)
    return dest


def receipt(sums):
    request = dict(host=[platform.system(), platform.machine()],
                   sources=sums, binutils=BINUTILS, gcc=GCC)
    if 'CFLAGS_FOR_TARGET' in os.environ:
        request['CFLAGS_FOR_TARGET'] = os.environ['CFLAGS_FOR_TARGET']
    return json.dumps(request, indent=2, sort_keys=True) + '\n'


def check_install(prefix):
    programs = ('gcc', 'as', 'ld', 'ar', 'nm', 'objcopy', 'objdump', 'readelf')
    executables = [prefix/'bin'/f'sh-elf-{name}' for name in programs]
    libexec = prefix/'libexec/gcc/sh-elf'/GCC_VERSION
    executables.extend(libexec/name for name in ('cc1', 'lto1', 'lto-wrapper', 'collect2'))
    libraries = [libexec/'liblto_plugin.so', prefix/'lib/gcc/sh-elf'/GCC_VERSION/'libgcc.a']
    for file in executables + libraries:
        if not file.is_file() or not file.stat().st_size:
            raise ValueError(f'{file}: incomplete toolchain')
        if file in executables and not os.access(file, os.X_OK):
            raise ValueError(f'{file}: not executable')
    driver = executables[0]
    version = subprocess.check_output([driver, '-dumpfullversion'], text=True).strip()
    if version != GCC_VERSION:
        raise ValueError(f'{driver}: expected GCC {GCC_VERSION}, got {version}')

    # Linking a division exercises the plugin and libgcc after relocation.
    probe = '''#if !defined(__SH4_SINGLE_ONLY__) || !defined(__LITTLE_ENDIAN__)
#error wrong target
#endif
_Static_assert(sizeof(double) == 4, "double precision mode");
volatile int divisor;
int probe(void) { return 31337 / divisor; }
'''
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([driver, '-ml', '-m4-single-only', '-ffreestanding', '-nostdlib',
                        '-Os', '-flto', '-fuse-linker-plugin', '-Wl,-e,_probe',
                        '-o', Path(tmp)/'probe.elf', '-x', 'c', '-', '-lgcc'],
                       input=probe, text=True, check=True)


def build(work, prefix, make, jobs, log):
    env = os.environ.copy()
    for key in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'MAKEOVERRIDES', 'GNUMAKEFLAGS', 'MAKEFILES'):
        env.pop(key, None)
    # Binutils appends REGION to output sections in its linker scripts.
    env.pop('REGION', None)
    env.update(PATH=f'{prefix}/bin{os.pathsep}{env["PATH"]}', LC_ALL='C')
    env.setdefault('CFLAGS', '-O2')
    env.setdefault('CXXFLAGS', '-O2')

    def run(*command):
        print(' '.join(map(str, command)), file=log, flush=True)
        try:
            subprocess.run(command, cwd=folder, env=env, stdout=log,
                           stderr=subprocess.STDOUT, check=True)
        except subprocess.CalledProcessError as exc:
            raise ValueError(f'{folder.name} failed, see {log.name}') from exc

    def compile_targets(*targets, install=False):
        run(make, '-j1' if install else f'-j{jobs}', 'MAKEINFO=true', *targets)

    for name, options in (('binutils', BINUTILS), ('gcc', GCC)):
        print(f'Building {name} with {jobs} jobs, log in {log.name}', flush=True)
        folder = work/(name + '.build')
        folder.mkdir()
        # Map the random build directory itself out of libgcc's debug paths.
        run(work/name/'configure', f'--prefix={prefix}',
            *(arg.replace('CHECKOUT', str(work)) for arg in options))
        if name == 'binutils':
            compile_targets()
            compile_targets('install', install=True)
        else:
            compile_targets('all-gcc', 'configure-target-libgcc')
            # The SH unwind objects can start before libgcc_tm.h exists.
            compile_targets('-C', 'sh-elf/libgcc', 'libgcc_tm.h')
            compile_targets('all-target-libgcc')
            compile_targets('install-gcc', 'install-target-libgcc', install=True)


def bootstrap(prefix, cache, sums, make, jobs):
    request = receipt(sums)
    if prefix.exists() or prefix.is_symlink():
        marker = prefix/'request.txt'
        if not marker.is_file() or marker.read_text() != request:
            raise ValueError(f'{prefix}: unexpected toolchain, move it aside or set SH_ELF')
        check_install(prefix)
        return

    def required(command):
        found = shutil.which(command)
        if not found:
            raise ValueError(f'{command}: required to build the SuperH toolchain')
        return os.path.abspath(found)

    make = required(make)
    required('tar')
    with (tempfile.TemporaryDirectory(dir=cache) as tmp,
          tempfile.TemporaryDirectory(dir=prefix.parent, prefix='.sh-elf-') as install):
        work = Path(tmp)
        for directory, source in SOURCES.items():
            tarball = archive(cache, source, sums[Path(source).name])
            out = work/directory
            out.mkdir()
            subprocess.run(['tar', '-xf', tarball, '--strip-components=1', '-C', out],
                           check=True)
        configured = Path(install)/'configured'
        with (cache/'build.log').open('w') as log:
            build(work, configured, make, jobs, log)
        # Exercise relocation while the configured prefix is absent. Both
        # moves stay on the install filesystem even with a separate cache.
        staged = Path(install)/'sh-elf'
        configured.rename(staged)
        check_install(staged)
        (staged/'request.txt').write_text(request)
        staged.rename(prefix)
        print(f'Installed GCC {GCC_VERSION} in {prefix}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jobs', '-j', type=int, default=min(os.cpu_count() or 1, 8))
    parser.add_argument('--make', default='make', help='GNU make executable')
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    CACHE.mkdir(exist_ok=True, parents=True)
    with (CACHE/'build.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        bootstrap(PREFIX, CACHE, checksums(SUMS), args.make, args.jobs)


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
