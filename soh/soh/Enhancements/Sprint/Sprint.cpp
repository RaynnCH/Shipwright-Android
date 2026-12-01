#include <libultraship/bridge.h>
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/OTRGlobals.h"
#include "soh/ShipInit.hpp"
#include "Sprint.h"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
void Player_Action_Roll(Player* player, PlayState* play);
}

#define CVAR_SPRINT CVAR_ENHANCEMENT("Sprint")
#define CVAR_SPRINT_MODE CVAR_ENHANCEMENT("SprintMode") // 0 = toggle, 1 = hold, 2 = hold A after a roll
// Settings (Addon Gameplay > Sprint). Defaults reproduce the previous fixed behaviour.
#define CVAR_SPRINT_SPEED CVAR_ENHANCEMENT("SprintSpeed")                   // top speed, percent (default 130)
#define CVAR_SPRINT_SENSITIVITY CVAR_ENHANCEMENT("SprintSensitivity")       // stick push needed to start, percent
#define CVAR_SPRINT_STAMINA CVAR_ENHANCEMENT("SprintStamina")               // sprint uses stamina
#define CVAR_SPRINT_STAMINA_SEC CVAR_ENHANCEMENT("SprintStaminaSeconds")    // full stamina lasts this long
#define CVAR_SPRINT_RECOVER_SEC CVAR_ENHANCEMENT("SprintStaminaRecovery")   // seconds to refill from empty
#define CVAR_SPRINT_BAR CVAR_ENHANCEMENT("SprintStaminaBar")                // show the stamina bar
#define CVAR_SPRINT_CAMERA CVAR_ENHANCEMENT("SprintCamera")                 // widen the field of view
#define CVAR_SPRINT_FOV CVAR_ENHANCEMENT("SprintFovBoost")                  // degrees added at full sprint
#define CVAR_SPRINT_STEPS CVAR_ENHANCEMENT("SprintStepSound")               // footstep intensity, percent
#define CVAR_SPRINT_SURFACE CVAR_ENHANCEMENT("SprintSurfaceDust")           // dust colour follows the floor
#define CVAR_SPRINT_SLOPE CVAR_ENHANCEMENT("SprintSlope")                   // uphill slows, downhill speeds up
#define CVAR_SPRINT_WINDUP CVAR_ENHANCEMENT("SprintWindUp")                 // frames to reach top speed (default 10)
#define CVAR_SPRINT_WINDDOWN CVAR_ENHANCEMENT("SprintWindDown")             // frames to slow back down (default 5)
#define CVAR_SPRINT_POSE CVAR_ENHANCEMENT("SprintPose")                     // lean + wider arm/leg swing
#define CVAR_SPRINT_POSE_STRENGTH CVAR_ENHANCEMENT("SprintPoseIntensity")   // pose strength, percent
#define CVAR_SPRINT_DUST CVAR_ENHANCEMENT("SprintDust")                     // kicked-up dust
#define CVAR_SPRINT_DUST_AMOUNT CVAR_ENHANCEMENT("SprintDustAmount")        // 0 light, 1 normal, 2 heavy
#define CVAR_SPRINT_BLOCK_TARGET CVAR_ENHANCEMENT("SprintBlockTarget")      // no sprint while Z-targeting
#define CVAR_SPRINT_BLOCK_SHIELD CVAR_ENHANCEMENT("SprintBlockShield")      // no sprint with the shield raised
#define CVAR_SPRINT_BLOCK_CARRY CVAR_ENHANCEMENT("SprintBlockCarry")        // no sprint while carrying an object

constexpr float kRunSpeedRef = 9.0f;       // reference top run speed used for the start threshold
constexpr float kGameFps = 20.0f;          // the player update runs at the game's 20 Hz tick

static bool sToggled = false;
static bool sRolledHeld = false; // mode 2: A was held through a roll
static bool sActive = false;
static int sStillFrames = 0;
static int sDustTimer = 0;
static float sRamp = 0.0f; // 0..1 wind-up toward full sprint speed
static float sStamina = 1.0f; // 0..1
static bool sExhausted = false; // ran out of stamina: sprint stays off until it has recovered a bit
static float sSlope = 1.0f; // smoothed slope speed factor

static bool SprintEnabled() {
    return CVarGetInteger(CVAR_SPRINT, 0) != 0;
}

static void ClearSprint() {
    sToggled = false;
    sRolledHeld = false;
    sActive = false;
    sStillFrames = 0;
    sDustTimer = 0;
    sRamp = 0.0f;
    sSlope = 1.0f;
}

static bool CanSprintNow(Player* player) {
    constexpr u32 blocked = PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_CLIMBING_LEDGE |
                            PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_TALKING |
                            PLAYER_STATE1_IN_CUTSCENE;
    u32 extra = 0;
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_TARGET, 0)) {
        extra |= PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL;
    }
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_SHIELD, 0)) {
        extra |= PLAYER_STATE1_SHIELDING;
    }
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_CARRY, 0)) {
        extra |= PLAYER_STATE1_CARRYING_ACTOR;
    }
    return (player->stateFlags1 & (blocked | extra)) == 0 && player->currentBoots != PLAYER_BOOTS_IRON &&
           (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
}


// Speed factor from the ground's slope along the direction Link runs: uphill slows, downhill speeds up a little.
static float SlopeTarget(Player* player) {
    CollisionPoly* poly = player->actor.floorPoly;
    if (poly == nullptr || !CVarGetInteger(CVAR_SPRINT_SLOPE, 1)) {
        return 1.0f;
    }
    float nx = COLPOLY_GET_NORMAL(poly->normal.x);
    float ny = COLPOLY_GET_NORMAL(poly->normal.y);
    float nz = COLPOLY_GET_NORMAL(poly->normal.z);
    if (ny < 0.3f) {
        return 1.0f;
    }
    s16 yaw = player->actor.world.rot.y;
    float grade = -(nx * Math_SinS(yaw) + nz * Math_CosS(yaw)) / ny; // > 0 when the ground rises ahead
    return std::clamp(1.0f - grade * 0.5f, 0.75f, 1.15f);
}

// Dust colour from the floor's sound type (the same value the footsteps use).
static void DustColors(Player* player, Color_RGBA8* prim, Color_RGBA8* env) {
    *prim = { 255, 255, 255, 255 };
    *env = { 170, 130, 90, 255 }; // dirt (default, same as the game's own dust)
    if (!CVarGetInteger(CVAR_SPRINT_SURFACE, 1)) {
        return;
    }
    switch (player->floorSfxOffset) {
        case 1: // sand
            *prim = { 255, 245, 210, 255 };
            *env = { 215, 190, 120, 255 };
            break;
        case 2: // stone
            *prim = { 235, 235, 235, 255 };
            *env = { 140, 140, 150, 255 };
            break;
        case 6: // tall grass
        case 8: // grass
            *prim = { 225, 255, 200, 255 };
            *env = { 90, 140, 70, 255 };
            break;
        case 12: // ice / snow
            *prim = { 255, 255, 255, 255 };
            *env = { 190, 215, 240, 255 };
            break;
        default:
            break;
    }
}

static void UpdateSprint() {
    if (gPlayState == nullptr || !SprintEnabled()) {
        ClearSprint();
        return;
    }
    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];
    const bool held = CHECK_BTN_ALL(input->cur.button, BTN_CUSTOM_SPRINT);
    const bool pressed = CHECK_BTN_ALL(input->press.button, BTN_CUSTOM_SPRINT);
    // "Stick sensitivity": how fast Link must already be moving (as a share of a full run) before sprint starts.
    const float startSpeed = std::clamp(CVarGetInteger(CVAR_SPRINT_SENSITIVITY, 35), 10, 90) / 100.0f * kRunSpeedRef;
    const bool moving = player->linearVelocity > startSpeed;
    const bool allowed = CanSprintNow(player);

    if (CVarGetInteger(CVAR_SPRINT_MODE, 0) == 2) {
        // Same button as the roll (A): roll as usual, keep A held and Link keeps going as a sprint.
        const bool aHeld = CHECK_BTN_ALL(input->cur.button, BTN_A);
        if (aHeld && player->actionFunc == Player_Action_Roll) {
            sRolledHeld = true;
        }
        if (!aHeld || !allowed) {
            sRolledHeld = false;
        }
        sActive = sRolledHeld && moving && allowed;
    } else if (CVarGetInteger(CVAR_SPRINT_MODE, 0) == 1) {
        sActive = held && moving && allowed;
    } else {
        if (pressed) {
            sToggled = !sToggled;
        }
        // Toggle ends when Link stops for a moment or can no longer sprint (water, ladders, talking...).
        sStillFrames = moving ? 0 : sStillFrames + 1;
        if (!allowed || sStillFrames > 10) {
            sToggled = false;
        }
        sActive = sToggled && moving && allowed;
    }

    // Stamina: drains while sprinting, refills otherwise. At zero sprint stops until a third has recovered.
    if (CVarGetInteger(CVAR_SPRINT_STAMINA, 0)) {
        const float drain = 1.0f / (std::max(1, CVarGetInteger(CVAR_SPRINT_STAMINA_SEC, 8)) * kGameFps);
        const float refill = 1.0f / (std::max(1, CVarGetInteger(CVAR_SPRINT_RECOVER_SEC, 5)) * kGameFps);
        if (sExhausted && sStamina >= 0.33f) {
            sExhausted = false;
        }
        if (sExhausted) {
            sActive = false;
            sToggled = false;
            sRolledHeld = false;
        }
        sStamina = sActive ? std::max(0.0f, sStamina - drain) : std::min(1.0f, sStamina + refill);
        if (sStamina <= 0.0f) {
            sExhausted = true;
            sActive = false;
            sToggled = false;
            sRolledHeld = false;
        }
    } else {
        sStamina = 1.0f;
        sExhausted = false;
    }

    // Ease into the sprint instead of snapping to speed; ease back out when it ends.
    {
        // 0 frames means "no easing": jump straight to the end value.
        const int upFrames = std::clamp(CVarGetInteger(CVAR_SPRINT_WINDUP, 10), 0, 30);
        const int downFrames = std::clamp(CVarGetInteger(CVAR_SPRINT_WINDDOWN, 5), 0, 30);
        if (sActive) {
            sRamp = upFrames == 0 ? 1.0f : std::min(1.0f, sRamp + 1.0f / upFrames);
        } else {
            sRamp = downFrames == 0 ? 0.0f : std::max(0.0f, sRamp - 1.0f / downFrames);
        }
    }
    sSlope += (SlopeTarget(player) - sSlope) * 0.2f;

    if (sActive && CVarGetInteger(CVAR_SPRINT_DUST, 1)) {
        // Kicked-up dust at the feet, a few frames apart, like the run-dust used when stopping.
        if (--sDustTimer <= 0) {
            static const int kDustInterval[] = { 7, 4, 2 }; // light, normal, heavy
            sDustTimer = kDustInterval[std::clamp(CVarGetInteger(CVAR_SPRINT_DUST_AMOUNT, 1), 0, 2)];
            Vec3f vel = { 0.0f, 0.5f, 0.0f };
            Vec3f accel = { 0.0f, 0.1f, 0.0f };
            Vec3f* foot = &player->actor.shape.feetPos[(gPlayState->gameplayFrames & 4) ? FOOT_LEFT : FOOT_RIGHT];
            Vec3f pos = *foot;
            Color_RGBA8 prim, env;
            DustColors(player, &prim, &env);
            EffectSsDust_Spawn(gPlayState, 5, &pos, &vel, &accel, &prim, &env, 60, 25, 10, 0);
        }
    } else {
        sDustTimer = 0;
    }
}

extern "C" float Sprint_GetRunFactor(Player* player) {
    if (sRamp <= 0.0f || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    const float t = sRamp * sRamp * (3.0f - 2.0f * sRamp); // smoothstep
    const float top = std::clamp(CVarGetInteger(CVAR_SPRINT_SPEED, 130), 100, 200) / 100.0f;
    return (1.0f + (top - 1.0f) * t) * (1.0f + (sSlope - 1.0f) * t);
}

// Field of view added to the main camera while sprinting (eases in and out with the sprint pose).
extern "C" float Sprint_GetFovBoost(void) {
    if (!CVarGetInteger(CVAR_SPRINT_CAMERA, 1) || sRamp <= 0.0f) {
        return 0.0f;
    }
    const float t = sRamp * sRamp * (3.0f - 2.0f * sRamp);
    return t * std::clamp(CVarGetInteger(CVAR_SPRINT_FOV, 6), 0, 15);
}

// Multiplier for the footstep sound's speed input: sprinting steps sound faster and heavier.
extern "C" float Sprint_GetStepFactor(Player* player) {
    if (sRamp <= 0.0f || gPlayState == nullptr || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    return 1.0f + (CVarGetInteger(CVAR_SPRINT_STEPS, 25) / 100.0f) * sRamp;
}

// Small stamina bar at the top centre, only while stamina is in use and not full.
extern "C" void Sprint_DrawStaminaBar(void) {
    if (!SprintEnabled() || !CVarGetInteger(CVAR_SPRINT_STAMINA, 0) || !CVarGetInteger(CVAR_SPRINT_BAR, 1) ||
        gPlayState == nullptr || sStamina >= 0.999f) {
        return;
    }
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    const float w = size.x * 0.18f, h = std::max(6.0f, size.y * 0.012f);
    const float x = (size.x - w) * 0.5f, y = size.y * 0.075f;
    const ImU32 fill = sExhausted ? IM_COL32(220, 70, 60, 230)
                                  : (sStamina < 0.3f ? IM_COL32(230, 170, 50, 230) : IM_COL32(90, 210, 90, 230));
    dl->AddRectFilled(ImVec2(x - 2, y - 2), ImVec2(x + w + 2, y + h + 2), IM_COL32(0, 0, 0, 150), 4.0f);
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w * sStamina, y + h), fill, 3.0f);
}

extern "C" float Sprint_GetPose(Player* player) {
    if (sRamp <= 0.0f || gPlayState == nullptr || player != GET_PLAYER(gPlayState) ||
        !CVarGetInteger(CVAR_SPRINT_POSE, 1)) {
        return 0.0f;
    }
    return sRamp * sRamp * (3.0f - 2.0f * sRamp) * (std::clamp(CVarGetInteger(CVAR_SPRINT_POSE_STRENGTH, 100), 25, 150) / 100.0f);
}

extern "C" float Sprint_GetAnimFactor(Player* player) {
    if (sRamp <= 0.0f || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    // Run playback already scales with velocity. Like Dawnlight, play the run cycle at only half the speed bonus
    // (130% movement -> 115% playback) so the stride does not look sped up; divide out the velocity scaling.
    float run = Sprint_GetRunFactor(player);
    return (1.0f + (run - 1.0f) * 0.5f) / run;
}

static void RegisterSprint() {
    ClearSprint();
    COND_HOOK(OnPlayerUpdate, SprintEnabled(), UpdateSprint);
    COND_HOOK(OnPlayDestroy, true, ClearSprint);
}

static RegisterShipInitFunc initFunc(RegisterSprint, { CVAR_SPRINT });
