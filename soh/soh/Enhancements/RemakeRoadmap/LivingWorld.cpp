#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
}

namespace {
int sParticleTimer = 0;
float sTimeAccum = 0.0f;

bool Outdoors() {
    if (gPlayState == nullptr) {
        return false;
    }
    // Normal sky also covers NoJPEG interiors, so require a non-interior room too.
    return gPlayState->skyboxId == SKYBOX_NORMAL_SKY && !gPlayState->envCtx.indoors;
}

void UpdateLivingWorld() {
    if (gPlayState == nullptr || gPlayState->pauseCtx.state != 0 || gSaveContext.gameMode != GAMEMODE_NORMAL) {
        return;
    }
    Player* player = GET_PLAYER(gPlayState);

    if (CVarGetInteger(CVAR_ENHANCEMENT("LivingWorldParticles"), 0) && Outdoors()) {
        if (--sParticleTimer <= 0) {
            sParticleTimer = 6;
            const int hour = (gSaveContext.dayTime * 24) / 0x10000;
            const bool night = hour < 6 || hour >= 18;
            Vec3f pos = player->actor.world.pos;
            pos.x += (std::rand() % 400) - 200;
            pos.z += (std::rand() % 400) - 200;
            pos.y += 30.0f + (std::rand() % 60);
            Vec3f vel = { ((std::rand() % 20) - 10) / 20.0f, night ? 0.15f : -0.35f,
                          ((std::rand() % 20) - 10) / 20.0f };
            Vec3f accel = { 0.0f, night ? 0.0f : -0.01f, 0.0f };
            Color_RGBA8 prim = night ? Color_RGBA8{ 255, 240, 170, 255 } : Color_RGBA8{ 205, 225, 175, 255 };
            Color_RGBA8 env = night ? Color_RGBA8{ 190, 160, 70, 255 } : Color_RGBA8{ 120, 155, 95, 255 };
            EffectSsDust_Spawn(gPlayState, 5, &pos, &vel, &accel, &prim, &env, 40, 18, 10, 0);
        }
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("NpcReact"), 0) &&
        (player->stateFlags1 & (PLAYER_STATE1_TALKING | PLAYER_STATE1_IN_CUTSCENE)) == 0) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_NPC].head; actor != nullptr; actor = actor->next) {
            const float dx = player->actor.world.pos.x - actor->world.pos.x;
            const float dz = player->actor.world.pos.z - actor->world.pos.z;
            const float distSq = dx * dx + dz * dz;
            if (distSq > 120.0f * 120.0f || distSq < 1.0f) {
                continue;
            }
            const s16 targetYaw = Math_Atan2S(dx, dz);
            const s16 diff = (s16)(targetYaw - actor->shape.rot.y);
            if (std::abs((int)diff) < 0x4000) {
                Math_ScaledStepToS(&actor->shape.rot.y, targetYaw, 0x100);
            }
        }
    }

    const int timeSpeed = std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("RemakeTimeSpeed"), 100), 50, 200);
    const bool timeFlowing = Outdoors() && gPlayState->transitionMode == TRANS_MODE_OFF &&
                             gPlayState->msgCtx.msgLength == 0 && gPlayState->envCtx.unk_1A == 0;
    if (timeSpeed != 100 && timeFlowing) {
        // Scale the vanilla tick (gTimeSpeed, doubled at night) by the slider.
        const float vanillaTick = (float)gTimeSpeed * ((IS_DAY || gTimeSpeed >= 0x190) ? 1.0f : 2.0f);
        sTimeAccum += vanillaTick * (timeSpeed - 100) / 100.0f;
        const int whole = (int)sTimeAccum;
        if (whole != 0 && !(whole < 0 && gSaveContext.dayTime < (u16)(-whole))) {
            // At 50% the correction is half a tick, so time never runs backwards.
            gSaveContext.dayTime = (u16)(gSaveContext.dayTime + whole);
            sTimeAccum -= (float)whole;
        }
    } else {
        sTimeAccum = 0.0f;
    }
}

void ResetLivingWorldState() {
    sParticleTimer = 0;
    sTimeAccum = 0.0f;
}

void RegisterLivingWorld() {
    ResetLivingWorldState();
    const bool enabled = CVarGetInteger(CVAR_ENHANCEMENT("LivingWorldParticles"), 0) ||
                         CVarGetInteger(CVAR_ENHANCEMENT("NpcReact"), 0) ||
                         std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("RemakeTimeSpeed"), 100), 50, 200) != 100;
    COND_HOOK(OnPlayerUpdate, enabled, UpdateLivingWorld);
    COND_HOOK(OnSceneInit, true, [](int16_t) { ResetLivingWorldState(); });
    COND_HOOK(OnPlayDestroy, true, ResetLivingWorldState);
}
} // namespace

static RegisterShipInitFunc initFunc(RegisterLivingWorld,
                                     { CVAR_ENHANCEMENT("LivingWorldParticles"), CVAR_ENHANCEMENT("NpcReact"),
                                       CVAR_ENHANCEMENT("RemakeTimeSpeed") });
