from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("cc"), "host C compiler unavailable")
class JpegSendTest(unittest.TestCase):
    def test_scan_encoding_and_coefficient_round_trip(self):
        sources = ("encode", "send", "magnitude", "markers", "rgb", "ycbcr",
                   "downsample", "fdct", "quantize", "coeff", "value", "bits",
                   "start", "export")
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "jpeg_send"
            subprocess.run(["cc", "-std=c99", "-O2", "-Isrc", "tests/jpeg_send.c",
                            *(f"src/system/jpeg_{name}.c" for name in sources),
                            "src/system/jpeg.c", "-o", exe], check=True)
            subprocess.run([exe], check=True)
