"""Exercise application versioning in an isolated checkout."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from firmware_version import application_version  # noqa: E402


@unittest.skipUnless(shutil.which("git"), "Git is required for checkout tests")
class FirmwareVersion(unittest.TestCase):
    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True).strip()

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "VERSION").write_text("0.24.8\n")
        (self.root / ".gitignore").write_text(".pio/\n")
        self.git("init", "-q", "-b", "scope_plus_dmm")
        self.git("add", "VERSION", ".gitignore")
        self.git("config", "user.name", "Test")
        self.git("config", "user.email", "test@example.invalid")
        self.git("config", "commit.gpgsign", "false")
        self.git("commit", "-qm", "Initial version")
        self.version = "0.24.8+sdmm." + self.git("rev-parse", "HEAD")[:8]

    def test_ignored_build_files_leave_the_version_clean(self):
        (self.root / ".pio").mkdir()
        (self.root / ".pio/build").write_text("ignored output")
        self.assertEqual(application_version(self.root), self.version)

    def test_dirty_build_has_one_trailing_plus(self):
        (self.root / "new.cpp").touch()
        self.assertEqual(application_version(self.root), self.version + "+")
        self.git("add", "new.cpp")
        self.assertEqual(application_version(self.root), self.version + "+")
        (self.root / ".gitignore").write_text("more/\n")
        self.assertEqual(application_version(self.root), self.version + "+")

    def test_new_commit_updates_the_suffix(self):
        self.git("commit", "--allow-empty", "-qm", "Next commit")
        expected = "0.24.8+sdmm." + self.git("rev-parse", "HEAD")[:8]
        self.assertNotEqual(self.version, expected)
        self.assertEqual(application_version(self.root), expected)

    def test_version_file_and_header_limit(self):
        (self.root / "VERSION").write_text("0.24.9\n")
        self.assertEqual(application_version(self.root), self.version.replace("0.24.8", "0.24.9") + "+")
        (self.root / "VERSION").write_text("123456.123456.123456\n")
        with self.assertRaisesRegex(ValueError, "31 printable"):
            application_version(self.root)

    def test_detached_or_other_branch(self):
        self.git("checkout", "-q", "--detach")
        self.assertEqual(application_version(self.root), "0.24.8")
        self.git("checkout", "-qb", "main")
        (self.root / "new.cpp").touch()
        self.assertEqual(application_version(self.root), "0.24.8")

    def test_without_git(self):
        with patch("firmware_version.subprocess.check_output", side_effect=FileNotFoundError):
            self.assertEqual(application_version(self.root), "0.24.8")
        archive = self.root / "archive"
        archive.mkdir()
        (archive / "VERSION").write_text("0.24.8\n")
        self.assertEqual(application_version(archive), "0.24.8")
