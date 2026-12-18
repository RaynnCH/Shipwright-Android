# Remake Roadmap Phase 0-1

Branch: `overhaul-remake` (VM only, based on gameplay-overhaul). Every feature
is a CVar toggle; the Vanilla preset restores vanilla values.

## Phase 0 - Foundation
- ReDemake > Roadmap submenu: Vanilla / Aman (Safe) / Remake preset,
  restore-to-default, performance presets (Hemat / Seimbang / Kualitas),
  and three setting-profile slots. One managed-value table drives presets,
  restore and profiles so they cannot drift apart.

## Phase 1 - Movement feel
- Dynamic camera toggle + strength, with safeguards (no targeting, first
  person, cutscene, dialogue, or right-stick fighting; normal cameras only).
- Free Look idle re-center while moving with no right-stick input.
- Analog tiers (walk / run / full) preserving stick direction.
- Input buffer for A during rolls and before landing.
- Lean into turns, roll steering, manual jump strength.
- Sprint: dust on/off toggle, surface dust colour fixed at the root
  (surface id, not the footstep SFX offset), clip tuning button
  (172%, pose 125%, FOV +13, 14 s stamina, light dust) and
  restore-sprint-to-default button.

## Manual test checklist
1. Vanilla preset: sprint/manual jump/dynamic camera off, vanilla movement.
2. Aman preset: sprint tap-A roll chain, manual jump, free look, buffered A.
3. Remake preset: dynamic camera follows turns, analog tiers walk/run/full,
   lean into turns, roll steering, clip sprint speed/pose/FOV/stamina.
4. Dust on/off; dust colour on dirt, grass, sand, stone, ice (never pink).
5. Restore sprint / restore roadmap; save and load each profile slot.
6. Performance presets change resolution/MSAA/FPS without breaking menus.
7. Targeting, first person, dialogue and cutscenes: camera untouched.
8. Existing save, randomizer and Boss Rush still load.
