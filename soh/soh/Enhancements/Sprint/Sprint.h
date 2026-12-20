#pragma once
#include "z64.h"

#ifdef __cplusplus
extern "C" {
#endif

// Ground run speed multiplier while sprinting (1.0 when not sprinting).
float Sprint_GetRunFactor(Player* player);
// Extra leg-cadence multiplier applied on top of the speed-driven run animation (1.0 when not sprinting).
float Sprint_GetAnimFactor(Player* player);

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

// Sprint pose strength, 0..1 (eased in and out together with the speed wind-up).
float Sprint_GetPose(Player* player);
// Amplified pose style only: widens this limb's swing around the run cycle's measured circular mean.
// A no-op in the Current style and outside a sprint, so callers can invoke it unconditionally.
void Sprint_AmplifyLimb(Player* player, s32 limbIndex, Vec3s* rot);
// Elbow bend for the sprint pose in binang (already scaled by the pose strength).
float Sprint_GetElbowBend(Player* player);
// Combined forward torso lean in radians (sprint + winded + tired) and extra head pitch in binang (positive = down).
float Sprint_GetTorsoLean(Player* player);
float Sprint_GetHeadPitch(Player* player);

// Pose amounts, measured against Link's real skeleton (run data FK analysis): angles in binang (65536 = 360 deg).
// Remake sprint pose (reference: tap A to start, hold A to keep running faster than roll speed): a deeper forward
// lean than a normal run, head kept level, elbows bent tight and pumping close to the body instead of
// flaring out. Angles are tuned by eye against the reference, not measured from it.
#define SPRINT_LEAN_RAD (34.0f * 3.14159265f / 180.0f) // extra forward torso lean
#define SPRINT_HEAD_PITCH 4005                         // 22 deg, head compensation (keeps the head level)
#define SPRINT_ELBOW_BEND 9466                         // 52 deg extra elbow flex (tight arm pump)
#define SPRINT_ELBOW_OUT 728                           // 4 deg elbows out (close to the body)
#define SPRINT_TWIST_RAD (10.0f * 3.14159265f / 180.0f) // torso counter-twist over the stride cycle

// Stride and arm swing are widened by scaling the run animation's swing around its own mean pose. The means are the
// circular means of the recorded run cycle (the run animation is shared by both ages).
#define SPRINT_STRIDE 1.42f    // +42% thigh swing -> long remake stride
#define SPRINT_ARM_SWING 1.58f // +58% arm swing, countering the stride
#define SPRINT_MEAN_THIGH_R_Z (-4426)
#define SPRINT_MEAN_THIGH_L_Z (-3435)
#define SPRINT_MEAN_SHOULDER_L_Z (-30414)
#define SPRINT_MEAN_SHOULDER_R_Z (-30623)
#define SPRINT_MEAN_SHOULDER_L_X (-2460)
#define SPRINT_MEAN_SHOULDER_R_X 1373

// Scales (value - mean) by k, wrapping correctly around the s16 angle circle.
static inline s16 Sprint_Widen(s16 value, s16 mean, float k) {
    return (s16)(mean + (s16)(((s16)(value - mean)) * k));
}

// Amplified pose style: the widening above extended to the joints the Current style leaves vanilla
// (shin, foot, forearm, waist, upper), so the whole body follows the amplified run cycle. The means
// are not a table: they are measured at runtime as circular means of the player's own run animation
// (see Sprint.cpp), so nothing is copied from another fork or from animation data. Head and root are
// never widened. With the full-body swing carrying the pose, the static lean and elbow bend are
// halved; the head compensation follows the lean so the head stays level.
#define SPRINT_AMP_LEAN_SCALE 0.5f  // 34 deg lean -> 17 deg
#define SPRINT_AMP_ELBOW_SCALE 0.5f // 52 deg elbow bend -> 26 deg
#define SPRINT_AMP_FOREARM 1.45f    // elbow hinge swing
#define SPRINT_AMP_SHIN 1.35f       // knee hinge swing
#define SPRINT_AMP_FOOT 1.25f       // ankle hinge swing
#define SPRINT_AMP_WAIST 1.30f      // waist oscillation, all axes
#define SPRINT_AMP_UPPER 1.25f      // upper-body oscillation, all axes
// Per-joint caps on the extra angle widening may add, in binang, so no joint can fold or flip even
// at the top Pose Intensity: forearm/shin ~14.3 deg, foot ~9.9 deg, waist/upper ~6.6 deg per axis.
#define SPRINT_AMP_CAP_FOREARM 2600
#define SPRINT_AMP_CAP_SHIN 2600
#define SPRINT_AMP_CAP_FOOT 1800
#define SPRINT_AMP_CAP_WAIST 1200
#define SPRINT_AMP_CAP_UPPER 1200

// Sprint_Widen with the added angle clamped to +/- cap binang.
static inline s16 Sprint_WidenCapped(s16 value, s16 mean, float k, s16 cap) {
    const float deviation = (float)(s16)(value - mean);
    float added = deviation * (k - 1.0f);
    if (added > (float)cap) {
        added = (float)cap;
    } else if (added < -(float)cap) {
        added = -(float)cap;
    }
    return (s16)(mean + (s16)(deviation + added));
}

#ifdef __cplusplus
}
#endif
