#include "TabbedModern.h"

#include <imgui.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include "soh/Enhancements/controls/TouchHud.h"
#include <atomic>
#include <cmath>
#include <cstdio>

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;
// From z_kaleido_scope_PAL.c: field 0 = name, 1 = description, 2 = magic cost text (may be NULL / empty)
const char* TabbedPause_GetItemText(int item, int field);
}

namespace {

std::atomic<bool> sActive{ false };
int sTarget = -1;    // page the user tapped, reached by pressing R repeatedly
int sCooldown = 0;
int sPressed = 0;    // mask pressed last frame, released now

constexpr uint32_t kBtnStart = 0x1000;
constexpr uint32_t kBtnR = 0x0010;

bool Indonesian() {
    return CVarGetInteger(CVAR_SETTING("Languages"), 0) == LANGUAGE_INDONESIAN_SETTING;
}
const char* T(const char* en, const char* id) {
    return Indonesian() ? id : en;
}

bool InRect(ImVec2 p, ImVec2 a, ImVec2 b) {
    return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y;
}
bool Tap(ImVec2 a, ImVec2 b) {
    return ImGui::IsMouseClicked(0) && InRect(ImGui::GetIO().MousePos, a, b);
}
void Text(ImDrawList* dl, const char* s, ImVec2 p, float fs, ImU32 c, float wrap = 0.0f) {
    dl->AddText(ImGui::GetFont(), fs, p, c, s, nullptr, wrap);
}
float TextW(const char* s, float fs) {
    return ImGui::GetFont()->CalcTextSizeA(fs, 10000.0f, 0.0f, s).x;
}

const ImU32 kGold = IM_COL32(201, 178, 122, 255);
const ImU32 kText = IM_COL32(239, 230, 208, 255);
const ImU32 kDim = IM_COL32(207, 196, 168, 255);
const ImU32 kTabOn = IM_COL32(107, 90, 58, 255);

void Diamond(ImDrawList* dl, ImVec2 c, float r, ImU32 col) {
    dl->AddQuadFilled(ImVec2(c.x, c.y - r), ImVec2(c.x + r, c.y), ImVec2(c.x, c.y + r), ImVec2(c.x - r, c.y), col);
}

// Lettered badge (L, R, B ...)
void Badge(ImDrawList* dl, ImVec2 c, float r, const char* s, ImU32 bg, ImU32 fg) {
    dl->AddCircleFilled(c, r, bg);
    const float fs = r * 1.15f;
    Text(dl, s, ImVec2(c.x - TextW(s, fs) * 0.5f, c.y - fs * 0.5f), fs, fg);
}

} // namespace

bool TabbedModern_IsActive() {
    return sActive.load();
}

void TabbedModern_Draw() {
    if (sPressed != 0) {
        TouchHud_SetButton(sPressed, 0);
        sPressed = 0;
    }

    const bool active = gPlayState != nullptr && CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
                        CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseStyle"), 0) == 1 &&
                        gSaveContext.gameMode == GAMEMODE_NORMAL && gPlayState->pauseCtx.state == 6;
    sActive.store(active);
    if (!active) {
        sTarget = -1;
        return;
    }
    PauseContext* pc = &gPlayState->pauseCtx;

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float W = vp->Size.x, H = vp->Size.y;
    const ImVec2 o = vp->Pos;
    const float fs = H * 0.040f;

    // Semi transparent scrim: the frozen game frame stays visible behind, darker at the edges
    dl->AddRectFilledMultiColor(o, ImVec2(o.x + W, o.y + H), IM_COL32(6, 8, 6, 200), IM_COL32(6, 8, 6, 200),
                                IM_COL32(6, 8, 6, 235), IM_COL32(6, 8, 6, 235));

    // Page order of the tab bar -> pageIndex
    static const int kPages[4] = { PAUSE_EQUIP, PAUSE_ITEM, PAUSE_MAP, PAUSE_QUEST };
    const char* kEn[4] = { "Equipment", "Items", "Map", "Collection" };
    const char* kId[4] = { "Perlengkapan", "Item", "Peta", "Koleksi" };
    int cur = 1;
    for (int i = 0; i < 4; i++) {
        if (kPages[i] == pc->pageIndex) {
            cur = i;
        }
    }

    // Title (left)
    Text(dl, T(kEn[cur], kId[cur]), ImVec2(o.x + W * 0.03f, o.y + H * 0.035f), fs * 1.45f, kText);

    // Tabs (centre)
    {
        const float tfs = fs * 0.95f;
        const float pad = H * 0.022f, gap = H * 0.035f;
        float widths[4], total = 0.0f;
        for (int i = 0; i < 4; i++) {
            widths[i] = TextW(T(kEn[i], kId[i]), tfs) + pad * 2;
            total += widths[i];
        }
        total += gap * 3 + H * 0.12f; // room for the L and R badges
        float x = o.x + (W - total) * 0.5f + H * 0.04f;
        const float y0 = o.y + H * 0.03f, y1 = o.y + H * 0.115f;
        Badge(dl, ImVec2(x - H * 0.035f, (y0 + y1) * 0.5f), H * 0.022f, "L", IM_COL32(233, 226, 207, 255), IM_COL32(30, 30, 30, 255));
        for (int i = 0; i < 4; i++) {
            const ImVec2 a(x, y0), b(x + widths[i], y1);
            if (i == cur) {
                dl->AddRectFilled(a, b, kTabOn, H * 0.015f);
                dl->AddRect(a, b, IM_COL32(201, 178, 122, 140), H * 0.015f, 0, 1.5f);
            }
            Text(dl, T(kEn[i], kId[i]), ImVec2(x + pad, (y0 + y1) * 0.5f - tfs * 0.5f), tfs, i == cur ? IM_COL32(255, 255, 255, 255) : kDim);
            if (Tap(a, b) && i != cur && sTarget < 0) {
                sTarget = kPages[i];
                sCooldown = 0;
            }
            x += widths[i];
            if (i < 3) {
                Diamond(dl, ImVec2(x + gap * 0.5f, (y0 + y1) * 0.5f), H * 0.008f, kGold);
                x += gap;
            }
        }
        Badge(dl, ImVec2(x + H * 0.035f, (y0 + y1) * 0.5f), H * 0.022f, "R", IM_COL32(233, 226, 207, 255), IM_COL32(30, 30, 30, 255));
    }

    // Rupees (right)
    {
        char rup[16];
        snprintf(rup, sizeof(rup), "%d", gSaveContext.rupees);
        const float rfs = fs * 1.4f;
        const float w = TextW(rup, rfs);
        const float x = o.x + W * 0.97f - w;
        Text(dl, rup, ImVec2(x, o.y + H * 0.03f), rfs, IM_COL32(126, 231, 135, 255));
        Diamond(dl, ImVec2(x - H * 0.04f, o.y + H * 0.075f), H * 0.022f, IM_COL32(126, 231, 135, 255));
    }

    // Divider
    dl->AddLine(ImVec2(o.x + W * 0.025f, o.y + H * 0.14f), ImVec2(o.x + W * 0.975f, o.y + H * 0.14f), IM_COL32(201, 178, 122, 90), 1.5f);

    // Footer: hearts (left) and "Back" (right, tappable: sends Start, which closes the menu)
    {
        const int hearts = gSaveContext.healthCapacity / 16;
        const float full = gSaveContext.health / 16.0f;
        for (int i = 0; i < hearts && i < 20; i++) {
            const ImVec2 c(o.x + W * 0.035f + i * H * 0.042f, o.y + H * 0.94f);
            const float v = fminf(1.0f, fmaxf(0.0f, full - i));
            dl->AddCircleFilled(c, H * 0.016f, IM_COL32(60, 24, 26, 255));
            if (v > 0.0f) {
                dl->AddCircleFilled(c, H * 0.016f * (0.45f + 0.55f * v), IM_COL32(232, 123, 128, 255));
            }
        }
        const char* back = T("Back", "Kembali");
        const float bw = TextW(back, fs);
        const ImVec2 ba(o.x + W * 0.97f - bw - H * 0.08f, o.y + H * 0.895f), bb(o.x + W * 0.985f, o.y + H * 0.985f);
        Badge(dl, ImVec2(o.x + W * 0.97f - bw - H * 0.03f, o.y + H * 0.94f), H * 0.019f, "B", IM_COL32(214, 69, 74, 255), IM_COL32(255, 255, 255, 255));
        Text(dl, back, ImVec2(o.x + W * 0.97f - bw, o.y + H * 0.94f - fs * 0.5f), fs, kText);
        if (Tap(ba, bb) && sPressed == 0) {
            TouchHud_SetButton(kBtnStart, 1);
            sPressed = (int)kBtnStart;
        }
    }

    // Item description box (item page)
    if (pc->pageIndex == PAUSE_ITEM) {
        const u16 item = pc->cursorItem[PAUSE_ITEM];
        const bool hasItem = pc->cursorSpecialPos == 0 && pc->namedItem != PAUSE_ITEM_NONE && item != PAUSE_ITEM_NONE && item < 0xBF;
        if (hasItem) {
            const ImVec2 a(o.x + W * 0.585f, o.y + H * 0.58f), b(o.x + W * 0.975f, o.y + H * 0.87f);
            dl->AddRectFilled(a, b, IM_COL32(19, 17, 13, 235), H * 0.012f);
            dl->AddRect(a, b, IM_COL32(185, 165, 106, 255), H * 0.012f, 0, 2.0f);
            dl->AddRect(ImVec2(a.x + 5, a.y + 5), ImVec2(b.x - 5, b.y - 5), IM_COL32(185, 165, 106, 100), H * 0.008f, 0, 1.0f);
            const char* name = TabbedPause_GetItemText(item, 0);
            const char* desc = TabbedPause_GetItemText(item, 1);
            if (name != nullptr) {
                const float nfs = fs * 1.05f;
                const float nw = TextW(name, nfs) + H * 0.04f;
                const ImVec2 ta(a.x + H * 0.03f, a.y + H * 0.025f), tb(ta.x + nw, ta.y + nfs * 1.5f);
                dl->AddRectFilled(ta, tb, IM_COL32(94, 79, 48, 255), H * 0.008f);
                Text(dl, name, ImVec2(ta.x + H * 0.02f, ta.y + nfs * 0.2f), nfs, kText);
                float ty = tb.y + H * 0.02f;
                if (desc != nullptr && desc[0] != '\0') {
                    Text(dl, desc, ImVec2(ta.x, ty), fs * 0.78f, kText, (b.x - a.x) - H * 0.06f);
                }
            }
            // Quantity, bottom right of the box
            if (item == ITEM_STICK || item == ITEM_NUT || item == ITEM_BOMB || item == ITEM_BOW || item == ITEM_SLINGSHOT ||
                item == ITEM_BOMBCHU || item == ITEM_BEAN) {
                char q[24];
                snprintf(q, sizeof(q), "%d", AMMO(item));
                Text(dl, q, ImVec2(b.x - TextW(q, fs) - H * 0.03f, b.y - fs * 1.4f), fs, IM_COL32(246, 217, 139, 255));
            }
        }
    }

    // Page change requested by a tap on a tab: press R until the page matches (works in either direction)
    if (sTarget >= 0) {
        if (pc->pageIndex == sTarget) {
            sTarget = -1;
        } else if (sCooldown > 0) {
            sCooldown--;
        } else if (sPressed == 0) {
            TouchHud_SetButton(kBtnR, 1);
            sPressed = (int)kBtnR;
            sCooldown = 8;
        }
    }
}
