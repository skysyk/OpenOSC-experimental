# OpenOSC firmware versions

The branch abbreviation for `scope_plus_dmm` (Scope+DMM mode) is **`sdmm`**.

- Keep the upstream `MAJOR.MINOR.PATCH` in `VERSION`. The PlatformIO application
  build appends `+sdmm.<first eight hex digits of HEAD>` on this branch.
- A clean build looks like `0.24.8+sdmm.8982e049`. Append exactly one trailing
  `+` for a dirty build, for example `0.24.8+sdmm.8982e049+`. Staged, unstaged
  and non-ignored untracked files count. Ignored build output does not.
  The hash identifies the base commit, so retain any local patch for reproducibility.
- Build from a named Git checkout to get the branch suffix. Other branches,
  detached HEAD, source archives and builds without Git use the base version.
- Keep the identifier in the version string. The About screen, SCPI `*IDN?`
  and the `.OSC` image header use the same value. Keep the package filenames
  unchanged and the version within 31 printable ASCII characters.
- Maintain the branch mapping in `scripts/firmware_version.py`. Run
  `python3 -m unittest discover -s scripts/tests -p 'test_firmware_version.py'`
  after changing it.
