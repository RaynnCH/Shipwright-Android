#include <algorithm>
#include <cmath>
#include <cstdio>

#include <imgui.h>
#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/cvar_prefixes.h"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
}

namespace {
float HudScale() {
    return std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("RemakeHudScale"), 100), 60, 160) / 100.0f;
}
float HudAlpha() {
    return std::clamp(CVarGetInteger(CVAR_ENHANCEMENT("RemakeHudOpacity"), 90), 20, 100) / 100.0f;
}

Actor* sBoss = nullptr;
int sBossMax = 1;
int sBossScene = -1;

bool HudVisible() {
    return gPlayState != nullptr && gPlayState->pauseCtx.state == 0 && gSaveContext.gameMode == GAMEMODE_NORMAL;
}
} // namespace

extern "C" void RemakeHud_Draw() {
    if (!HudVisible()) {
        return;
    }
    Player* player = GET_PLAYER(gPlayState);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float scale = HudScale();
    const float alpha = HudAlpha();

    if (CVarGetInteger(CVAR_ENHANCEMENT("RemakeCompass"), 0)) {
        const float w = 340.0f * scale;
        const float x0 = (screen.x - w) * 0.5f;
        const float y = 18.0f * scale;
        dl->AddRectFilled(ImVec2(x0, y), ImVec2(x0 + w, y + 30.0f * scale), IM_COL32(8, 12, 16, (int)(150 * alpha)),
                          8.0f * scale);
        const float yaw = player->actor.shape.rot.y / 65536.0f * 360.0f;
        const char* dirs[] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
        for (int i = 0; i < 8; i++) {
            float rel = std::fmod(i * 45.0f - yaw + 540.0f, 360.0f) - 180.0f;
            if (std::fabs(rel) > 80.0f) {
                continue;
            }
            const float x = x0 + w * 0.5f + rel / 80.0f * w * 0.46f;
            const bool cardinal = i % 2 == 0;
            dl->AddText(ImVec2(x - 7.0f * scale, y + 6.0f * scale),
                        IM_COL32(cardinal ? 255 : 190, cardinal ? 230 : 210, 160, (int)(255 * alpha)), dirs[i]);
        }
        dl->AddTriangleFilled(ImVec2(screen.x * 0.5f - 6.0f * scale, y + 30.0f * scale),
                              ImVec2(screen.x * 0.5f + 6.0f * scale, y + 30.0f * scale),
                              ImVec2(screen.x * 0.5f, y + 40.0f * scale), IM_COL32(255, 210, 90, (int)(255 * alpha)));
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("RemakeClockWeather"), 0)) {
        const int hour = (gSaveContext.dayTime * 24) / 0x10000;
        const int minute = ((gSaveContext.dayTime * 24 * 60) / 0x10000) % 60;
        char text[64];
        std::snprintf(text, sizeof(text), "%s %02d:%02d", hour >= 6 && hour < 18 ? "Sun" : "Moon", hour, minute);
        const ImVec2 pos(screen.x - 150.0f * scale, 18.0f * scale);
        dl->AddRectFilled(pos, ImVec2(pos.x + 132.0f * scale, pos.y + 30.0f * scale),
                          IM_COL32(8, 12, 16, (int)(140 * alpha)), 8.0f * scale);
        dl->AddText(ImVec2(pos.x + 12.0f * scale, pos.y + 7.0f * scale), IM_COL32(240, 240, 220, (int)(255 * alpha)),
                    text);
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("RemakeStatusIcons"), 0)) {
        const char* tunic = CUR_EQUIP_VALUE(EQUIP_TYPE_TUNIC) == EQUIP_VALUE_TUNIC_GORON  ? "Goron"
                            : CUR_EQUIP_VALUE(EQUIP_TYPE_TUNIC) == EQUIP_VALUE_TUNIC_ZORA ? "Zora"
                                                                                          : "Kokiri";
        char text[96];
        std::snprintf(text, sizeof(text), "%s tunic  Rupees %d", tunic, gSaveContext.rupees);
        const ImVec2 pos(18.0f * scale, screen.y - 48.0f * scale);
        dl->AddRectFilled(pos, ImVec2(pos.x + 220.0f * scale, pos.y + 30.0f * scale),
                          IM_COL32(8, 12, 16, (int)(130 * alpha)), 8.0f * scale);
        dl->AddText(ImVec2(pos.x + 12.0f * scale, pos.y + 7.0f * scale), IM_COL32(220, 240, 220, (int)(255 * alpha)),
                    text);
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("RemakeBossHealth"), 0)) {
        Actor* boss = gPlayState->actorCtx.actorLists[ACTORCAT_BOSS].head;
        if (boss == nullptr || boss != sBoss || gPlayState->sceneNum != sBossScene) {
            sBoss = boss;
            sBossScene = gPlayState->sceneNum;
            sBossMax = boss != nullptr ? std::max(1, (int)boss->colChkInfo.health) : 1;
        }
        if (boss != nullptr && boss->colChkInfo.health > 0) {
            sBossMax = std::max(sBossMax, (int)boss->colChkInfo.health);
            const float frac = std::clamp((float)boss->colChkInfo.health / (float)sBossMax, 0.0f, 1.0f);
            const float w = screen.x * 0.46f;
            const float x0 = (screen.x - w) * 0.5f;
            const float y = screen.y - 72.0f * scale;
            dl->AddText(ImVec2(x0, y - 22.0f * scale), IM_COL32(255, 235, 200, (int)(255 * alpha)), "Boss");
            dl->AddRectFilled(ImVec2(x0, y), ImVec2(x0 + w, y + 14.0f * scale), IM_COL32(20, 8, 8, (int)(190 * alpha)),
                              6.0f * scale);
            dl->AddRectFilled(ImVec2(x0, y), ImVec2(x0 + w * frac, y + 14.0f * scale),
                              IM_COL32(215, 55, 45, (int)(255 * alpha)), 6.0f * scale);
        }
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("RemakeLowHealthVignette"), 0) && gSaveContext.healthCapacity > 0 &&
        gSaveContext.health <= gSaveContext.healthCapacity / 4) {
        const float pulse = 0.55f + 0.45f * std::sin((float)ImGui::GetTime() * 4.0f);
        const int a = (int)(90 * alpha * pulse);
        dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(screen.x, 70.0f * scale), IM_COL32(160, 0, 0, a),
                                    IM_COL32(160, 0, 0, a), IM_COL32(160, 0, 0, 0), IM_COL32(160, 0, 0, 0));
        dl->AddRectFilledMultiColor(ImVec2(0, screen.y - 70.0f * scale), screen, IM_COL32(160, 0, 0, 0),
                                    IM_COL32(160, 0, 0, 0), IM_COL32(160, 0, 0, a), IM_COL32(160, 0, 0, a));
    }
}
