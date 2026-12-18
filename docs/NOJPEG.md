# NoJPEG Mode

All NoJPEG settings live in one submenu: **Enhancements > Graphics > NoJPEG**.
It contains a preset (Mati/Aman/Penuh, plus Kustom shown automatically when the toggles differ from a preset), the master toggle, the legacy
toggles, Market Minimap, camera bounds strength (Lembut/Normal/Ketat),
the excluded-scenes list, a 3D background mod status line, and a reset
button that only resets NoJPEG settings. The master toggle
disables the 2D pre-rendered backgrounds and the fixed camera in houses,
shops and the Market, so 3D backdrop mods can replace the flat "JPEG"
rooms. It combines the legacy *Disable 2D Pre-Rendered Scenes*
(`3DSceneRender`) and *Disable Fixed Camera* (`DisableFixedCamera`)
enhancements, which still work individually when NoJPEG Mode is off.

**A 3D backdrop mod is required.** This code removes the 2D background and
frees the camera; the 3D room geometry itself comes from a mod `.o2r`/`.otr`
in the `mods` folder (for example a 3D background pack). Without one, rooms
will look empty. No game assets are bundled with this repository.

## Per-scene fallback

Exclude individual scenes in the NoJPEG submenu, or via the
`Enhancements.NoJPEGExcludedScenes` CVar (in `shipofharkinian.json`): a
comma-separated list of scene names or numeric scene ids, case-insensitive,
e.g. `"BAZAAR"`. The default is empty, meaning no scene is excluded; the
example text in the menu is only a placeholder, never a value. Choosing the
Aman or Penuh preset also clears the list. Excluded scenes keep their vanilla
2D background, fixed camera and pre-rendered skybox, so only list a scene
whose 3D backdrop is broken. Applies on scene change.

## Market minimap

**Market Minimap** in the NoJPEG submenu adds minimaps for the
Market, Back Alley and Temple of Time entrance (by Jameriquiah).

## Interior camera

The vanilla normal camera distance (180) is wider than these rooms, so the
free camera distance is soft-capped per room category to reduce
wall/window clipping. The eye is pulled toward the cap each frame instead
of snapping, so it settles without jitter:

| Category | Scenes | Max camera distance |
| - | - | - |
| Shops | Kokiri, Goron, Zora, Potion Kakariko, Potion Market, Bombchu, Happy Mask, Bazaar | 105 |
| Small houses | Know-It-All Bros, Twins, Mido, Saria, Back Alley House, Potion Shop Granny, Link's House, Dog Lady, Carpenters Tent, Gravekeeper's Hut | 125 |
| Larger interiors | Shooting Gallery, Stable, Impa's House, Kakariko Guest House | 150 |
| Market/exteriors | Market, Back Alley, Castle Courtyard, Temple of Time exterior, Forest Temple | No cap |

First-person, aiming and talk camera modes keep their own framing, as do
the shop browsing camera and the Link's House opening cutscene. This is a
mitigation, not true camera collision; corners can still clip.

## Scene status (35 scenes)

Code-ready = 2D background off + free camera + skybox/fog handling in code.
Every scene additionally needs 3D backdrop geometry from a mod.

| Group | Scenes | Code | Notes |
| - | - | - | - |
| Market exterior | Market Entrance day/night/ruins, Back Alley day/night, Market day/night/ruins, Castle Courtyard (Zelda), Temple of Time Exterior day/night/ruins, Forest Temple | Ready | Fog/weather/skybox handled incl. ruined-market fog and child-market weather; minimap for Market/Back Alley/ToT entrance |
| Houses | Know-It-All Bros, Twins, Mido, Saria, Back Alley House, Potion Shop Granny, Shooting Gallery, Link's House, Dog Lady, Stable, Impa, Kakariko Guest House, Carpenters Tent, Gravekeeper's Hut | Ready | Interior camera clamp; Link's House opening cutscene keeps vanilla camera |
| Shops | Kokiri, Goron, Zora, Potion Kakariko, Potion Market, Bombchu, Happy Mask, Bazaar | Ready | Browsing camera preserved across shop pivot transition |

Known limits: furniture collision is the vanilla collision (visual 3D
furniture from mods may not match), NPC placement was designed for fixed
cameras, and runtime behaviour per scene still needs device testing.

## Door/window openings

There is no portal panel. An earlier Tier 1 experiment drew a guessed
backdrop panel over door/window openings; it was removed after device
testing showed it floating in the room instead of sitting in the
opening. Openings now show whatever the 3D backdrop mod geometry and
the normal skybox (see `Disable2DBackgrounds.cpp`, which replaces the
pre-rendered interior skyboxes with `SKYBOX_NORMAL_SKY`) already
provide, matching the upstream/Jameriquiah approach. The interior
camera bounds above are the mitigation for the missing wall behind the
vanilla fixed camera; a future opening treatment would need accurate
per-scene opening data before drawing anything.
