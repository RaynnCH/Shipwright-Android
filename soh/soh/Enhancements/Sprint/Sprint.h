#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Animation-driven sprint: a RUN/ENTER/SPRINT/EXIT state machine (plus TIRED when out of stamina) whose
// step phase advances from the distance actually travelled. Speed comes from the animation itself
// (stride length x cadence), and the pose is a procedural sprint cycle per limb, blended over the run.

// Sprint blend 0..1 (eased through ENTER and EXIT, 0 in RUN/TIRED).
float Sprint_GetBlend(Player* player);
// Absolute ground speed target: vanilla target in RUN, stride x cadence at full sprint, blended between.
float Sprint_GetTargetSpeed(Player* player, float vanillaTarget);
// Absolute jump speed limit matching the current sprint blend.
float Sprint_GetJumpSpeedLimit(Player* player, float vanillaLimit);
// Run animation playback speed driven by the sprint step phase (vanilla value outside a sprint).
float Sprint_AnimPlaySpeed(Player* player, float vanillaPlaySpeed);
// Writes the procedural sprint pose for one limb (also handles winded/tired torso and head).
void Sprint_ApplyLimbPose(Player* player, s32 limbIndex, Vec3f* pos, Vec3s* rot);

// Extra field of view (degrees) for the main camera while sprinting, 0 when not sprinting.
float Sprint_GetFovBoost(void);
// Footstep sound speed multiplier while sprinting (1.0 when not sprinting).
float Sprint_GetStepFactor(Player* player);
// Draws the stamina bar (ImGui foreground), call once per frame from a GUI window.
void Sprint_DrawStaminaBar(void);
// Draws a small diagram of the chosen stamina layout (menu preview).
void Sprint_DrawLayoutPreview(void);

// Tiredness 0..1 while out of stamina (slumped, panting pose) and the matching speed multiplier (1.0 when not tired).
float Sprint_GetTired(Player* player);
float Sprint_GetTiredFactor(Player* player);

#ifdef __cplusplus
}
#endif
