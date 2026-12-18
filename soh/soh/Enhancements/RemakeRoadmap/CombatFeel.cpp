#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <map>

#include <imgui.h>
#include <libultraship/bridge/consolevariablebridge.h>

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
int sParryWindow = 0;
bool sWasRolling = false;
struct DamagePopup {
    Vec3f pos;
    int amount;
    int frames;
};
DamagePopup sPopups[8] = {};
int sPopupNext = 0;
std::map<Actor*, int> sEnemyHealth;

void ResetCombatState() {
    sParryWindow = 0;
    sWasRolling = false;
    sEnemyHealth.clear();
    for (auto& popup : sPopups) {
        popup.frames = 0;
    }
    sPopupNext = 0;
}

bool ActorStillPresent(Actor* needle) {
    for (int cat : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[cat].head; actor != nullptr; actor = actor->next) {
            if (actor == needle) {
                return true;
            }
        }
    }
    return false;
}

Actor* NearestEnemy(Player* player, float maxDist) {
    Actor* best = nullptr;
    float bestSq = maxDist * maxDist;
    for (int cat = ACTORCAT_ENEMY; cat <= ACTORCAT_BOSS; cat++) {
        if (cat != ACTORCAT_ENEMY && cat != ACTORCAT_BOSS) {
            continue;
        }
        for (Actor* actor = gPlayState->actorCtx.actorLists[cat].head; actor != nullptr; actor = actor->next) {
            const float dx = actor->world.pos.x - player->actor.world.pos.x;
            const float dz = actor->world.pos.z - player->actor.world.pos.z;
            const float distSq = dx * dx + dz * dz;
            if (distSq < bestSq && actor->colChkInfo.health > 0) {
                bestSq = distSq;
                best = actor;
            }
        }
    }
    return best;
}

void UpdateCombatFeel() {
    if (gPlayState == nullptr || gPlayState->pauseCtx.state != 0 || gSaveContext.gameMode != GAMEMODE_NORMAL) {
        return;
    }
    for (auto& popup : sPopups) {
        if (popup.frames > 0) {
            popup.frames--;
            popup.pos.y += 0.9f;
        }
    }
    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];
    const bool blocked = (player->stateFlags1 & (PLAYER_STATE1_TALKING | PLAYER_STATE1_IN_CUTSCENE |
                                                 PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_DEAD)) != 0;
    if (blocked) {
        return;
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("SoftLock"), 0) && CHECK_BTN_ALL(input->press.button, BTN_B) &&
        !(player->stateFlags1 & PLAYER_STATE1_HOSTILE_LOCK_ON)) {
        if (Actor* enemy = NearestEnemy(player, 220.0f)) {
            const float dx = enemy->world.pos.x - player->actor.world.pos.x;
            const float dz = enemy->world.pos.z - player->actor.world.pos.z;
            player->actor.shape.rot.y = Math_Atan2S(dx, dz);
            player->yaw = player->actor.shape.rot.y;
        }
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("Parry"), 0)) {
        if (CHECK_BTN_ALL(input->press.button, BTN_R)) {
            sParryWindow = 4; // ~200 ms at the 20 Hz game tick
        } else if (sParryWindow > 0) {
            sParryWindow--;
        }
        if (sParryWindow > 0 && (player->stateFlags1 & PLAYER_STATE1_SHIELDING) &&
            NearestEnemy(player, 90.0f) != nullptr && player->invincibilityTimer == 0) {
            player->invincibilityTimer = -12;
            sParryWindow = 0;
        }
    }

    const bool rolling = player->actionFunc == Player_Action_Roll;
    if (CVarGetInteger(CVAR_ENHANCEMENT("PerfectDodge"), 0) && rolling && !sWasRolling &&
        NearestEnemy(player, 110.0f) != nullptr && player->invincibilityTimer == 0) {
        player->invincibilityTimer = -10;
    }
    sWasRolling = rolling;

    if (CVarGetInteger(CVAR_ENHANCEMENT("DamageNumbers"), 0)) {
        for (int cat : { ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
            for (Actor* actor = gPlayState->actorCtx.actorLists[cat].head; actor != nullptr; actor = actor->next) {
                auto it = sEnemyHealth.find(actor);
                if (it != sEnemyHealth.end() && actor->colChkInfo.health < it->second) {
                    DamagePopup& popup = sPopups[sPopupNext++ % 8];
                    popup.pos = actor->world.pos;
                    popup.pos.y += 60.0f;
                    popup.amount = it->second - actor->colChkInfo.health;
                    popup.frames = 30;
                }
                sEnemyHealth[actor] = actor->colChkInfo.health;
            }
        }
        for (auto it = sEnemyHealth.begin(); it != sEnemyHealth.end();) {
            it = ActorStillPresent(it->first) ? std::next(it) : sEnemyHealth.erase(it);
        }
    }
}

void RegisterCombatFeel() {
    ResetCombatState();
    const bool enabled =
        CVarGetInteger(CVAR_ENHANCEMENT("SoftLock"), 0) || CVarGetInteger(CVAR_ENHANCEMENT("Parry"), 0) ||
        CVarGetInteger(CVAR_ENHANCEMENT("PerfectDodge"), 0) || CVarGetInteger(CVAR_ENHANCEMENT("DamageNumbers"), 0);
    COND_HOOK(OnPlayerUpdate, enabled, UpdateCombatFeel);
    COND_HOOK(OnSceneInit, true, [](int16_t) { ResetCombatState(); });
    COND_HOOK(OnPlayDestroy, true, ResetCombatState);
}
} // namespace

extern "C" void RemakeCombat_Draw() {
    if (gPlayState == nullptr) {
        return;
    }
    if (CVarGetInteger(CVAR_ENHANCEMENT("DamageNumbers"), 0)) {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        for (auto& popup : sPopups) {
            if (popup.frames <= 0) {
                continue;
            }
            Vec3f projected;
            f32 projectedW = 0.0f;
            Actor_ProjectPos(gPlayState, &popup.pos, &projected, &projectedW);
            if (projectedW <= 0.0f) {
                continue;
            }
            char text[16];
            std::snprintf(text, sizeof(text), "%d", popup.amount);
            const float x = (projected.x * 0.5f + 0.5f) * screen.x;
            const float y = (0.5f - projected.y * 0.5f) * screen.y;
            dl->AddText(ImVec2(x + 1, y + 1), IM_COL32(0, 0, 0, 200), text);
            dl->AddText(ImVec2(x, y), IM_COL32(255, 225, 140, 255), text);
        }
    }
    if (CVarGetInteger(CVAR_ENHANCEMENT("CollectionTracker"), 0) && gPlayState->pauseCtx.state == 0) {
        char text[128];
        std::snprintf(text, sizeof(text), "Skulltula %d/100   Heart pieces %d/4", gSaveContext.inventory.gsTokens,
                      (int)((gSaveContext.inventory.questItems & 0xF0000000) >> 28));
        ImGui::GetForegroundDrawList()->AddText(ImVec2(18, 54), IM_COL32(235, 240, 220, 230), text);
    }
}

static RegisterShipInitFunc initFunc(RegisterCombatFeel,
                                     { CVAR_ENHANCEMENT("SoftLock"), CVAR_ENHANCEMENT("Parry"),
                                       CVAR_ENHANCEMENT("PerfectDodge"), CVAR_ENHANCEMENT("DamageNumbers") });
