import importlib.util
from pathlib import Path
import re
import tarfile
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("prepare_source", ROOT / "packaging/ppa/prepare_source.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class PpaSourceTests(unittest.TestCase):
    def test_quilt_source_and_series(self):
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        version = re.search(r"project\s*\(\s*VideoDownloader\s+VERSION\s+(\d+\.\d+\.\d+)", cmake).group(1)
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            source = MODULE.prepare(output, f"v{version}", "Test Maintainer", "test@example.com")
            self.assertIn(f"{version}-1~ppa1~resolute1) resolute", (source / "debian/changelog").read_text())
            self.assertEqual((source / "debian/source/format").read_text().strip(), "3.0 (quilt)")
            self.assertIn("test@example.com", (source / "debian/control").read_text())
            with tarfile.open(output / f"videodownloader_{version}.orig.tar.gz") as archive:
                self.assertIn(f"{source.name}/resources/VideoDownloader.ico", archive.getnames())
                self.assertFalse(any(name.startswith(f"{source.name}/debian/") for name in archive.getnames()))

    def test_rejects_wrong_tag(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                MODULE.prepare(Path(directory), "v9999.0.0", "Test", "test@example.com")


class IconTests(unittest.TestCase):
    def test_icon_formats(self):
        import struct

        icon = (ROOT / "resources/VideoDownloader.ico").read_bytes()
        self.assertEqual(struct.unpack_from("<HHH", icon), (0, 1, 6))
        for size in (16, 32, 48, 64, 128, 256):
            data = (ROOT / f"resources/VideoDownloader-{size}.png").read_bytes()
            self.assertEqual(data[:8], b"\x89PNG\r\n\x1a\n")
            self.assertEqual(struct.unpack_from(">II", data, 16), (size, size))


if __name__ == "__main__":
    unittest.main()
