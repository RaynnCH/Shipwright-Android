# Notice — where this code came from

This file records the provenance of this repository. It exists because the
history of `main` does not show it: `main` is a short, imported history, not
a GitHub fork of any of the projects below, so their authorship is not
visible from the commit log.

## Why there is no LICENSE file here

There is deliberately no `LICENSE` file at the root of this repository. The
upstream projects this is built from do not ship one either, and most of the
code here is theirs — adding a license of this repository's own (for example
MIT) would misrepresent other people's work as if it could be relicensed
here. The absence of a license file does not mean the code is public domain:
each part remains under the terms of its original authors. Check the
upstream repositories below for their terms, and the license files inside
the submodules and bundled third-party components for theirs.

## The parts

| Part | Source | What it contributes here |
| - | - | - |
| Game | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) (Ship of Harkinian) | The PC port of *The Legend of Zelda: Ocarina of Time* this is built on, itself made possible by the Ocarina of Time decompilation project (see [docs/CREDITS.md](docs/CREDITS.md)) |
| Engine library | [Kenix3/libultraship](https://github.com/Kenix3/libultraship), `port-maintenance` branch | Git submodule at `libultraship/` (see `.gitmodules`) |
| Asset tool | [HarbourMasters/Torch](https://github.com/HarbourMasters/Torch), `main` branch | Git submodule at `torch/` (see `.gitmodules`) |
| Android port (base) | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) | The Android port this repository started from (9.3.2 "Dewey" line) |
| Remake-style design | [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake) | The idea and design reference for the ReDemake-style features (pause layout, item switching, HUD direction) |
| NoJPEG camera/minimap | [Jameriquiah/Shipwright](https://github.com/Jameriquiah/Shipwright) branches `add-shops` and `market-minimaps` | Shop free-camera list, shop browsing camera preservation, and Market/Back Alley/Temple of Time minimaps (code + minimap textures) used by NoJPEG mode |
| Custom addon | This repository, [RaynnCH/Shipwright-Android](https://github.com/RaynnCH/Shipwright-Android) | The ReDemake tab, Modern Item Switching, Sprint, Button Icon Style, touch controls, Journal, microphone ocarina and pause work |

Full contributor credits for Ship of Harkinian are in
[docs/CREDITS.md](docs/CREDITS.md).

## Game assets

This project does not include any copyrighted game assets and will not work
without your own legally obtained copy of *Ocarina of Time*. It is not
affiliated with, or endorsed by, Nintendo.

*Recorded 2026-12-16, when `main` was at `e1706d9`.*
