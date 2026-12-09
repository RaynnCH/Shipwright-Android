**English** | [Bahasa Indonesia](README.id.md)

# Ship of Harkinian: Android + ReDemake features

An Android port of [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright) (the PC port of *Ocarina of Time*) with remake-style controls, a Sprint system and a touch-friendly interface.

* Package: `com.raynnch.soh` (arm64-v8a)
* Data folder: `/storage/emulated/0/SOHR`
* Based on [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) `9.3.1-android.4`
* Remake-style features follow [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake)
* English UI by default

> **Status: beta.** Every change is built by GitHub Actions and checked by the author on one Android device only. Some parts (the pause screen icons, other screen ratios) are still untested. Expect bugs and please report them.
>
> The pictures below are **illustrations** drawn for this README, not in-game screenshots.

## Features

All of them live in the new **ReDemake** tab of the menu (next to Enhancements).

### Modern Item Switching (ReDemake > Controls)
Remake-style item controls, on by default.

![Corner item](docs/images/hud-corner-item.png)

* The focused item is shown in the top-right corner with the button that opens the list (above) and the button that uses it (below).
* Hold LB or RB to pause the game and open the item list, tap LB / RB (or D-Pad left / right) to pick, release to close.
* Press RT to use the item, Y to jump, X to attack.
* Button names follow your controller: RB/RT (Xbox), R1/R2 (PlayStation), R/ZR (Nintendo).
* A full in-game guide with the button table is in **ReDemake > Controls**.

![Gamepad layout](docs/images/controls-xbox.png)

*Illustration only. In the game X (Square) attacks and Y (Triangle) jumps.*

### Button Icon Style (Settings > Controls)
Changes the button pictures in the game. Choose **Original (N64)**, **Xbox**, **PlayStation**, **Switch** or **ReDemake**.

* Applies to the HUD attack and action circles, the button icons in dialogs, the ocarina notes, the file select prompts and the pause screen prompts and page keys.
* Xbox shows A / B, PlayStation shows cross / circle, Switch shows B / A as the confirm and back buttons.
* **ReDemake** uses light keys with dark letters and has its own **ReDemake Icon Layout** (Default, Xbox, PlayStation, Switch), with X (Square) for attack and Y (Triangle) for jump.
* The attack and action circles always follow the gamepad button that is really bound.
* Not drawn yet: the Navi icon scale, text pictures in other languages (file select is English only).

### Sprint (ReDemake > Sprint)
A configurable sprint with its own menu.

* Three modes: toggle, hold, or hold A after a roll.
* Top speed, speed-up and slow-down time, start sensitivity, slopes that change speed.
* Optional stamina with three displays: original bar under the magic meter, a Breath of the Wild style ring beside Link's head, or a Skyward Sword style wheel at his feet.
* Animation: forward lean (harder while speeding up and uphill), heavier breathing after a long sprint, and a tired animation with slowdown when stamina runs out.
* Effects: kicked-up dust that follows the ground, wider field of view, footstep intensity.
* Can be blocked while targeting, with the shield up or while carrying something. Works with Bunny Hood and Speed Modifier.

![Stamina styles](docs/images/stamina-styles.png)

### More in the ReDemake tab
* **Tabbed pause menu** in the style of the remake (off by default; the Link preview can start black on OpenGL).
* **Third Person Aim** for the slingshot and bow, with reticle, aim assist and camera options.
* **Microphone Ocarina**: play notes by humming or singing, plus an **Ocarina Song Menu** (D-Pad Down while the ocarina is out).

![Menu](docs/images/menu-redemake-tab.png)

### Touch controls (Settings > Touch Controls)
* Sections: Look, Buttons, Sticks, Presets, Camera Gestures, Other.
* Integrated touch styles with live item icons, a layout editor, floating sticks and swipe to look.
* **Modern-Xbox Preset** puts the same layout as the gamepad on the touch buttons.
* Manual Jump, extra D-Pad item slots, and a **Reset Touch Controls To Defaults** button.

## Install

1. Download the APK from the latest successful run of the **Android Build** workflow (Actions tab, artifact `soh-android-armv64-apk`) and install it.
2. You must provide your own legally obtained copy of *Ocarina of Time*. The game does not include any copyrighted assets. Follow the prompts in the app, and keep your files in `/storage/emulated/0/SOHR`.
3. Open the menu and look at the **ReDemake** tab. Press **Gamepad Layout Preset** (Controls) if you use a gamepad, or **Modern-Xbox Preset** (Settings > Touch Controls) for the touch screen.

## Known issues
* Tested on one Android device only. The pause screen icons and other screen ratios are not tested yet.
* With the tabbed pause menu on OpenGL, Link's preview in the Equipment tab can be black when the game starts.
* Only the OpenGL ES renderer is available. There is no Vulkan backend.
* Point lights, shadows and color grading were removed from this branch. They need more work on OpenGL ES.
* In the ReDemake gamepad layout the Back / View button is the shield, so Open Map has no button until you bind one.

## Branches
* `main`: base Android port.
* `build/gameplay-overhaul`: the ReDemake tab, Sprint, Modern Item Switching, Button Icon Style.
* `build/touch-menu`: touch menu work, not merged yet.
* `build/**` branches are built automatically by CI.

## Building
See the [building instructions](docs/BUILDING.md). CI builds are defined in `.github/workflows/android-build.yml`.

## Sources
This project is made of three parts:

| Part | Source |
| - | - |
| Game | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) (Ship of Harkinian) and [Kenix3/libultraship](https://github.com/Kenix3/libultraship) |
| Android port (base) | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports), release `9.3.1-android.4` |
| Custom addon by Raynn | This repository, [RaynnCH/Shipwright-Android](https://github.com/RaynnCH/Shipwright-Android): the ReDemake tab, Modern Item Switching, Sprint, Button Icon Style and the touch menu work. The code is in `soh/soh/Enhancements/RemakeControls`, `soh/soh/SohGui` and the build patches in `patches/` |

The remake-style features follow [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake).

## Credits
* [Harbour Masters](https://github.com/HarbourMasters/Shipwright) and every contributor to Ship of Harkinian and [libultraship](https://github.com/Kenix3/libultraship)
* [linkzenic](https://github.com/linkzenic/Shipwright-Ports) for the Android port this is based on
* [BluetufieBugado](https://github.com/BluetufieBugado/Shipwright-ReDemake) for ReDemake, the idea and design of the remake-style features
* Full list: [docs/CREDITS.md](docs/CREDITS.md)

This project is not affiliated with Nintendo. Please do not use it for piracy.

<a href="https://github.com/Kenix3/libultraship/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/poweredbylus.darkmode.png">
    <img alt="Powered by libultraship" src="./docs/poweredbylus.lightmode.png">
  </picture>
</a>
