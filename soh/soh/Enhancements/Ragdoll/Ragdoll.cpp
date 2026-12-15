#include <libultraship/bridge.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include "Ragdoll.h"

extern "C" {
#include "macros.h"
}

// NOTE: the toggle key is RagdollFull, not the old Ragdoll. The first
// shipped build defaulted the old key OFF, so existing configs may carry
// a stored 0 for it; reusing that key would keep the feature silently
// dead for exactly the users who already tested it. The menu label is
// unchanged ("Enable Ragdoll", default ON); turning it off stores 0
// under the new key and is honoured everywhere below.
#define CVAR_RAGDOLL CVAR_ENHANCEMENT("RagdollFull") // default ON (see RagdollEnabled)
#define CVAR_RAGDOLL_STRENGTH CVAR_ENHANCEMENT("RagdollStrength") // percent, default 100

namespace {

// One simulated joint: two angular offsets (radians) with spring-damper
// dynamics toward the animated pose. Limb rot axes on the player
// skeleton: rot.z is pitch (forward/back - head pitch and sprint elbow
// bend both write rot.z), rot.x is roll (side-to-side). Loose joints
// (arms, head) get soft springs and big limits; waist/torso are stiffer
// so the body still reads as one body instead of exploding apart, but
// the ROOT collapse (below) is what sells the ragdoll - the previous
// version had no root motion and only reached ~30 degrees of shoulder
// offset for ~0.35s, which was indistinguishable from the vanilla
// bonk/knockback animation.
struct Joint {
    float angleX = 0.0f; // roll offset  -> rot.x
    float angleZ = 0.0f; // pitch offset -> rot.z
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
    {},                                     // ROOT (handled by Ragdoll_ApplyRoot)
    { 0, 0, 0, 0, 13.0f, 3.2f, 0.65f, 0.7f },  // WAIST
    { 0, 0, 0, 0, 12.0f, 3.0f, 0.60f, 0.7f },  // LOWER
    { 0, 0, 0, 0, 8.0f, 2.2f, 1.15f, 1.2f },   // R_THIGH
    { 0, 0, 0, 0, 9.0f, 2.4f, 1.35f, 1.3f },   // R_SHIN
    { 0, 0, 0, 0, 10.0f, 2.6f, 0.95f, 1.0f },  // R_FOOT
    { 0, 0, 0, 0, 8.0f, 2.2f, 1.15f, 1.2f },   // L_THIGH
    { 0, 0, 0, 0, 9.0f, 2.4f, 1.35f, 1.3f },   // L_SHIN
    { 0, 0, 0, 0, 10.0f, 2.6f, 0.95f, 1.0f },  // L_FOOT
    { 0, 0, 0, 0, 11.0f, 3.0f, 0.80f, 0.9f },  // UPPER
    { 0, 0, 0, 0, 7.0f, 2.0f, 1.00f, 1.5f },   // HEAD
    { 0, 0, 0, 0, 6.0f, 1.8f, 1.20f, 1.6f },   // HAT
    {},                                     // COLLAR
    { 0, 0, 0, 0, 6.5f, 1.9f, 1.50f, 1.35f },   // L_SHOULDER
    { 0, 0, 0, 0, 7.5f, 2.1f, 1.45f, 1.35f },   // L_FOREARM
    { 0, 0, 0, 0, 8.5f, 2.4f, 1.10f, 1.4f },   // L_HAND
    { 0, 0, 0, 0, 6.5f, 1.9f, 1.50f, 1.35f },   // R_SHOULDER
    { 0, 0, 0, 0, 7.5f, 2.1f, 1.45f, 1.35f },   // R_FOREARM
    { 0, 0, 0, 0, 8.5f, 2.4f, 1.10f, 1.4f },   // R_HAND
    {},                                     // SHEATH
    { 0, 0, 0, 0, 12.0f, 3.0f, 0.65f, 0.8f },   // TORSO
};

// Envelope state, in real seconds. The old version decayed energy per
// DRAW with a fixed 1/20s step, so at 30-60fps (interpolation) the whole
// flail was over in a fraction of a second. Wall-clock dt makes the
// collapse last the same ~1.0-1.4s at any draw rate; dt is clamped so
// returning from pause/a hitch cannot teleport the pose.
float sEnvelope = 0.0f;     // 0 = pure animation, 1 = full collapse
float sActiveFor = 0.0f;    // seconds since the impulse that started this collapse
float sDuration = 0.0f;     // total collapse length in seconds
float sRootPitch = 0.0f;    // target root pitch (rad, + = thrown forward)
float sRootRoll = 0.0f;     // target root roll (rad, + = thrown to Link's side)
float sRootDrop = 0.0f;     // target root drop, model units (child Link is scaled 0.64 by the caller)
bool sWasDamaged = false;
bool sWasAirborne = false;
float sPrevVelY = 0.0f;
uint32_t sRng = 0x2545F491u;
std::chrono::steady_clock::time_point sLastDraw{};
bool sHaveLastDraw = false;

// Queued explicit impact (bonk / hard landing) from gameplay logic,
// consumed by the next Ragdoll_Update. Expires so a stale queue cannot
// fire after a cutscene/transition.
float sPendingStrength = 0.0f;
s16 sPendingYaw = 0; // absolute binang direction the body is thrown toward
float sPendingTtl = 0.0f;
float sImpulseCooldown = 0.0f; // suppresses the landing heuristic right after an explicit/damage impulse

bool RagdollEnabled() {
    return CVarGetInteger(CVAR_RAGDOLL, 1) != 0;
}

float RandSigned() {
    sRng = sRng * 1664525u + 1013904223u;
    return ((sRng >> 9) & 0x7FFF) / 16383.5f - 1.0f;
}

float StrengthScale() {
    return std::clamp(CVarGetInteger(CVAR_RAGDOLL_STRENGTH, 100), 10, 200) / 100.0f;
}

// Start (or restart/strengthen) a full-body collapse. yaw is the
// absolute binang direction the body is thrown toward; it is resolved
// against Link's current facing so a backward throw pitches him onto
// his back, a forward throw crumples him face-first, and a side throw
// rolls him sideways.
void Impulse(Player* player, float strength, s16 yaw) {
    const float rel = (s16)(yaw - player->actor.shape.rot.y) * (3.14159265f / 32768.0f);
    const float forward = std::cos(rel); // +1 thrown forward, -1 thrown backward
    const float side = std::sin(rel);    // +1 thrown to one side, -1 to the other

    for (int i = 0; i < kJointCount; i++) {
        Joint& j = sJoints[i];
        if (j.stiffness <= 0.0f) {
            continue;
        }
        // Directional throw plus per-joint scatter: limbs lag and flail
        // instead of rotating as one rigid pose. Pitch (velZ) follows
        // the forward/back throw, roll (velX) the sideways throw.
        j.velZ += (forward * 3.6f + RandSigned() * 3.2f) * strength * j.impulseScale;
        j.velX += (side * 3.6f + RandSigned() * 3.2f) * strength * j.impulseScale;
    }

    // Root collapse targets. ~0.9 rad (52 deg) of pitch at strength 1
    // plus a model-unit drop is what makes this read as a body going
    // limp rather than a limb wiggle; the envelope eases it in/out.
    sRootPitch = std::clamp(forward, -1.0f, 1.0f) * 0.90f * strength;
    sRootRoll = std::clamp(side, -1.0f, 1.0f) * 0.75f * strength;
    sRootDrop = 1500.0f * strength;
    sActiveFor = 0.0f;
    sDuration = std::clamp(0.85f + 0.45f * strength, 0.9f, 1.45f);
    sImpulseCooldown = 0.4f;
}

void Reset() {
    sEnvelope = 0.0f;
    sActiveFor = 0.0f;
    sDuration = 0.0f;
    sRootPitch = sRootRoll = sRootDrop = 0.0f;
    sPendingStrength = 0.0f;
    sPendingTtl = 0.0f;
    sImpulseCooldown = 0.0f;
    sWasDamaged = false;
    sWasAirborne = false;
    sPrevVelY = 0.0f;
    for (auto& j : sJoints) {
        j.angleX = j.angleZ = j.velX = j.velZ = 0.0f;
    }
}

} // namespace

extern "C" void Ragdoll_TriggerImpact(Player* player, f32 strength, s16 yaw) {
    if (player == nullptr || !RagdollEnabled() || strength <= 0.0f) {
        return;
    }
    // Keep the strongest queued impact if two land in the same frame.
    const float scaled = std::clamp(strength, 0.1f, 1.3f) * StrengthScale();
    if (scaled >= sPendingStrength) {
        sPendingStrength = scaled;
        sPendingYaw = yaw;
    }
    sPendingTtl = 0.5f;
}

extern "C" void Ragdoll_TriggerBonk(Player* player, f32 speed) {
    if (player == nullptr) {
        return;
    }
    // Vanilla bonk needs roll speed >= 7; scale the collapse with impact
    // speed. The body recoils AWAY from the wall, so the throw direction
    // is opposite Link's facing (backward pitch onto his back), not
    // toward the wall as the old limb-only version had it.
    const float strength = std::clamp(0.85f + (speed - 7.0f) * 0.10f, 0.85f, 1.30f);
    Ragdoll_TriggerImpact(player, strength, (s16)(player->actor.shape.rot.y + 0x8000));
}

extern "C" void Ragdoll_Update(Player* player) {
    if (player == nullptr || !RagdollEnabled()) {
        Reset();
        sHaveLastDraw = false;
        return;
    }

    // Real elapsed time since the last gameplay draw, clamped. This is
    // the fix for the flail shrinking at high draw rates: the old code
    // stepped a fixed 1/20s and decayed energy per draw.
    const auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 20.0f;
    if (sHaveLastDraw) {
        dt = std::chrono::duration<float>(now - sLastDraw).count();
    }
    sLastDraw = now;
    sHaveLastDraw = true;
    dt = std::clamp(dt, 1.0f / 240.0f, 1.0f / 10.0f);

    const u32 flags = player->stateFlags1;
    const bool damaged = (flags & PLAYER_STATE1_DAMAGED) != 0;
    const bool airborne = (flags & (PLAYER_STATE1_FREEFALL | PLAYER_STATE1_JUMPING)) != 0 ||
                          player->actor.velocity.y < -4.0f;
    const bool excluded = (flags & (PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_ON_HORSE |
                                    PLAYER_STATE1_IN_WATER | PLAYER_STATE1_CLIMBING_LADDER)) != 0;

    if (sImpulseCooldown > 0.0f) {
        sImpulseCooldown -= dt;
    }
    if (!excluded) {
        // Explicit impact queued by gameplay logic: roll bonk (sets
        // neither DAMAGED nor knockbackSpeed, so it is invisible to the
        // polling below) and hard-fall landing (func_80843E64).
        if (sPendingTtl > 0.0f && sPendingStrength > 0.0f) {
            Impulse(player, sPendingStrength, sPendingYaw);
            sPendingStrength = 0.0f;
            sPendingTtl = 0.0f;
        }
        // Enemy knockback / hit: rising edge of DAMAGED only. A
        // level-triggered knockbackSpeed clause would re-fire every
        // draw while the field stays set (the hit response does not
        // clear it), pinning the collapse on; magnitude still reads it.
        if (damaged && !sWasDamaged) {
            const s16 yaw = (player->knockbackType != 0 /* PLAYER_KNOCKBACK_NONE */)
                                ? player->knockbackRot
                                : player->actor.shape.rot.y;
            const float mag = std::clamp(0.70f + player->knockbackSpeed * 0.12f, 0.70f, 1.30f) * StrengthScale();
            Impulse(player, mag, yaw);
        }
        // Hard fall fallback for landings below the explicit
        // fallDistance >= 400 trigger in func_80843E64, suppressed
        // briefly after an explicit/damage impulse so the two do not
        // stack into a double throw.
        if (!airborne && sWasAirborne && sPrevVelY < -11.0f && sImpulseCooldown <= 0.0f) {
            Impulse(player, std::clamp((-sPrevVelY - 8.0f) * 0.09f, 0.45f, 1.15f) * StrengthScale(),
                    player->actor.shape.rot.y);
        }
    }
    if (sPendingTtl > 0.0f) {
        sPendingTtl -= dt;
        if (sPendingTtl <= 0.0f) {
            sPendingStrength = 0.0f; // expired (e.g. queued into a cutscene)
        }
    }
    sWasDamaged = damaged;
    sWasAirborne = airborne;
    sPrevVelY = player->actor.velocity.y;

    // Envelope: fast attack (~80ms, the hit), hold, then a smooth
    // release over the last 45% so Link gets back up into the animation
    // instead of snapping. Excluded states force a quick release.
    if (sDuration > 0.0f) {
        sActiveFor += dt;
        const float t = sActiveFor / sDuration;
        if (t >= 1.0f || excluded) {
            sEnvelope = std::max(0.0f, sEnvelope - dt * 6.0f);
            if (sEnvelope <= 0.0f) {
                Reset();
                return;
            }
        } else if (t < 0.08f) {
            sEnvelope = t / 0.08f;
        } else if (t < 0.55f) {
            sEnvelope = 1.0f;
        } else {
            const float r = (t - 0.55f) / 0.45f;
            sEnvelope = 1.0f - r * r * (3.0f - 2.0f * r); // smoothstep out
        }
    } else {
        sEnvelope = 0.0f;
        return;
    }

    // Semi-implicit Euler with real dt, sub-stepped so the stiff
    // waist/torso springs stay stable at low draw rates.
    const int subSteps = 4;
    const float h = dt / subSteps;
    for (int step = 0; step < subSteps; step++) {
        for (int i = 0; i < kJointCount; i++) {
            Joint& j = sJoints[i];
            if (j.stiffness <= 0.0f) {
                continue;
            }
            // Gravity torque while airborne pulls limbs downward; on
            // the ground the spring wins and the pose recovers.
            const float grav = airborne ? 4.0f * j.impulseScale : 0.0f;
            j.velZ += (-j.stiffness * j.angleZ - j.damping * j.velZ + grav) * h;
            j.velX += (-j.stiffness * j.angleX - j.damping * j.velX) * h;
            j.angleZ = std::clamp(j.angleZ + j.velZ * h, -j.limit, j.limit);
            j.angleX = std::clamp(j.angleX + j.velX * h, -j.limit, j.limit);
        }
    }
}

extern "C" void Ragdoll_ApplyRoot(Player* player, Vec3f* pos, Vec3s* rot) {
    if (player == nullptr || pos == nullptr || rot == nullptr || sEnvelope <= 0.005f) {
        return;
    }
    // Whole-body collapse: pitch/roll the root toward the throw and
    // drop it, with a small decaying bounce so the landing reads as
    // weight hitting the ground. pos is in model units and the caller
    // scales child Link's pos by 0.64 after this, so one drop value
    // serves both ages. rot.z = pitch, rot.x = roll (see Joint).
    const float bounce = std::sin(sActiveFor * 18.0f) * std::exp(-sActiveFor * 5.0f) * 0.10f;
    const float toBinang = 32768.0f / 3.14159265f;
    rot->z = (s16)(rot->z + (s32)((sRootPitch + bounce) * sEnvelope * toBinang));
    rot->x = (s16)(rot->x + (s32)(sRootRoll * sEnvelope * toBinang));
    pos->y -= sRootDrop * sEnvelope;
}

extern "C" void Ragdoll_ApplyLimb(Player* player, s32 limbIndex, Vec3s* rot) {
    if (player == nullptr || rot == nullptr || sEnvelope <= 0.005f || limbIndex < 0 || limbIndex >= kJointCount) {
        return;
    }
    const Joint& j = sJoints[limbIndex];
    if (j.stiffness <= 0.0f) {
        return;
    }
    const float toBinang = 32768.0f / 3.14159265f;
    rot->x = (s16)(rot->x + (s32)(j.angleX * sEnvelope * toBinang));
    rot->z = (s16)(rot->z + (s32)(j.angleZ * sEnvelope * toBinang));
}
