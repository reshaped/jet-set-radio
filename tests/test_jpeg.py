from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class JpegTest(unittest.TestCase):
    def test_component_sampling(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "jpeg_sampling"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/jpeg_sampling.c",
                            "src/system/jpeg_downsample.c", "src/system/jpeg_upsample.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_huffman_tables(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "jpeg_huffman"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/jpeg_huffman.c",
                            "src/system/jpeg_huffman.c", "src/system/jpeg_markers.c",
                            "src/system/jpeg_dht.c", "src/system/jpeg_start.c",
                            "src/system/jpeg_export.c", "src/system/jpeg.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)

    def test_coefficient_blocks(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "jpeg_coeff"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/jpeg_coeff.c",
                            "src/system/jpeg_coeff.c", "src/system/jpeg_value.c",
                            "src/system/jpeg_bits.c", "src/system/jpeg_start.c",
                            "src/system/jpeg_export.c", "src/system/jpeg.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)
