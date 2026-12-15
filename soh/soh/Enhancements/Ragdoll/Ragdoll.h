#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Procedural ragdoll approximation for Link: spring-damper joint offsets
// layered over the normal animation on knockback, hard falls and roll bonks.
// This is not a physics skeleton (the N64 model has no per-limb collision
// or ragdoll rig); root motion, gameplay and hitboxes are unchanged.
//
// Called once per draw from the root limb, then per limb to add the
// simulated joint offsets (binang) to the animation rotation.
void Ragdoll_Update(Player* player);
void Ragdoll_ApplyLimb(Player* player, s32 limbIndex, Vec3s* rot);

// Explicit impact triggers, called from gameplay logic (z_player.c) at the
// moment the impact happens. They only queue an impulse; Ragdoll_Update
// (draw) consumes it. This exists because a roll bonk sets neither
// PLAYER_STATE1_DAMAGED nor knockbackSpeed, so polling player state in
// Ragdoll_Update can never see it. Both are no-ops while the
// ReDemake > Ragdoll toggle is off.
// speed: roll speed at impact (>= 7 for a vanilla bonk).
void Ragdoll_TriggerBonk(Player* player, f32 speed);
// strength: 0..~1.2 impulse scale; yaw: binang direction limbs are thrown.
void Ragdoll_TriggerImpact(Player* player, f32 strength, s16 yaw);

#ifdef __cplusplus
}
#endif
