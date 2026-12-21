**English** | [Bahasa Indonesia](README.id.md)

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/shiptitle.darkmode.png">
    <img alt="Ship of Harkinian" src="./docs/shiptitle.lightmode.png">
  </picture>
</p>

# Ship of Harkinian: Android + ReDemake features

An Android port of [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright) (the PC port of *The Legend of Zelda: Ocarina of Time*) with remake-style controls, a Sprint system, microphone ocarina, a quest Journal and a touch-friendly interface.

| | |
| - | - |
| Package | `com.raynnch.soh` (arm64-v8a) |
| Data folder | `/storage/emulated/0/SOHR` |
| Android base | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) |
| Upstream game | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) + [Kenix3/libultraship](https://github.com/Kenix3/libultraship) |
| Remake-style design | follows [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake) |
| Renderer | OpenGL ES (no Vulkan backend yet) |

> **Status: beta.** Builds are produced by GitHub Actions and checked by the author on one Android device. Expect bugs, and please report them with your device model, Android version, the branch/build you used, and what you were doing when the problem happened.
>


## Which branch should I use?

| Branch | What it is | Who it is for |
| - | - | - |
| `main` | Android base updated to linkzenic 9.3.3 (`ports-9.3.3-release.1`) with RaynnCH package/data identity | Base testing |
| `build/gameplay-overhaul-933` | Gameplay-overhaul (HUD Remake, Auto HUD, Mic Ocarina, tabbed pause, Sprint) merged onto the 9.3.3 base; test branch, not merged yet | Testers |
| `update/linkzenic-9.3.3` | Same 9.3.3 base, promoted to `main` on 2026-12-21 | Testers |
| `build/gameplay-overhaul` | Gameplay and language work being prepared for `main` | Testers |
| `build/native-touch-pause` | **Experimental**: native touch pause, the standalone ReDemake Glass pause layout, a single item-assignment model and the redesigned ocarina panel | Testers who want the newest pause/touch work and can report problems |
| `build/**` | Other work-in-progress branches; CI builds them automatically | Developers/testers |

Experimental branches can change or break between builds. Keep a backup of your save files before testing them.

## Screenshots

<!-- TODO: add final screenshots here (gameplay HUD, touch layout, pause menu, ocarina) once the current polish pass is finished. Put the files in docs/images/ and reference them relative to this README. -->

Screenshots will be added here once the current interface polish pass is finished.

## Features

> **9.3.3 merge note:** on `build/gameplay-overhaul-933` the ReDemake/gameplay feature set below runs on the linkzenic 9.3.3 base. Back up `/storage/emulated/0/SOHR` before testing; old asset/config data from other builds can cause force closes.

Most custom features live in the **ReDemake** tab of the in-game menu (next to Enhancements). Touch options live in **Settings > Touch Controls**.

### Modern Item Switching (quick switch)

Remake-style item controls, on by default (**ReDemake > Controls**).

* The focused item is shown in the corner of the HUD with the button that opens the item list and the button that uses it.
* Hold LB/RB to open the item list, tap LB/RB (or D-Pad left/right) to move through it, and release to close.
* Press RT to use the focused item, Y to jump and X to attack in the ReDemake layout.
* Extra item slots can be assigned to the D-Pad, so important items (for example the ocarina or a bottle) stay in a fixed place.
* Button names follow your controller: RB/RT (Xbox), R1/R2 (PlayStation), R/ZR (Nintendo).
* A full in-game guide with the button table is in **ReDemake > Controls**.

### Touch controls

Built for playing on the phone screen, not just emulating a controller (**Settings > Touch Controls**).

* Integrated styles (N64, GameCube, Modern and ReDemake) with live item icons on the buttons.
* Layout editor: move and resize buttons, floating sticks, swipe to look, camera gestures.
* **Modern-Xbox Preset** puts the same layout as the gamepad preset on the touch buttons.
* Manual Jump, extra D-Pad item slots and **Reset Touch Controls To Defaults**.
* The Classic style is kept for players who prefer the older overlay.

### Pause menu and Journal


* **Tabbed pause menu** in the style of the remake: Collection, Equipment, Items, Map and Journal (off by default; enable it in the ReDemake tab).
* **Journal / Quest Log** tracks your current objective and side quests, so you do not need to remember where the game sent you.
* Save, Load and Settings are reachable from the pause menu.
* Experimental (`build/native-touch-pause`): tap items, equipment, tabs and Save/Load directly, contextual Back/Confirm buttons, and the dark blurred **ReDemake Glass** pause layout with gold-ring chips that match the touch buttons, Link shown in Equipment, and an ocarina song list with note glyphs.

### Microphone Ocarina

* Play ocarina notes by humming or singing into the microphone, instead of pressing note buttons.
* **Ocarina Song Menu** lists the songs you have learned and their note sequences (D-Pad Down while the ocarina is out on `main`; D-Pad Up on the experimental branch, where Back/B always puts the ocarina away).
* If the microphone does not react, check the Android microphone permission for the app and try a quieter room; humming a steady pitch works better than whistling.

### Sprint

A configurable sprint with its own menu (**ReDemake > Sprint**).

* Three modes: toggle, hold, or hold A after a roll.
* Top speed, speed-up/slow-down time, start sensitivity, and slopes that change speed.
* Optional stamina with three displays: the original bar under the magic meter, a ring beside Link's head, or a wheel at his feet.
* Forward lean, heavier breathing after a long sprint, and a tired animation when stamina runs out.
* Kicked-up dust, wider field of view and footstep intensity options.
* Can be blocked while targeting, shielding or carrying something. Works with the Bunny Hood and Speed Modifier.

### Button Icon Style

Changes the button pictures shown in game (**Settings > Controls**): **Original (N64)**, **Xbox**, **PlayStation**, **Switch** or **ReDemake**.

* Applies to the HUD attack/action circles, dialog button icons, ocarina notes, file-select prompts and pause prompts.
* Xbox shows A/B, PlayStation shows cross/circle, Switch shows B/A as confirm/back.
* **ReDemake** uses light keys with dark letters and has its own **ReDemake Icon Layout** (Default, Xbox, PlayStation, Switch).

### More

* **Third Person Aim** for the slingshot and bow, with reticle, aim assist and camera options.
* **Bahasa Indonesia** text option for menus, Journal and messages, alongside the original languages.
* All the usual Ship of Harkinian enhancements, cheats, randomizer support and mod loading (`.o2r` packs) from upstream.

## Install guide

1. Download the APK from the latest successful run of the **Android Build** workflow (GitHub **Actions** tab, artifact `sohr-android-<run>_armv64`) and install it. You may need to allow installing apps from your browser/file manager.
2. You must provide your own legally obtained copy of *Ocarina of Time*. This project does not include any copyrighted game assets, and it will not work without your own copy.
3. On first launch, follow the setup prompts and select your game copy. Game data is kept in `/storage/emulated/0/SOHR`; grant the storage permission the app asks for so it can read and write there.

   That permission is Android's **All files access** (`MANAGE_EXTERNAL_STORAGE`). It is needed because the data folder lives in shared storage, outside the app's private sandbox: that is what lets your saves, settings, mods (`.o2r` packs), texture packs and logs survive uninstalling/reinstalling the APK, and lets you copy files in and out with a file manager or USB. Android's scoped-storage rules do not give an app direct path access to a shared folder like `/storage/emulated/0/SOHR` without it. If you deny it, setup cannot extract the game data and saves/settings cannot be written. The app only uses it for its own data folder; see also the comment next to the permission in `Android/app/src/main/AndroidManifest.xml`.
4. Start the game once so the assets are extracted, then open the menu:
   * Gamepad players: **ReDemake > Controls > Gamepad Layout Preset**.
   * Touch players: **Settings > Touch Controls > Modern-Xbox Preset**, then adjust the layout to your hands.
5. Optional: enable the tabbed pause menu and the Journal in the **ReDemake** tab, and set your language in Settings.

### Updating

Install the new APK over the old one; your data folder and saves stay in place. If an update changes settings or controls, check the ReDemake tab and Touch Controls presets again. Back up `/storage/emulated/0/SOHR` before testing experimental branches.

## Controls at a glance

| Action | Gamepad (ReDemake layout) | Touch |
| - | - | - |
| Move / camera | Left stick / right stick | Left stick / swipe or right stick |
| Attack | X | Attack button |
| Jump | Y | Jump button |
| Use focused item | RT | Item button |
| Item list (quick switch) | Hold LB/RB, tap to move, release | Item buttons / D-Pad slots |
| Target / shield | Z / R (layout dependent) | Target / shield buttons |
| Pause | Start | Pause button |
| Back / confirm | B / A (follows icon style) | Back / Confirm in menus |

Exact bindings can be changed in Settings; the in-game guide in **ReDemake > Controls** always shows the current table for your controller.

## Troubleshooting

* **The game asks for files on every launch** — make sure the data folder `/storage/emulated/0/SOHR` exists, the app has storage permission, and setup finished extracting before you closed the app.
* **Black Link preview in the tabbed pause Equipment tab** — known OpenGL issue when the game has just started; reopening the pause menu usually fixes it.
* **Heavy slowdown with HD texture packs, especially outdoors** — only OpenGL ES is available (no Vulkan yet), and some GPU drivers handle large texture uploads poorly. Lower the texture pack resolution or disable the pack in that area.
* **Microphone ocarina does not hear me** — grant the microphone permission, hold the phone closer, and hum a steady note. Speaker feedback can confuse detection; headphones help.
* **Touch buttons cover the pause menu / a popup cannot be tapped** — update to the latest build first; if it still happens, note the touch style you use and report it.
* **Force close** — note the branch/build, the screen you were on, and attach the newest log/crash files from the data folder if they exist. A short screen recording helps a lot.
* **Open Map has no button in the ReDemake gamepad layout** — Back/View is the shield there; bind Open Map to a free button in Settings.

- **Save Format** (Enhancements > Quality of Life > Saving): *Original* writes only the core save so original SoH can load it; *Custom Mod* also writes a `fileN.custom.sav` sidecar with tracker/stats data.

## Known issues

* Tested on one Android device only; other screen ratios and GPU drivers may behave differently.
* Only the OpenGL ES renderer is available. There is no Vulkan backend.
* Point lights, shadows and color grading from upstream need more work on OpenGL ES and are not available in this port.
* The experimental Glass pause and native touch pause are still being polished (layout, map and icon sharpness); use `main` if you want the most stable build.

## Building

See the [building instructions](docs/BUILDING.md). CI builds are defined in `.github/workflows/android-build.yml`; `build/**` branches are built automatically.

## Sources and credits

This project is made of three parts:

| Part | Source |
| - | - |
| Game | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) (Ship of Harkinian) and [Kenix3/libultraship](https://github.com/Kenix3/libultraship) |
| Android port (base) | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) |
| Custom addon by Raynn | This repository, [RaynnCH/Shipwright-Android](https://github.com/RaynnCH/Shipwright-Android): the ReDemake tab, Modern Item Switching, Sprint, Button Icon Style, touch controls, Journal, microphone ocarina and pause work |

* [Harbour Masters](https://github.com/HarbourMasters/Shipwright) and every contributor to Ship of Harkinian and [libultraship](https://github.com/Kenix3/libultraship)
* [linkzenic](https://github.com/linkzenic/Shipwright-Ports) for the Android port this is based on
* [BluetufieBugado](https://github.com/BluetufieBugado/Shipwright-ReDemake) for ReDemake, the idea and design of the remake-style features
* Full list: [docs/CREDITS.md](docs/CREDITS.md)

There is no `LICENSE` file at the root of this repository, and none is added here: the upstream projects do not ship one either, so labelling this repository with a license of its own (for example MIT) would misrepresent code that is mostly theirs. Each part remains under the terms of its original authors — see [NOTICE.md](NOTICE.md) for where every part came from, and the upstream repositories for their terms. This project is not affiliated with Nintendo. Please do not use it for piracy — bring your own legally obtained copy of the game.

<a href="https://github.com/Kenix3/libultraship/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/poweredbylus.darkmode.png">
    <img alt="Powered by libultraship" src="./docs/poweredbylus.lightmode.png">
  </picture>
</a>
