"""Check the experimental version against real Git state and Recovery packages."""
from pathlib import Path
import shutil
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import board_config  # noqa: E402
import firmware_version as fw  # noqa: E402
import package_image  # noqa: E402


@unittest.skipUnless(shutil.which("git"), "Git is required for checkout tests")
class FirmwareVersion(unittest.TestCase):
    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True).strip()

    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.base = self.root / "VERSION"
        self.base.write_text("0.24.8\n")
        (self.root / ".gitignore").write_text(".pio/\n")
        self.git("init", "-q", "-b", "sig_gen_off")
        self.git("config", "user.name", "Test")
        self.git("config", "user.email", "test@example.invalid")
        self.git("config", "commit.gpgsign", "false")
        self.git("add", "VERSION", ".gitignore")
        self.git("commit", "-qm", "Initial version")
        self.commit = self.git("rev-parse", "HEAD")[:8]
        self.version = "0.24.8+sgo." + self.commit

    def test_registered_branches(self):
        self.git("config", "core.abbrev", "12")
        self.assertEqual(fw.application_version(self.root), self.version)
        self.git("checkout", "-qb", "scope_plus_dmm")
        self.assertEqual(fw.application_version(self.root), "0.24.8+sdmm." + self.commit)
        self.assertEqual(self.base.read_text(), "0.24.8\n")

    def test_new_commit_and_ignored_builds(self):
        (self.root / ".pio").mkdir()
        (self.root / ".pio/firmware.bin").touch()
        self.assertEqual(fw.application_version(self.root), self.version)
        self.git("commit", "--allow-empty", "-qm", "Next commit")
        expected = "0.24.8+sgo." + self.git("rev-parse", "HEAD")[:8]
        self.assertNotEqual(expected, self.version)
        self.assertEqual(fw.application_version(self.root), expected)

    def test_one_star_for_untracked_staged_and_mixed_changes(self):
        (self.root / "new.cpp").touch()
        self.assertEqual(fw.application_version(self.root), self.version + "*")
        self.git("add", "new.cpp")
        self.assertEqual(fw.application_version(self.root), self.version + "*")
        (self.root / "new.cpp").write_text("// local changes")
        (self.root / "another.cpp").touch()
        self.assertEqual(fw.application_version(self.root), self.version + "*")

    def test_unstaged_base_and_limits(self):
        self.base.write_text("0.25.0\n")
        self.assertEqual(fw.application_version(self.root), "0.25.0+sgo." + self.commit + "*")
        self.base.write_text("0.25.0+suffix\n")
        with self.assertRaisesRegex(ValueError, "MAJOR"):
            fw.application_version(self.root)
        self.base.write_text("123456.123456.123456\n")
        with self.assertRaisesRegex(ValueError, "31 printable"):
            fw.application_version(self.root)

    def test_unregistered_and_detached(self):
        self.git("checkout", "-q", "--detach")
        self.assertEqual(fw.application_version(self.root), "0.24.8")
        self.git("checkout", "-qb", "main")
        (self.root / "new.cpp").touch()
        self.assertEqual(fw.application_version(self.root), "0.24.8")

    def test_without_git(self):
        with patch("firmware_version.subprocess.check_output", side_effect=FileNotFoundError):
            self.assertEqual(fw.application_version(self.root), "0.24.8")
        archive = self.root / "archive"
        archive.mkdir()
        shutil.copy(self.base, archive)
        self.assertEqual(fw.application_version(archive), "0.24.8")

    def test_release_version_matches_header(self):
        board = board_config.load("zt706s")
        payload = struct.pack("<II", 0x2001FF00, package_image.LOAD_ADDRESS + 9) + bytes(256)
        for marker, suffix in [("", ""), ("*", "-dirty")]:
            with self.subTest(marker=marker):
                version = self.version + marker
                self.assertEqual(fw.filename_version(version), self.version + suffix)
                image = package_image.package(payload, version, board)
                data = package_image.bundle(image, [], board)
                package_image.unbundle(data, board, expected_version=version)
                with self.assertRaisesRegex(ValueError, "expected"):
                    package_image.unbundle(data, board, expected_version="0.24.8")
