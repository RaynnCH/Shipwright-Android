# NoJPEG Mode

All NoJPEG settings live in one submenu: **Enhancements > Graphics > NoJPEG**.
It contains a preset (Mati/Aman/Penuh), the master toggle, the legacy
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
`Enhancements.NoJPEGExcludedScenes` CVar (in `shipofharkinian.json`): a comma-separated list of scene names or
numeric scene ids, case-insensitive, e.g. `"LINKS_HOUSE,BAZAAR"`. Excluded
scenes keep their vanilla 2D background and fixed camera. Applies on scene
change.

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

## Tier 1 portals: shell, living sky, door/window views

Branch `build-nojpeg-portal`, toggle **Portal: Doors & Windows** in the
NoJPEG submenu (default on, requires NoJPEG Mode; presets do not change
it). 3D backdrop mods only model what the vanilla fixed camera could
see, so the wall behind that camera is missing. For the 22 interior/shop
scenes the portal layer:

- closes the room with a shell box fitted to the scene collision bounds
  (real room geometry occludes it; it only shows through holes),
- replaces the indoor outdoor-sky with a dark neutral backdrop,
- draws a door portal panel on the entrance side showing a time-of-day
  sky (dawn/day/dusk/night, stars and moon at night, sun travelling by
  day) over a silhouette of the scene outside, plus a window panel in
  houses,
- makes door actors glow warm when seen from outside (Market, Kokiri
  Forest, Kakariko), brighter at night.

This is a backdrop, not seamless rendering: the neighbouring scene is
not loaded (that is Tier 2, a separate experimental branch). The portal
panel is anchored to the entrance spawn; loading a save mid-room can
misplace it until the next scene change. Excluded scenes and the Link's
House opening cutscene are untouched.
