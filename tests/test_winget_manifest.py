import hashlib
import importlib.util
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "packaging/winget/generate_manifest.py"
SPEC = importlib.util.spec_from_file_location("generate_manifest", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ManifestTests(unittest.TestCase):
    def test_manifest_uses_installer_hash_and_separate_schema_version(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            version = root / "version.txt"
            version.write_text("0.1.0\n", encoding="utf-8")
            installer = root / "VideoDownloader-0.1.0-win-x64.exe"
            installer.write_bytes(b"installer fixture")
            manifest = MODULE.generate(installer, version, "v0.1.0", root / "out")
            self.assertEqual(len(list(manifest.glob("*.yaml"))), 3)
            content = (manifest / "smizu-clang.VideoDownloader.installer.yaml").read_text(encoding="utf-8")
            self.assertIn("PackageVersion: 0.1.0", content)
            self.assertIn("ManifestVersion: 1.12.0", content)
            self.assertIn(hashlib.sha256(installer.read_bytes()).hexdigest().upper(), content)
            self.assertIn("/download/v0.1.0/", content)

    def test_rejects_mismatched_tag(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            version = root / "version.txt"
            version.write_text("0.1.0", encoding="utf-8")
            with self.assertRaises(ValueError):
                MODULE.generate(root / "missing.exe", version, "v0.2.0", root)


if __name__ == "__main__":
    unittest.main()
