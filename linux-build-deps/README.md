# Linux build dependencies

This directory contains plaintext files with package lists and minimum
version information for building on Linux systems.

| File | Contents |
| - | - |
| `apt.txt` | Debian/Ubuntu packages |
| `dnf.txt` | Fedora packages |
| `pacman.txt` | Arch Linux packages |
| `zypper.txt` | openSUSE packages |
| `flake.nix` | Nix flake with the build environment |
| `minimum-clang-version.txt` | Oldest supported Clang version |
| `minimum-gcc-version.txt` | Oldest supported GCC version |

## `apt` vs others

The CI workflows that run on PRs and pushes use GitHub Actions Ubuntu
runners, so it is very unlikely `apt.txt` will be missing anything. The
other package list files are only verified by the `test-builds-on-distros`
workflow, which is triggered manually.

For the full build walkthrough, see [docs/BUILDING.md](../docs/BUILDING.md).

## How you can help

If you run into a missing package issue when building please let us know! A
PR updating the appropriate package list file would be wonderful, but
opening a GitHub issue works too.
