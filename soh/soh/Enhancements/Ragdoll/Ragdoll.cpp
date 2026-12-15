#include <libultraship/bridge.h>
#include <algorithm>
#include <cmath>
#include "Ragdoll.h"

extern "C" {
#include "macros.h"
}

#define CVAR_RAGDOLL CVAR_ENHANCEMENT("Ragdoll") // default ON (see RagdollEnabled)
#define CVAR_RAGDOLL_STRENGTH CVAR_ENHANCEMENT("RagdollStrength") // percent, default 100

namespace {

// One simulated joint: two angular offsets (radians) with spring-damper
// dynamics toward the animated pose. Loose joints (arms, head) get soft
// springs and big limits; the waist/torso stay stiffer so Link still reads
// as one body instead of exploding apart.
struct Joint {
    float angleX = 0.0f;
    float angleZ = 0.0f;
    float velX = 0.0f;
    float velZ = 0.0f;
    float stiffness;
    float damping;
    float limit;
    float impulseScale;
};

constexpr int kJointCount = PLAYER_LIMB_MAX;
Joint sJoints[kJointCount] = {
    {},                                     // NONE
    {},                                     // ROOT
    { 0, 0, 0, 0, 26.0f, 5.2f, 0.45f, 0.5f },  // WAIST
    { 0, 0, 0, 0, 24.0f, 5.0f, 0.40f, 0.5f },  // LOWER
    { 0, 0, 0, 0, 16.0f, 3.6f, 0.85f, 1.0f },  // R_THIGH
    { 0, 0, 0, 0, 18.0f, 3.8f, 1.00f, 1.1f },  // R_SHIN
    { 0, 0, 0, 0, 20.0f, 4.2f, 0.70f, 0.8f },  // R_FOOT
    { 0, 0, 0, 0, 16.0f, 3.6f, 0.85f, 1.0f },  // L_THIGH
    { 0, 0, 0, 0, 18.0f, 3.8f, 1.00f, 1.1f },  // L_SHIN
    { 0, 0, 0, 0, 20.0f, 4.2f, 0.70f, 0.8f },  // L_FOOT
    { 0, 0, 0, 0, 22.0f, 4.8f, 0.55f, 0.7f },  // UPPER
    { 0, 0, 0, 0, 14.0f, 3.2f, 0.75f, 1.2f },  // HEAD
    { 0, 0, 0, 0, 12.0f, 2.8f, 0.90f, 1.3f },  // HAT
    {},                                     // COLLAR
    { 0, 0, 0, 0, 13.0f, 3.0f, 1.15f, 1.4f },  // L_SHOULDER
    { 0, 0, 0, 0, 15.0f, 3.4f, 1.10f, 1.4f },  // L_FOREARM
    { 0, 0, 0, 0, 17.0f, 3.8f, 0.80f, 1.1f },  // L_HAND
    { 0, 0, 0, 0, 13.0f, 3.0f, 1.15f, 1.4f },  // R_SHOULDER
    { 0, 0, 0, 0, 15.0f, 3.4f, 1.10f, 1.4f },  // R_FOREARM
    { 0, 0, 0, 0, 17.0f, 3.8f, 0.80f, 1.1f },  // R_HAND
    {},                                     // SHEATH
    { 0, 0, 0, 0, 24.0f, 5.0f, 0.45f, 0.6f },  // TORSO
};

float sBlend = 0.0f;      // 0 = pure animation, 1 = full ragdoll offsets
float sEnergy = 0.0f;     // remaining flail energy, decays on the ground
bool sWasDamaged = false;
// Queued explicit impact (bonk / hard landing) from gameplay logic,
// consumed by the next Ragdoll_Update. Expires so a stale queue cannot
// fire after a cutscene/transition.
float sPendingStrength = 0.0f;
float sPendingDirX = 0.0f;
float sPendingDirZ = 0.0f;
int sPendingTtl = 0;
int sImpulseCooldown = 0; // suppresses the landing heuristic right after an explicit/damage impulse

// Default ON: this is a headline ReDemake feature on this branch, and a
// default-off toggle made it look broken (roll bonk did nothing). The
// menu checkbox uses the same default; turning it off stores 0 and is
// honoured everywhere below.
bool RagdollEnabled() {
    return CVarGetInteger(CVAR_RAGDOLL, 1) != 0;
}
bool sWasAirborne = false;
float sPrevVelY = 0.0f;
uint32_t sRng = 0x2545F491u;

float RandSigned() {
    sRng = sRng * 1664525u + 1013904223u;
    return ((sRng >> 9) & 0x7FFF) / 16383.5f - 1.0f;
}

void Impulse(float strength, float dirX, float dirZ) {
    for (int i = 0; i < kJointCount; i++) {
        Joint& j = sJoints[i];
        if (j.stiffness <= 0.0f) {
            continue;
        }
        // Directional throw plus per-joint scatter: limbs lag and flail
        // instead of rotating as one rigid pose.
        j.velX += (dirX * 2.2f + RandSigned() * 2.6f) * strength * j.impulseScale;
        j.velZ += (dirZ * 2.2f + RandSigned() * 2.6f) * strength * j.impulseScale;
    }
    sEnergy = std::min(1.5f, sEnergy + strength);
}

} // namespace

extern "C" void Ragdoll_TriggerImpact(Player* player, f32 strength, s16 yaw) {
    if (player == nullptr || !RagdollEnabled() || strength <= 0.0f) {
        return;
    }
    const float strengthScale =
        std::clamp(CVarGetInteger(CVAR_RAGDOLL_STRENGTH, 100), 10, 200) / 100.0f;
    const float dir = yaw * (3.14159265f / 32768.0f);
    // Keep the strongest queued impact if two land in the same frame.
    if (strength * strengthScale >= sPendingStrength) {
        sPendingStrength = std::clamp(strength, 0.1f, 1.3f) * strengthScale;
        sPendingDirX = std::sin(dir);
        sPendingDirZ = std::cos(dir);
    }
    sPendingTtl = 10;
}

extern "C" void Ragdoll_TriggerBonk(Player* player, f32 speed) {
    if (player == nullptr) {
        return;
    }
    // Vanilla bonk needs roll speed >= 7; scale the throw with impact
    // speed and fling limbs toward the wall Link just hit (his facing).
    const float strength = std::clamp(0.55f + (speed - 7.0f) * 0.09f, 0.55f, 1.15f);
    Ragdoll_TriggerImpact(player, strength, player->actor.shape.rot.y);
}

extern "C" void Ragdoll_Update(Player* player) {
    if (player == nullptr || !RagdollEnabled()) {
        sBlend = 0.0f;
        sEnergy = 0.0f;
        sWasDamaged = false;
        sPendingStrength = 0.0f;
        sPendingTtl = 0;
        sImpulseCooldown = 0;
        return;
    }

    const float strength = std::clamp(CVarGetInteger(CVAR_RAGDOLL_STRENGTH, 100), 10, 200) / 100.0f;
    const u32 flags = player->stateFlags1;
    const bool damaged = (flags & PLAYER_STATE1_DAMAGED) != 0;
    const bool airborne = (flags & (PLAYER_STATE1_FREEFALL | PLAYER_STATE1_JUMPING)) != 0 ||
                          player->actor.velocity.y < -4.0f;
    const bool excluded = (flags & (PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_ON_HORSE |
                                    PLAYER_STATE1_IN_WATER | PLAYER_STATE1_CLIMBING_LADDER)) != 0;

    if (sImpulseCooldown > 0) {
        sImpulseCooldown--;
    }
    if (!excluded) {
        // Explicit impact queued by gameplay logic: roll bonk (sets
        // neither DAMAGED nor knockbackSpeed, so it is invisible to the
        // polling below) and hard-fall landing (func_80843E64).
        if (sPendingTtl > 0 && sPendingStrength > 0.0f) {
            Impulse(sPendingStrength, sPendingDirX, sPendingDirZ);
            sImpulseCooldown = 8;
            sPendingStrength = 0.0f;
            sPendingTtl = 0;
        }
        // Enemy knockback / hit: rising edge of DAMAGED only. The old
        // level-triggered `knockbackSpeed > 2` clause re-fired every
        // draw while the field stayed set (it is not cleared by the
        // hit response), pinning the flail on; magnitude still reads it.
        if (damaged && !sWasDamaged) {
            const s16 yaw = (player->knockbackType != 0 /* PLAYER_KNOCKBACK_NONE */)
                                ? player->knockbackRot
                                : player->actor.shape.rot.y;
            float dir = yaw * (3.14159265f / 32768.0f);
            float mag = std::clamp(0.45f + player->knockbackSpeed * 0.10f, 0.45f, 1.2f) * strength;
            Impulse(mag, std::sin(dir), std::cos(dir));
            sImpulseCooldown = 8;
        }
        // Hard fall: a long freefall loosens the limbs on the way down.
        // The landing itself is triggered explicitly from
        // func_80843E64 (fallDistance >= 400); this velocity heuristic
        // is only a fallback for hard landings below that tier, and is
        // suppressed briefly after an explicit/damage impulse so the
        // two do not stack into a double throw.
        if (airborne && player->fallDistance > 260) {
            sEnergy = std::min(1.2f, sEnergy + 0.03f * strength);
        }
        if (!airborne && sWasAirborne && sPrevVelY < -11.0f && sImpulseCooldown == 0) {
            Impulse(std::clamp((-sPrevVelY - 8.0f) * 0.07f, 0.25f, 1.1f) * strength, RandSigned() * 0.4f, 1.0f);
            sImpulseCooldown = 8;
        }
    }
    if (sPendingTtl > 0 && --sPendingTtl == 0) {
        sPendingStrength = 0.0f; // expired (e.g. queued into a cutscene)
    }
    sWasDamaged = damaged;
    sWasAirborne = airborne;
    sPrevVelY = player->actor.velocity.y;

    // Blend in fast while energy lasts, settle back to the animation.
    const float target = excluded ? 0.0f : std::clamp(sEnergy, 0.0f, 1.0f);
    sBlend += (target - sBlend) * (target > sBlend ? 0.45f : 0.10f);
    if (!airborne && !damaged) {
        sEnergy *= 0.90f; // ground contact bleeds energy, like friction
    } else {
        sEnergy *= 0.985f;
    }
    if (sEnergy < 0.01f && sBlend < 0.01f) {
        sBlend = 0.0f;
        for (auto& j : sJoints) {
            j.angleX = j.angleZ = j.velX = j.velZ = 0.0f;
        }
        return;
    }

    // Semi-implicit Euler at the game's 20 fps logic rate, sub-stepped so
    // the stiff waist/torso springs stay stable.
    const float dt = 1.0f / 20.0f;
    const int subSteps = 4;
    const float h = dt / subSteps;
    for (int step = 0; step < subSteps; step++) {
        for (int i = 0; i < kJointCount; i++) {
            Joint& j = sJoints[i];
            if (j.stiffness <= 0.0f) {
                continue;
            }
            // Gravity torque while airborne pulls limbs downward; on the
            // ground the spring wins and the pose recovers.
            float grav = airborne ? 3.2f * j.impulseScale : 0.0f;
            j.velX += (-j.stiffness * j.angleX - j.damping * j.velX + grav) * h;
            j.velZ += (-j.stiffness * j.angleZ - j.damping * j.velZ) * h;
            j.angleX = std::clamp(j.angleX + j.velX * h, -j.limit, j.limit);
            j.angleZ = std::clamp(j.angleZ + j.velZ * h, -j.limit, j.limit);
        }
    }
}

extern "C" void Ragdoll_ApplyLimb(Player* player, s32 limbIndex, Vec3s* rot) {
    if (player == nullptr || rot == nullptr || sBlend <= 0.005f || limbIndex < 0 || limbIndex >= kJointCount) {
        return;
    }
    const Joint& j = sJoints[limbIndex];
    if (j.stiffness <= 0.0f) {
        return;
    }
    const float toBinang = 32768.0f / 3.14159265f;
    rot->x = (s16)(rot->x + (s32)(j.angleX * sBlend * toBinang));
    rot->z = (s16)(rot->z + (s32)(j.angleZ * sBlend * toBinang));
}
