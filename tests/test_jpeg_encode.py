from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class JpegEncodeTest(unittest.TestCase):
    def test_quantized_scan(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "jpeg_encode"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/jpeg_encode.c",
                            "src/system/jpeg_encode.c", "src/system/jpeg_rgb.c",
                            "src/system/jpeg_ycbcr.c", "src/system/jpeg_downsample.c",
                            "src/system/jpeg_fdct.c", "src/system/jpeg_quantize.c",
                            "src/system/jpeg_markers.c", "src/system/jpeg.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True)
