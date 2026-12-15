#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Procedural ragdoll approximation for Link: spring-damper joint offsets
// layered over the normal animation while he is knocked back or falling.
// This is not a physics skeleton (the N64 model has no per-limb collision
// or ragdoll rig); root motion, gameplay and hitboxes are unchanged.
//
// Called once per draw from the root limb, then per limb to add the
// simulated joint offsets (binang) to the animation rotation.
void Ragdoll_Update(Player* player);
void Ragdoll_ApplyLimb(Player* player, s32 limbIndex, Vec3s* rot);

#ifdef __cplusplus
}
#endif
