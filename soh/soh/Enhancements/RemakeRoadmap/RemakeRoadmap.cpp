#include "RemakeRoadmap.h"

#include <algorithm>
#include <cmath>
#include <string>

#include <libultraship/bridge/consolevariablebridge.h>
#include <ship/Context.h>
#include <ship/window/Window.h>
#include <ship/window/gui/Gui.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
void Player_Action_Roll(Player* player, PlayState* play);
}

namespace {

struct ManagedValue {
    const char* cvar;
    int vanilla;
    int safe;
    int remake;
};

// One table drives presets, restore-to-default and profiles so they cannot drift.
const ManagedValue kManaged[] = {
    { CVAR_ENHANCEMENT("RemakeRoadmap.Preset"), 0, 1, 2 },
    { CVAR_ENHANCEMENT("Sprint"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("SprintMode"), 0, 3, 3 },
    { CVAR_ENHANCEMENT("SprintStrideLength"), 135, 130, 138 },
    { CVAR_ENHANCEMENT("SprintCadence"), 122, 120, 123 },
    { CVAR_ENHANCEMENT("SprintWindUp"), 6, 8, 6 },
    { CVAR_ENHANCEMENT("SprintWindDown"), 8, 8, 8 },
    { CVAR_ENHANCEMENT("SprintSensitivity"), 35, 35, 30 },
    { CVAR_ENHANCEMENT("SprintSlope"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintStamina"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("SprintStaminaSeconds"), 8, 8, 14 },
    { CVAR_ENHANCEMENT("SprintStaminaRecovery"), 5, 5, 4 },
    { CVAR_ENHANCEMENT("SprintTired"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintTiredSlowdown"), 30, 30, 20 },
    { CVAR_ENHANCEMENT("SprintStaminaBar"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintPose"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintAnimStrength"), 100, 100, 110 },
    { CVAR_ENHANCEMENT("SprintLean"), 30, 28, 32 },
    { CVAR_ENHANCEMENT("SprintArmPump"), 100, 95, 110 },
    { CVAR_ENHANCEMENT("SprintBob"), 100, 90, 105 },
    { CVAR_ENHANCEMENT("SprintWinded"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintDust"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintDustAmount"), 2, 1, 1 },
    { CVAR_ENHANCEMENT("SprintSurfaceDust"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintCamera"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("SprintFovBoost"), 11, 9, 13 },
    { CVAR_ENHANCEMENT("SprintStepSound"), 50, 35, 40 },
    { CVAR_ENHANCEMENT("ManualJump"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("ManualJumpVaultMode"), 1, 1, 1 },
    { CVAR_ENHANCEMENT("ManualJumpStrength"), 100, 100, 105 },
    { CVAR_ENHANCEMENT("RemakeControls"), 0, 1, 1 },
    { CVAR_SETTING("FreeLook.Enabled"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("DynamicCamera"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("DynamicCameraStrength"), 50, 50, 55 },
    { CVAR_ENHANCEMENT("FreeLookIdleRecenter"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("AnalogTiers"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("AnalogTierWalk"), 45, 45, 45 },
    { CVAR_ENHANCEMENT("AnalogTierRun"), 80, 80, 80 },
    { CVAR_ENHANCEMENT("InputBuffer"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("InputBufferFrames"), 3, 3, 3 },
    { CVAR_ENHANCEMENT("LeanTurn"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("LeanTurnStrength"), 50, 50, 60 },
    { CVAR_ENHANCEMENT("RollSteer"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("RemakeCompass"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("RemakeClockWeather"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("RemakeStatusIcons"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("RemakeBossHealth"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("RemakeLowHealthVignette"), 0, 1, 1 },
    { CVAR_ENHANCEMENT("RemakeHudScale"), 100, 100, 100 },
    { CVAR_ENHANCEMENT("RemakeHudOpacity"), 90, 90, 90 },
    { CVAR_ENHANCEMENT("MinimalUI"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("LivingWorldParticles"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("NpcReact"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("RemakeTimeSpeed"), 100, 100, 100 },
    { CVAR_ENHANCEMENT("SoftLock"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("Parry"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("PerfectDodge"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("DamageNumbers"), 0, 0, 1 },
    { CVAR_ENHANCEMENT("CollectionTracker"), 0, 0, 1 },
};

void SetAndInit(const char* cvar, int value) {
    CVarSetInteger(cvar, value);
    ShipInit::Init(cvar);
}

void SaveConfig() {
    const auto context = Ship::Context::GetRawInstance();
    if (context && context->GetWindow() && context->GetWindow()->GetGui()) {
        context->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
}

std::string ProfileKey(int slot, const char* cvar) {
    // Sibling leaf keys only: a child of a leaf CVar breaks config flattening.
    return std::string(cvar) + "_RoadmapProfile" + std::to_string(std::clamp(slot, 0, 2));
}

bool GameplayBlocked(Player* player) {
    if (gPlayState == nullptr || player == nullptr || player != GET_PLAYER(gPlayState)) {
        return true;
    }
    constexpr u32 blocked = PLAYER_STATE1_LOADING | PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_DEAD |
                            PLAYER_STATE1_TALKING | PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_IN_CUTSCENE |
                            PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_CLIMBING_LEDGE |
                            PLAYER_STATE1_CLIMBING_LADDER;
    return (player->stateFlags1 & blocked) != 0 || gPlayState->pauseCtx.state != 0 ||
           gPlayState->csCtx.state != CS_STATE_IDLE;
}

float sLeanTurn = 0.0f;
s16 sPrevYaw = 0;
bool sPrevYawValid = false;
int sBufferedAFrames = 0;
bool sInjectedA = false;

void ResetMovementState() {
    sLeanTurn = 0.0f;
    sPrevYawValid = false;
    sBufferedAFrames = 0;
    sInjectedA = false;
}

void UpdateMovementFeel() {
    if (gPlayState == nullptr) {
        ResetMovementState();
        return;
    }
    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];
    const bool blocked = GameplayBlocked(player);

    // Lean into turns: smoothed yaw rate while moving on the ground.
    float leanTarget = 0.0f;
    if (!blocked && CVarGetInteger(CVAR_ENHANCEMENT("LeanTurn"), 0) && sPrevYawValid &&
        (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) != 0 && player->linearVelocity > 2.0f &&
        player->actionFunc != Player_Action_Roll) {
        const float yawRate = (float)(s16)(player->actor.shape.rot.y - sPrevYaw);
        const float strength = std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("LeanTurnStrength"), 50), 0, 100) / 100.0f;
        leanTarget = std::clamp(yawRate / 900.0f, -1.0f, 1.0f) * strength *
                     std::clamp(player->linearVelocity / 9.0f, 0.0f, 1.0f);
    }
    sPrevYaw = player->actor.shape.rot.y;
    sPrevYawValid = true;
    sLeanTurn += (leanTarget - sLeanTurn) * 0.25f;
    if (std::fabs(sLeanTurn) < 0.001f) {
        sLeanTurn = 0.0f;
    }
}

void UpdateDynamicCamera(PlayState* play) {
    const bool dynamicCamera = CVarGetInteger(CVAR_ENHANCEMENT("DynamicCamera"), 0) != 0;
    const bool idleRecenter = CVarGetInteger(CVAR_SETTING("FreeLook.Enabled"), 0) &&
                              CVarGetInteger(CVAR_ENHANCEMENT("FreeLookIdleRecenter"), 0);
    if (play == nullptr || (!dynamicCamera && !idleRecenter)) {
        return;
    }
    Player* player = GET_PLAYER(play);
    if (GameplayBlocked(player)) {
        return;
    }
    // Never fight targeting, first person, cutscenes or right-stick input.
    constexpr u32 blocked = PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS |
                            PLAYER_STATE1_PARALLEL | PLAYER_STATE1_SHIELDING;
    if ((player->stateFlags1 & blocked) != 0 || player->linearVelocity < 1.0f) {
        return;
    }
    Input* input = &play->state.input[0];
    if (std::abs(input->cur.right_stick_x) > 12 || std::abs(input->cur.right_stick_y) > 12) {
        return;
    }
    Camera* camera = Play_GetCamera(play, play->activeCamera);
    if (camera == nullptr || camera->mode != CAM_MODE_NORMAL) {
        return;
    }
    const float strength =
        dynamicCamera ? std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("DynamicCameraStrength"), 50), 0, 100) / 100.0f
                      : 0.35f;
    const float speedScale = std::clamp(player->linearVelocity / 9.0f, 0.0f, 1.5f);
    // Lower inverse rate means faster yaw follow; the floor avoids snapping.
    const float factor = 1.0f - 0.55f * strength * speedScale;
    camera->yawUpdateRateInv = std::max(4.0f, camera->yawUpdateRateInv * factor);
}

void RegisterRemakeRoadmap() {
    ResetMovementState();
    const bool movement = CVarGetInteger(CVAR_ENHANCEMENT("AnalogTiers"), 0) ||
                          CVarGetInteger(CVAR_ENHANCEMENT("InputBuffer"), 0) ||
                          CVarGetInteger(CVAR_ENHANCEMENT("LeanTurn"), 0);
    COND_HOOK(OnPlayerUpdate, movement, UpdateMovementFeel);
    COND_HOOK(OnCameraState,
              CVarGetInteger(CVAR_ENHANCEMENT("DynamicCamera"), 0) ||
                  CVarGetInteger(CVAR_ENHANCEMENT("FreeLookIdleRecenter"), 0),
              UpdateDynamicCamera);
    COND_HOOK(OnPlayDestroy, true, ResetMovementState);
    COND_VB_SHOULD(VB_PLAYER_ROLL_STEER, CVarGetInteger(CVAR_ENHANCEMENT("RollSteer"), 0), {
        Player* player = va_arg(args, Player*);
        PlayState* play = va_arg(args, PlayState*);
        s16 yawTarget = (s16)va_arg(args, int);
        if (player != nullptr && play != nullptr && !GameplayBlocked(player) &&
            !CHECK_BTN_ALL(play->state.input[0].cur.button, BTN_Z)) {
            Math_ScaledStepToS(&player->actor.shape.rot.y, yawTarget, 0x180);
            player->yaw = player->actor.shape.rot.y;
        }
    });
}

} // namespace

extern "C" void RemakeRoadmap_ApplyAnalogTiers(Input* input) {
    if (input == nullptr || gPlayState == nullptr || !CVarGetInteger(CVAR_ENHANCEMENT("AnalogTiers"), 0) ||
        GameplayBlocked(GET_PLAYER(gPlayState))) {
        return;
    }
    const float x = input->rel.stick_x;
    const float y = input->rel.stick_y;
    const float mag = std::sqrt(x * x + y * y);
    if (mag <= 1.0f) {
        return;
    }
    const float walk = std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("AnalogTierWalk"), 45), 20, 70) / 100.0f * 60.0f;
    const float run = std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("AnalogTierRun"), 80), 55, 95) / 100.0f * 60.0f;
    float target = mag;
    if (mag < walk) {
        target = 16.0f + (mag / walk) * 10.0f;
    } else if (mag < run) {
        target = 42.0f;
    } else {
        target = 60.0f;
    }
    const float scale = target / mag;
    input->rel.stick_x = (s8)std::clamp(x * scale, -60.0f, 60.0f);
    input->rel.stick_y = (s8)std::clamp(y * scale, -60.0f, 60.0f);
}

extern "C" void RemakeRoadmap_ApplyInputBuffer(Input* input) {
    if (input == nullptr || gPlayState == nullptr || !CVarGetInteger(CVAR_ENHANCEMENT("InputBuffer"), 0)) {
        sBufferedAFrames = 0;
        return;
    }
    Player* player = GET_PLAYER(gPlayState);
    const bool blocked = GameplayBlocked(player);
    const bool rolling = player->actionFunc == Player_Action_Roll;
    const bool airborne = (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) == 0;
    if (!blocked && CHECK_BTN_ALL(input->press.button, BTN_A) && (rolling || airborne) && !sInjectedA) {
        sBufferedAFrames = std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("InputBufferFrames"), 3), 1, 8);
    } else if (sBufferedAFrames > 0) {
        if (blocked) {
            sBufferedAFrames = 0;
        } else if (!rolling && !airborne) {
            input->press.button |= BTN_A;
            input->cur.button |= BTN_A;
            sBufferedAFrames = 0;
            sInjectedA = true;
        } else {
            sBufferedAFrames--;
        }
    }
    if (!CHECK_BTN_ALL(input->cur.button, BTN_A)) {
        sInjectedA = false;
    }
}

extern "C" float RemakeRoadmap_GetLeanTurn(Player* player) {
    if (gPlayState == nullptr || player != GET_PLAYER(gPlayState)) {
        return 0.0f;
    }
    return sLeanTurn;
}

void RemakeRoadmap_ApplyPreset(int preset) {
    if (preset == 3) {
        return; // Custom is a label for hand-tuned settings, not a preset.
    }
    preset = std::clamp(preset, 0, 2);
    for (const auto& value : kManaged) {
        SetAndInit(value.cvar, preset == 0 ? value.vanilla : preset == 1 ? value.safe : value.remake);
    }
    SaveConfig();
}

void RemakeRoadmap_RestoreDefaults() {
    // Aman values, including the preset label; other settings are untouched.
    for (const auto& value : kManaged) {
        SetAndInit(value.cvar, value.safe);
    }
    SaveConfig();
}

static void MarkPresetCustom() {
    SetAndInit(CVAR_ENHANCEMENT("RemakeRoadmap.Preset"), 3);
}

void RemakeRoadmap_RestoreSprintDefaults() {
    static const char* kSprintCvars[] = {
        CVAR_ENHANCEMENT("Sprint"),
        CVAR_ENHANCEMENT("SprintMode"),
        CVAR_ENHANCEMENT("SprintStrideLength"),
        CVAR_ENHANCEMENT("SprintCadence"),
        CVAR_ENHANCEMENT("SprintWindUp"),
        CVAR_ENHANCEMENT("SprintWindDown"),
        CVAR_ENHANCEMENT("SprintSensitivity"),
        CVAR_ENHANCEMENT("SprintSlope"),
        CVAR_ENHANCEMENT("SprintStamina"),
        CVAR_ENHANCEMENT("SprintStaminaSeconds"),
        CVAR_ENHANCEMENT("SprintStaminaRecovery"),
        CVAR_ENHANCEMENT("SprintTired"),
        CVAR_ENHANCEMENT("SprintTiredSlowdown"),
        CVAR_ENHANCEMENT("SprintStaminaBar"),
        CVAR_ENHANCEMENT("SprintPose"),
        CVAR_ENHANCEMENT("SprintAnimStrength"),
        CVAR_ENHANCEMENT("SprintLean"),
        CVAR_ENHANCEMENT("SprintArmPump"),
        CVAR_ENHANCEMENT("SprintBob"),
        CVAR_ENHANCEMENT("SprintWinded"),
        CVAR_ENHANCEMENT("SprintDust"),
        CVAR_ENHANCEMENT("SprintDustAmount"),
        CVAR_ENHANCEMENT("SprintSurfaceDust"),
        CVAR_ENHANCEMENT("SprintCamera"),
        CVAR_ENHANCEMENT("SprintFovBoost"),
        CVAR_ENHANCEMENT("SprintStepSound"),
    };
    for (const char* cvar : kSprintCvars) {
        for (const auto& value : kManaged) {
            if (std::string(value.cvar) == cvar) {
                SetAndInit(cvar, value.safe);
                break;
            }
        }
    }
    MarkPresetCustom();
    SaveConfig();
}

void RemakeRoadmap_ApplyClipSprint() {
    // Closest procedural match to the reference clip.
    SetAndInit(CVAR_ENHANCEMENT("Sprint"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintMode"), 3);
    SetAndInit(CVAR_ENHANCEMENT("SprintStrideLength"), 140);
    SetAndInit(CVAR_ENHANCEMENT("SprintCadence"), 123);
    SetAndInit(CVAR_ENHANCEMENT("SprintWindUp"), 6);
    SetAndInit(CVAR_ENHANCEMENT("SprintWindDown"), 8);
    SetAndInit(CVAR_ENHANCEMENT("SprintStamina"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintStaminaSeconds"), 14);
    SetAndInit(CVAR_ENHANCEMENT("SprintStaminaRecovery"), 4);
    SetAndInit(CVAR_ENHANCEMENT("SprintPose"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintAnimStrength"), 110);
    SetAndInit(CVAR_ENHANCEMENT("SprintLean"), 32);
    SetAndInit(CVAR_ENHANCEMENT("SprintArmPump"), 115);
    SetAndInit(CVAR_ENHANCEMENT("SprintBob"), 105);
    SetAndInit(CVAR_ENHANCEMENT("SprintDust"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintDustAmount"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintSurfaceDust"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintCamera"), 1);
    SetAndInit(CVAR_ENHANCEMENT("SprintFovBoost"), 13);
    MarkPresetCustom();
    SaveConfig();
}

void RemakeRoadmap_ApplyPerformancePreset(int preset) {
    preset = std::clamp(preset, 0, 2);
    // Hemat / Seimbang / Kualitas; resolution is the only float CVar here.
    const float resolution[] = { 0.75f, 1.0f, 1.25f };
    const int msaa[] = { 1, 1, 2 };
    const int fps[] = { 30, 60, 60 };
    const int textureCache[] = { 128, 192, 256 };
    CVarSetFloat(CVAR_INTERNAL_RESOLUTION, resolution[preset]);
    SetAndInit(CVAR_MSAA_VALUE, msaa[preset]);
    SetAndInit(CVAR_SETTING("InterpolationFPS"), fps[preset]);
    SetAndInit(CVAR_SETTING("TextureCacheBudgetMB"), textureCache[preset]);
    SetAndInit(CVAR_SETTING("AdaptiveResolution"), preset == 2 ? 0 : 1);
    const auto context = Ship::Context::GetRawInstance();
    if (context && context->GetWindow()) {
        context->GetWindow()->SetResolutionMultiplier(resolution[preset]);
        context->GetWindow()->SetMsaaLevel(msaa[preset]);
    }
    SaveConfig();
}

void RemakeRoadmap_SaveProfile(int slot) {
    for (const auto& value : kManaged) {
        CVarSetInteger(ProfileKey(slot, value.cvar).c_str(), CVarGetInteger(value.cvar, value.safe));
    }
    CVarSetInteger(
        (std::string(CVAR_ENHANCEMENT("RemakeRoadmap.ProfileSaved")) + std::to_string(std::clamp(slot, 0, 2))).c_str(),
        1);
    SaveConfig();
}

void RemakeRoadmap_LoadProfile(int slot) {
    if (!RemakeRoadmap_ProfileSaved(slot)) {
        return;
    }
    for (const auto& value : kManaged) {
        SetAndInit(value.cvar, CVarGetInteger(ProfileKey(slot, value.cvar).c_str(), value.safe));
    }
    SaveConfig();
}

bool RemakeRoadmap_ProfileSaved(int slot) {
    return CVarGetInteger(
               (std::string(CVAR_ENHANCEMENT("RemakeRoadmap.ProfileSaved")) + std::to_string(std::clamp(slot, 0, 2)))
                   .c_str(),
               0) != 0;
}

static RegisterShipInitFunc initFunc(RegisterRemakeRoadmap,
                                     { CVAR_ENHANCEMENT("AnalogTiers"), CVAR_ENHANCEMENT("InputBuffer"),
                                       CVAR_ENHANCEMENT("LeanTurn"), CVAR_ENHANCEMENT("DynamicCamera"),
                                       CVAR_ENHANCEMENT("FreeLookIdleRecenter"), CVAR_ENHANCEMENT("RollSteer") });
