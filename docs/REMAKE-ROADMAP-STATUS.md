# Remake Roadmap Status (overhaul-remake, VM)

All phases were implemented in the VM on `overhaul-remake`, audited after each
phase, and compile-checked for arm64. No APK was built in between, per plan.
Runtime proof still requires device testing of the final build.

## Phase status
- Phase 0 Foundation: 100% code. Vanilla/Aman/Remake presets (Remake also
  enables damage numbers and the collection tracker; Aman leaves them off),
  a Custom label after sprint-only tuning, restore to default (Aman, label
  included), performance presets, three setting profiles, Roadmap submenu.
  Profiles store roadmap-managed settings only; performance preset values
  (resolution, MSAA, FPS) are device-specific and stay out of profiles.
- Phase 1 Movement feel: 100% code. Dynamic camera with safeguards, Free
  Look idle re-center, analog tiers, input buffer, lean into turns, roll
  steering, manual jump strength, sprint dust on/off with root-cause surface
  colour fix, clip sprint tuning, restore sprint to default.
- Phase 2 HUD/UI: 100% code for the procedural HUD set. Compass, clock mini,
  status icons, boss health bar, low-health vignette, HUD scale/opacity.
  Existing pause/journal/music/touch systems remain the base for the rest.
- Phase 3 Living world: 100% code for the safe procedural set. Ambient
  leaves/fireflies, NPCs turn to face Link, time speed scaled proportionally
  from the vanilla tick (50-200%, night doubling included, never backwards). Scheduled NPCs,
  dynamic weather and seasons remain engine/asset work, not faked here.
- Phase 4 QoL/combat: 100% code for the safe procedural set. Soft lock,
  parry, perfect dodge, damage numbers, collection tracker. Enemy AI,
  stealth, horse combat and new dungeons remain engine/asset work.
- Phase 5 Polish: this status document, compatibility checklist below,
  final audit and compile-check of every changed file.

## Honest limits (not claimed as done)
- Asset/mod work: Djipi interior geometry, HD textures/models, orchestral
  music, costumes, extra dungeons, unique remake animations (procedural
  poses are used instead).
- Engine work: seamless two-scene interiors, scheduled NPCs, code modloader,
  ghost/message servers, stealth AI, horse combat, survival systems,
  bloom/dynamic lights on Android.
- NoJPEG stays on its own branch until device-tested and merged by decision.

## Compatibility checklist for the device test
1. Vanilla preset = vanilla movement, camera and HUD.
2. Aman and Remake presets apply and survive a restart.
3. Sprint clip tuning, dust on/off and colour on dirt/grass/sand/stone/ice.
4. Dynamic camera never fights targeting, dialogue, cutscenes or right stick.
5. Compass/clock/status/boss bar/vignette scale and opacity.
6. Ambient particles outdoors only; NPC reaction never during dialogue.
7. Soft lock, parry, perfect dodge, damage numbers, collection tracker.
8. Existing save loads; randomizer and Boss Rush still start.
9. Performance presets change resolution/MSAA/FPS without menu breakage.
10. Profile save/load round-trips every roadmap-managed setting.
