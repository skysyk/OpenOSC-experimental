"""Shared application version for the instrument, Recovery header and distribution."""
import re
import subprocess

from package_image import check_version


BRANCH_CODES = {
    "scope_plus_dmm": "sdmm",
    "sig_gen_off": "sgo",
}


def application_version(root):
    base = (root / "VERSION").read_text(encoding="ascii").strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", base):
        raise ValueError("VERSION must have the form MAJOR.MINOR.PATCH")
    check_version(base.encode("ascii"))
    if not (root / ".git").exists():
        return base

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=root).strip()

    try:
        branch = git("branch", "--show-current").decode("utf-8", "replace")
    except FileNotFoundError:
        return base
    code = BRANCH_CODES.get(branch)
    if not code:
        return base

    commit = git("rev-parse", "--verify", "HEAD")[:8].decode("ascii")
    dirty = git("--no-optional-locks", "status", "--porcelain", "--untracked-files=normal")
    version = f"{base}+{code}.{commit}" + ("*" if dirty else "")
    check_version(version.encode("ascii"))
    return version


def filename_version(version):
    """FAT and Windows forbid the embedded dirty marker in a filename."""
    return version[:-1] + "-dirty" if version.endswith("*") else version
