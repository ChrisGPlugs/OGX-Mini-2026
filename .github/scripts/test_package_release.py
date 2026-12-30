"""Fixture-based packaging tests; no actual firmware or network needed."""
import hashlib
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile
from package_release import BOARDS, HYBRIDS, package

REV = "abcdef0"
VERSION = "v1.1.0-pre.2"


class PackagingTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.artifacts = self.root / "artifacts"
        self.out = self.root / "release"
        self.guide = self.root / "INSTALLATION.md"
        self.guide.write_text("Recovery guide")
        for board in BOARDS:
            u = self.artifacts / f"uf2-{board}-{REV}"
            u.mkdir(parents=True)
            self.put(u, f"OGX-Mini-{VERSION}-{board}-Multi-{REV}.uf2")
            if board in HYBRIDS:
                self.put(u, f"OGX-Mini-{VERSION}-{board}-Multi-HybridInstaller-Manual-{REV}.uf2")
                if board == "DYNAMIGHT_DVD_DONGLE":
                    self.put(u, f"OGX-Mini-{VERSION}-{board}-Multi-AutoHybridInstaller-{REV}.uf2")
                h = self.artifacts / f"hybrid-{board}-{REV}"
                (h / "output").mkdir(parents=True)
                self.put(h / "output", f"OGX-Mini-{board}-ESP32-{REV}.combined.bin")
                self.put(h / "output", f"OGX-Mini-{board}-HybridPackage-{REV}.zip")
                self.put(h, "ESP-Serial-Flasher-LICENSE.txt", b"same license")

    def put(self, directory, name, content=None):
        (directory / name).write_bytes(content if content is not None else name.encode())

    def package(self):
        package(self.artifacts, self.out, VERSION, REV, self.guide)

    def test_public_policy_and_recovery(self):
        self.package()
        names = {p.name for p in self.out.iterdir()}
        self.assertEqual(len(names), 17)
        self.assertTrue(all(n.endswith((".uf2", ".zip")) or n == "SHA256SUMS.txt" for n in names))
        self.assertEqual(len(list(self.out.glob("*.uf2"))), 15)
        for board in HYBRIDS:
            candidates = [n for n in names if f"-{board}-" in n and n.endswith(".uf2")]
            self.assertEqual(len(candidates), 1)
            expected = "AutoHybridInstaller" if board == "DYNAMIGHT_DVD_DONGLE" else "HybridInstaller-Manual"
            self.assertIn(expected, candidates[0])
        archive = next(self.out.glob("*.zip"))
        with ZipFile(archive) as z:
            self.assertIsNone(z.testzip())
            recovery_names = z.namelist()
            self.assertIn("ESP-Serial-Flasher-LICENSE.txt", recovery_names)
            self.assertIn("INSTALLATION.md", recovery_names)
            for board in HYBRIDS:
                board_files = [n for n in recovery_names if n.startswith(board + "/")]
                self.assertEqual(len([n for n in board_files if n.endswith(".bin")]), 1)
                self.assertEqual(len([n for n in board_files if n.endswith(".uf2")]),
                                 2 if board == "DYNAMIGHT_DVD_DONGLE" else 1)
                for entry in z.read(board + "/SHA256SUMS.txt").decode().splitlines():
                    digest, name = entry.split("  ", 1)
                    self.assertEqual(hashlib.sha256(z.read(board + "/" + name)).hexdigest(), digest)
        for entry in (self.out / "SHA256SUMS.txt").read_text().splitlines():
            digest, name = entry.split("  ", 1)
            self.assertEqual(hashlib.sha256((self.out / name).read_bytes()).hexdigest(), digest)

    def test_missing_board_fails(self):
        directory = self.artifacts / f"uf2-PI_PICOW-{REV}"
        next(directory.glob("*.uf2")).unlink()
        directory.rmdir()
        with self.assertRaises(ValueError):
            self.package()

    def test_missing_automatic_fails_without_falling_back(self):
        next((self.artifacts / f"uf2-DYNAMIGHT_DVD_DONGLE-{REV}").glob("*AutoHybridInstaller*")).unlink()
        with self.assertRaises(ValueError):
            self.package()

    def test_generic_automatic_rejected(self):
        self.put(self.artifacts / f"uf2-ESP32_BLUEPAD32_I2C-{REV}",
                 f"OGX-Mini-{VERSION}-ESP32_BLUEPAD32_I2C-Multi-AutoHybridInstaller-{REV}.uf2")
        with self.assertRaises(ValueError):
            self.package()

    def test_wrong_revision_rejected(self):
        u = self.artifacts / f"uf2-PI_PICO2W-{REV}"
        next(u.glob("*.uf2")).rename(u / f"OGX-Mini-{VERSION}-PI_PICO2W-Multi-1234567.uf2")
        with self.assertRaises(ValueError):
            self.package()

    def test_duplicate_board_rejected(self):
        self.put(self.artifacts / f"uf2-PI_PICO-{REV}", f"OGX-Mini-{VERSION}-PI_PICO-Other-{REV}.uf2")
        with self.assertRaises(ValueError):
            self.package()


if __name__ == "__main__":
    unittest.main()
