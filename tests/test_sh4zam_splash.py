"""Verify the SH4ZAM splash RLE decoder produces the exact 512x256 RGB565 payload."""
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
EXPECTED_SHA256 = '43e8f121bd91745ee43fa1dd81093f0c5b0792a8d948afd8aff67648aab0d4f4'

HARNESS = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sh4zam_splash.h"

int wide_draw;
int wide_anchor;
float port_screen_x(float x) { return x; }
void *syMalloc(unsigned size) { return malloc(size); }
void syFree(void *p) { free(p); }
void syCacheOCWB(void *p, unsigned s) { (void)p; (void)s; }
void njControl3D(unsigned f) { (void)f; }
void njSetTextureInfo(void *i, void *t, int ty, int w, int h) {
    (void)i; (void)t; (void)ty; (void)w; (void)h;
}
void njSetTextureName(void *n, void *a, unsigned g, unsigned at) {
    (void)n; (void)a; (void)g; (void)at;
}
int njLoadTexture(void *l) { (void)l; return 1; }
int njReleaseTexture(void *l) { (void)l; return 1; }
void njDrawSprite2D(void *s, int n, float p, unsigned a) {
    (void)s; (void)n; (void)p; (void)a;
}

int main(int argc, char **argv)
{
    unsigned size = sh4zam_splash_texture_bytes();
    unsigned char *buf = calloc(1, size);
    if (argc != 2 || !buf) {
        return 1;
    }
    if (!sh4zam_splash_decode_rgb565(buf, size)) {
        return 2;
    }
    FILE *fp = fopen(argv[1], "wb");
    if (!fp || fwrite(buf, 1, size, fp) != size) {
        return 3;
    }
    fclose(fp);
    free(buf);
    return 0;
}
"""


class Sh4zamSplashTest(unittest.TestCase):
    def test_decode_matches_exact_sha256(self):
        cc = os.environ.get('CC', 'cc')
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            harness = tmp_dir / 'harness.c'
            binary = tmp_dir / 'decode'
            out = tmp_dir / 'texels.bin'
            harness.write_text(HARNESS)
            subprocess.run(
                [
                    cc,
                    '-std=gnu17',
                    '-DNONMATCHING',
                    '-O2',
                    '-Wall',
                    '-Wextra',
                    '-Werror',
                    '-I', str(ROOT / 'engine/dc'),
                    '-I', str(ROOT / 'src'),
                    '-idirafter', str(ROOT / 'sdk/include'),
                    str(harness),
                    str(ROOT / 'engine/dc/sh4zam_splash.c'),
                    '-o', str(binary),
                ],
                check=True,
            )
            subprocess.run([str(binary), str(out)], check=True)
            data = out.read_bytes()
            self.assertEqual(len(data), 512 * 256 * 2)
            self.assertEqual(sha256(data).hexdigest(), EXPECTED_SHA256)


if __name__ == '__main__':
    unittest.main()
