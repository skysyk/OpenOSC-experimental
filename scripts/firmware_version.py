"""Version shared by the application and its Recovery image header."""
import subprocess

from package_image import check_version


BRANCH_CODES = {"scope_plus_dmm": "sdmm"}


def application_version(root):
    base = (root / "VERSION").read_text(encoding="ascii").strip()
    if not (root / ".git").exists():
        return base

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=root, stderr=subprocess.DEVNULL).strip()

    try:
        branch = git("branch", "--show-current").decode("utf-8", "replace")
        code = BRANCH_CODES.get(branch)
        if not code:
            return base
        commit = git("rev-parse", "--verify", "HEAD")[:8].decode("ascii")
    except (FileNotFoundError, subprocess.CalledProcessError):
        return base

    dirty = git("--no-optional-locks", "status", "--porcelain", "--untracked-files=normal")
    version = f"{base}+{code}.{commit}" + ("+" if dirty else "")
    check_version(version.encode("ascii"))
    return version
