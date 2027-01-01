# OpenOSC experimental firmware

Keep the upstream `MAJOR.MINOR.PATCH` in `VERSION`. Register each experimental
branch in both this table and `BRANCH_CODES` in `scripts/firmware_version.py`.

| Branch | Abbreviation |
| --- | --- |
| `scope_plus_dmm` | `sdmm` |
| `sig_gen_off` | `sgo` |

- Build from a named, registered Git branch. Use
  `MAJOR.MINOR.PATCH+<abbreviation>.<first 8 hex digits of HEAD>`.
  Other branches, detached HEAD, source archives and builds without Git use
  the upstream version.
- Append exactly one `*` if there are staged, unstaged or non-ignored untracked
  changes. For example, a dirty build might be `0.24.8+sgo.1234abcd*`.
- Compute the version once per application build. About, SCPI `*IDN?` and the
  firmware image header must agree. The header allows 31 printable ASCII bytes.
- Distribute the versioned file, e.g. `OpenOSC-Firmware-ZT706S-v0.24.8+sgo.1234abcd.OSC`.
  Only in filenames, write the trailing `*` as `-dirty` for FAT compatibility.
  Keep the unversioned PlatformIO copy for internal tools.
- After changing these rules or the registry, run
  `python3 -m unittest discover -s scripts/tests -p 'test_firmware_version.py'`.
