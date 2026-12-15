#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Full-body procedural ragdoll for Link.
//
// Provenance / honesty note: 2ship2harkinian (2Ship, Majora's Mask) has NO
// ragdoll feature to port - a code search of
// 2ship2harkinian/2ship2harkinian for "ragdoll"/"Ragdoll" returns zero
// files and zero issues, and mm/2s2h/Enhancements/ has no Ragdoll entry
// (audited 2026-12-16, upstream HEAD 99a989d). What IS shared with 2Ship
// and battle-tested in both games is the mechanism this hangs off:
// Player_OverrideLimbDrawGameplayCommon (mm/src/code/z_player_lib.c in
// 2Ship, soh/src/code/z_player_lib.c here), where the draw override may
// rewrite each limb's pos/rot (root: pos = jointTable[0],
// rot = jointTable[1]) before SkelAnime_DrawFlexLod applies
// Matrix_TranslateRotateZYX. The simulation below is new OoT code built
// on that mechanism; it is not copied 2Ship code.
//
// Unlike the previous limb-only flail (peak ~30 degrees on the shoulders
// for ~0.35s at 30fps, no root motion - it read as the vanilla bonk
// animation), this version collapses the whole body: the root limb
// pitches/rolls toward the throw direction and drops, every joint goes
// loose on a spring-damper for ~1.0-1.4s of real time (draw-rate
// independent), then the pose settles back into the animation. It is
// still not a physics skeleton: the N64 model has no per-limb collision
// or ragdoll rig, limbs can clip the ground, and gameplay, root motion
// (actor position) and hitboxes are unchanged - only the drawn pose.
//
// Called once per draw from the root limb (simulate + collapse root),
// then per limb to add the simulated joint offsets (binang) to the
// animation rotation.
void Ragdoll_Update(Player* player);
void Ragdoll_ApplyRoot(Player* player, Vec3f* pos, Vec3s* rot);
void Ragdoll_ApplyLimb(Player* player, s32 limbIndex, Vec3s* rot);

// Explicit impact triggers, called from gameplay logic (z_player.c) at the
// moment the impact happens. They only queue an impulse; Ragdoll_Update
// (draw) consumes it. This exists because a roll bonk sets neither
// PLAYER_STATE1_DAMAGED nor knockbackSpeed, so polling player state in
// Ragdoll_Update can never see it. Both are no-ops while the
// ReDemake > Ragdoll toggle is off.
// speed: roll speed at impact (>= 7 for a vanilla bonk). The body
// recoils AWAY from the wall (backward collapse), opposite the facing.
void Ragdoll_TriggerBonk(Player* player, f32 speed);
// strength: 0..~1.3 impulse scale; yaw: binang direction the body is
// thrown / collapses toward (hard landing passes Link's facing, so he
// crumples forward).
void Ragdoll_TriggerImpact(Player* player, f32 strength, s16 yaw);

#ifdef __cplusplus
}
#endif
