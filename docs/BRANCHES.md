# Branches

Branch housekeeping notes, recorded 2026-12-16. At that point `main` was at
`e1706d90eac55c2b639df4a07997aefe92db5721` and `build/gameplay-overhaul` at
`ffb2d9e7d8ac0c290e6fc1ba51403dc0de5ee417`.

## Active branches

| Branch | What it is |
| - | - |
| `main` | linkzenic 9.3.3 Android base with RaynnCH identity; ReDemake features remain on gameplay-overhaul |
| `update/linkzenic-9.3.3` | 9.3.3 base staging branch, promoted to main on 2026-12-21 |
| `build/gameplay-overhaul` | Gameplay, pause/touch and language work being prepared for `main` |
| `build/hud-wwhd` | Restoration/WWHD HUD work (also ported into `build/gameplay-overhaul` without merging) |

Other `build/**` branches are work in progress and are built by CI
automatically; see the branch table in the README.

## Branches with no unique commits (safe to delete)

The seven branches below contain no commits that are not already reachable
from `main` or `build/gameplay-overhaul` (checked 2026-12-16). Deleting
them loses no code. They are kept in this table only so any of them can be
recreated at its exact head if it is ever wanted back:

| Branch | Head SHA when recorded | Head commit |
| - | - | - |
| `build/native-touch-pause` | `d7ad5e2d26133df30f01c2b317a8b63f7a83a0e7` | Pause touch fixes, pickup magnet, faster spin charge, texture cache budget |
| `build/indonesia-lang` | `aadcd3f8e37d87ff275965aae9b40c576a833d97` | Quest Log follows the game language (Indonesian) |
| `build/touch-redemake` | `6bdd034383a64094eb7e7b5d44b886edad3d6a52` | Touch Controls: single Manual Jump switch (Controls); … |
| `build/touch-ring` | `86a582d8ee21aed906272039ff67537ffe4c6755` | Android: remove the crash reporter and last-exit logging |
| `backup/build-gameplay-overhaul-7602430` | `7602430348148428623334a9628f8a99a2787e40` | CI: fix duplicate upload-artifact keys … |
| `build/9.3.2dewey` | `e1706d90eac55c2b639df4a07997aefe92db5721` | Same head as `main` when recorded |
| `build/update-9.3.2-dewey` | `18b03f75e2a4702ff4c6b2c90e4472878881f58a` | Make popup count readable from the Android UI thread … |

To recreate one of them after deletion (the commits stay reachable from
`main`/`build/gameplay-overhaul`, so the SHA keeps resolving):

```sh
git branch <branch-name> <head-sha>
git push origin <branch-name>
```

## Not in this list

Branches that still carry unique commits are not listed above and should
not be deleted without checking them first — that includes the older
linkzenic-lineage branches (NEI/Fusion/Celshade and friends), which carry
history that `main` does not.
