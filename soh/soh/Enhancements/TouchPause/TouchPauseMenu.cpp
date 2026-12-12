#include "TouchPauseMenu.h"

#include <ship/Context.h>
#include <fast/Fast3dGui.h>
#include <imgui.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include "soh/util.h"
#include "soh/Enhancements/RemakeControls/RemakeControls.h"
#include "soh/Enhancements/controls/TouchHud.h"
#include <atomic>
#include <string>
#include <cmath>
#include <cstdio>
#include <memory>

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;
void func_80083108(PlayState* play);
}

#ifndef AGE_REQ_NONE
#define AGE_REQ_NONE 9
#endif

namespace {

std::atomic<bool> sOpen{ false };
int sSelSlot = -1;   // selected inventory slot
int sTab = 0;        // 0 Item, 1 Equipment, 2 Quest, 3 Map, 4 Save
int sStartPhase = 0; // 0 idle, 1 Start pressed (release next frame)
bool sWasOpen = false;

constexpr uint32_t kBtnStart = 0x1000;

bool Indonesian() {
    return CVarGetInteger(CVAR_SETTING("Languages"), 0) == LANGUAGE_INDONESIAN_SETTING;
}
const char* T(const char* en, const char* id) {
    return Indonesian() ? id : en;
}

ImTextureID ItemTexture(int item) {
    static bool sRegistered[256] = {};
    if (item < 0 || item >= ITEM_NONE) {
        return nullptr;
    }
    auto gui = std::dynamic_pointer_cast<Fast::Fast3dGui>(Ship::Context::GetRawInstance()->GetWindow()->GetGui());
    if (gui == nullptr) {
        return nullptr;
    }
    char name[40];
    snprintf(name, sizeof(name), "TouchPauseItem_%d", item);
    if (!sRegistered[item]) {
        const char* path = (const char*)gItemIcons[item];
        if (path == nullptr) {
            return nullptr;
        }
        gui->LoadGuiTexture(name, path, "", ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        sRegistered[item] = true;
    }
    return gui->GetTextureByName(name);
}

bool InRect(ImVec2 p, ImVec2 a, ImVec2 b) {
    return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y;
}

// A tap (press) inside the rectangle this frame
bool Tap(ImVec2 a, ImVec2 b) {
    return ImGui::IsMouseClicked(0) && InRect(ImGui::GetIO().MousePos, a, b);
}

void Text(ImDrawList* dl, const char* text, ImVec2 pos, float fs, ImU32 col) {
    dl->AddText(ImGui::GetFont(), fs, pos, col, text);
}

void TextCentered(ImDrawList* dl, const char* text, ImVec2 c, float fs, ImU32 col) {
    const float w = ImGui::GetFont()->CalcTextSizeA(fs, 10000.0f, 0.0f, text).x;
    Text(dl, text, ImVec2(c.x - w * 0.5f, c.y - fs * 0.5f), fs, col);
}

// Is this inventory slot's item usable by the current age?
bool SlotUsable(int slot) {
    const u8 item = gSaveContext.inventory.items[slot];
    if (item == ITEM_NONE) {
        return false;
    }
    const int slotReq = gSlotAgeReqs[slot];
    const int itemReq = gItemAgeReqs[item];
    return (slotReq == AGE_REQ_NONE || slotReq == gSaveContext.linkAge) &&
           (itemReq == AGE_REQ_NONE || itemReq == gSaveContext.linkAge);
}

// buttonIndex: 1 = C-left (LB), 2 = C-down (Y), 3 = C-right (D>)
void EquipToButton(int slot, int buttonIndex) {
    PlayState* play = gPlayState;
    if (play == nullptr || buttonIndex < 1 || buttonIndex > 3 || !SlotUsable(slot)) {
        return;
    }
    // The same item cannot sit on two buttons
    for (int b = 1; b <= 3; b++) {
        if (b != buttonIndex && gSaveContext.equips.cButtonSlots[b - 1] == slot) {
            gSaveContext.equips.cButtonSlots[b - 1] = ITEM_NONE;
            gSaveContext.equips.buttonItems[b] = ITEM_NONE;
            Interface_LoadItemIcon1(play, b);
        }
    }
    gSaveContext.equips.cButtonSlots[buttonIndex - 1] = slot;
    gSaveContext.equips.buttonItems[buttonIndex] = gSaveContext.inventory.items[slot];
    Interface_LoadItemIcon1(play, buttonIndex);
    func_80083108(play);
}

int ButtonOfSlot(int slot) {
    for (int b = 1; b <= 3; b++) {
        if (gSaveContext.equips.cButtonSlots[b - 1] == slot) {
            return b;
        }
    }
    return 0;
}

const ImU32 kGold = IM_COL32(232, 200, 120, 255);
const ImU32 kGoldDark = IM_COL32(183, 138, 46, 255);
const ImU32 kText = IM_COL32(243, 233, 210, 255);
const ImU32 kTextDim = IM_COL32(205, 191, 159, 255);

void Panel(ImDrawList* dl, ImVec2 a, ImVec2 b, float r) {
    dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 22), r);
    dl->AddRect(a, b, IM_COL32(232, 200, 120, 90), r, 0, 1.5f);
}

void Button(ImDrawList* dl, ImVec2 a, ImVec2 b, const char* label, bool primary, float fs, const char* badge = nullptr) {
    const float r = (b.y - a.y) * 0.28f;
    if (primary) {
        dl->AddRectFilledMultiColor(a, b, kGold, kGold, kGoldDark, kGoldDark);
        dl->AddRect(a, b, IM_COL32(255, 255, 255, 110), r, 0, 1.5f);
    } else {
        dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, 18), r);
        dl->AddRect(a, b, IM_COL32(232, 200, 120, 110), r, 0, 1.5f);
    }
    const ImU32 col = primary ? IM_COL32(42, 33, 8, 255) : kText;
    if (badge != nullptr) {
        const float cr = (b.y - a.y) * 0.30f;
        const ImVec2 bc(a.x + (b.y - a.y) * 0.5f, (a.y + b.y) * 0.5f);
        dl->AddCircleFilled(bc, cr, primary ? IM_COL32(42, 33, 8, 255) : kGold);
        TextCentered(dl, badge, bc, fs * 0.7f, primary ? kGold : IM_COL32(42, 33, 8, 255));
        TextCentered(dl, label, ImVec2((a.x + b.x) * 0.5f + cr * 0.6f, (a.y + b.y) * 0.5f), fs, col);
    } else {
        TextCentered(dl, label, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), fs, col);
    }
}

} // namespace

bool TouchPauseMenu_IsOpen() {
    return sOpen.load();
}

void TouchPauseMenu_Draw() {
    // Releases the Start press the close button sent on the previous frame
    if (sStartPhase == 1) {
        TouchHud_SetButton(kBtnStart, 0);
        sStartPhase = 0;
    }

    const bool active = CVarGetInteger(CVAR_ENHANCEMENT("TouchPauseMenu"), 0) != 0 && gPlayState != nullptr &&
                        gSaveContext.gameMode == GAMEMODE_NORMAL && gPlayState->pauseCtx.state == 6;
    sOpen.store(active);
    if (!active) {
        sWasOpen = false;
        return;
    }
    if (!sWasOpen) {
        sWasOpen = true;
        sTab = 0;
        sSelSlot = gSaveContext.equips.cButtonSlots[0] < ARRAY_COUNT(gSaveContext.inventory.items)
                       ? gSaveContext.equips.cButtonSlots[0]
                       : -1;
    }

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float W = vp->Size.x;
    const float H = vp->Size.y;
    const ImVec2 o = vp->Pos;
    auto P = [&](float x, float y) { return ImVec2(o.x + x * W, o.y + y * H); };

    // Opaque background: hides the game's own menu underneath
    dl->AddRectFilledMultiColor(o, ImVec2(o.x + W, o.y + H), IM_COL32(40, 56, 44, 255), IM_COL32(28, 38, 31, 255),
                                IM_COL32(12, 16, 13, 255), IM_COL32(18, 24, 20, 255));

    const float fs = H * 0.040f;

    // Top: hearts and rupees
    {
        const int hearts = gSaveContext.healthCapacity / 16;
        const float full = gSaveContext.health / 16.0f;
        for (int i = 0; i < hearts && i < 20; i++) {
            const ImVec2 c = P(0.03f + i * 0.0185f, 0.065f);
            const float v = fminf(1.0f, fmaxf(0.0f, full - i));
            dl->AddCircleFilled(c, H * 0.013f, IM_COL32(60, 20, 22, 255));
            if (v > 0.0f) {
                dl->AddCircleFilled(c, H * 0.013f * (0.45f + 0.55f * v), IM_COL32(229, 72, 77, 255));
            }
        }
        char rup[32];
        snprintf(rup, sizeof(rup), "%d / %d", gSaveContext.rupees, CUR_CAPACITY(UPG_WALLET));
        const float w = ImGui::GetFont()->CalcTextSizeA(fs, 10000.0f, 0.0f, rup).x;
        Text(dl, rup, ImVec2(o.x + W * 0.97f - w, o.y + H * 0.03f), fs, IM_COL32(126, 231, 135, 255));
    }

    // Content panels
    const ImVec2 pa = P(0.03f, 0.13f), pb = P(0.55f, 0.76f);
    const ImVec2 da = P(0.57f, 0.13f), db = P(0.97f, 0.76f);

    if (sTab == 0) {
        Panel(dl, pa, pb, H * 0.03f);
        Panel(dl, da, db, H * 0.03f);

        // Item grid: the 24 inventory slots, 6 columns x 4 rows
        const int cols = 6, rows = 4;
        const float gx = pa.x + H * 0.025f, gy = pa.y + H * 0.025f;
        const float gw = (pb.x - pa.x) - H * 0.05f, gh = (pb.y - pa.y) - H * 0.05f;
        const float gap = H * 0.012f;
        const float cw = (gw - gap * (cols - 1)) / cols;
        const float ch = (gh - gap * (rows - 1)) / rows;
        const float cs = fminf(cw, ch);
        for (int s = 0; s < 24; s++) {
            const int cx = s % cols, cy = s / cols;
            const ImVec2 a(gx + cx * (cw + gap), gy + cy * (ch + gap));
            const ImVec2 b(a.x + cw, a.y + ch);
            const int item = gSaveContext.inventory.items[s];
            const bool has = item != ITEM_NONE;
            const bool usable = has && SlotUsable(s);
            const bool sel = (s == sSelSlot);
            const float r = cs * 0.2f;
            if (sel) {
                dl->AddRectFilledMultiColor(a, b, kGold, kGold, kGoldDark, kGoldDark);
                dl->AddRect(a, b, IM_COL32(255, 255, 255, 140), r, 0, 2.0f);
            } else {
                dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, has ? 20 : 8), r);
                dl->AddRect(a, b, IM_COL32(255, 255, 255, has ? 36 : 14), r, 0, 1.0f);
            }
            if (has) {
                ImTextureID tex = ItemTexture(item);
                if (tex != nullptr) {
                    const float is = cs * 0.74f;
                    const ImVec2 c((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
                    dl->AddImage(tex, ImVec2(c.x - is * 0.5f, c.y - is * 0.5f), ImVec2(c.x + is * 0.5f, c.y + is * 0.5f),
                                 ImVec2(0, 0), ImVec2(1, 1), usable ? IM_COL32(255, 255, 255, 255) : IM_COL32(255, 255, 255, 70));
                }
                const int bt = ButtonOfSlot(s);
                if (bt != 0) {
                    static const char* kNames[4] = { "", "LB", "Y", "D\xe2\x96\xb6" };
                    const ImVec2 bc(b.x - cs * 0.17f, a.y + cs * 0.17f);
                    dl->AddCircleFilled(bc, cs * 0.15f, kGold);
                    TextCentered(dl, kNames[bt], bc, cs * 0.15f, IM_COL32(42, 33, 8, 255));
                }
                if (Tap(a, b)) {
                    sSelSlot = s;
                }
            }
        }

        // Detail panel
        const int item = (sSelSlot >= 0) ? gSaveContext.inventory.items[sSelSlot] : ITEM_NONE;
        const float dx = da.x + H * 0.03f, dy = da.y + H * 0.03f;
        if (item != ITEM_NONE) {
            ImTextureID tex = ItemTexture(item);
            const float is = H * 0.20f;
            if (tex != nullptr) {
                dl->AddImage(tex, ImVec2(dx, dy), ImVec2(dx + is, dy + is));
            }
            const std::string& name = SohUtils::GetItemName(item);
            Text(dl, name.c_str(), ImVec2(dx + is + H * 0.03f, dy + is * 0.12f), fs * 1.25f, IM_COL32(246, 217, 139, 255));
            char info[64] = "";
            if (item == ITEM_STICK || item == ITEM_NUT || item == ITEM_BOMB || item == ITEM_BOW || item == ITEM_SLINGSHOT ||
                item == ITEM_BOMBCHU || item == ITEM_BEAN) {
                snprintf(info, sizeof(info), "%s %d", T("Quantity", "Jumlah"), AMMO(item));
            }
            if (info[0] != '\0') {
                Text(dl, info, ImVec2(dx + is + H * 0.03f, dy + is * 0.12f + fs * 1.6f), fs * 0.9f, kTextDim);
            }
            if (!SlotUsable(sSelSlot)) {
                Text(dl, T("Cannot be used at this age", "Tidak bisa dipakai pada usia ini"),
                     ImVec2(dx, dy + is + H * 0.02f), fs * 0.9f, IM_COL32(229, 130, 130, 255));
            }

            // "Equip" buttons: LB (C-left), Y (C-down), D> (C-right)
            const float by0 = db.y - H * 0.12f, by1 = db.y - H * 0.03f;
            const float bw = ((db.x - da.x) - H * 0.06f - H * 0.02f * 2) / 3.0f;
            static const char* kBadges[3] = { "LB", "Y", "D\xe2\x96\xb6" };
            for (int i = 0; i < 3; i++) {
                const ImVec2 a(dx + i * (bw + H * 0.02f), by0);
                const ImVec2 b(a.x + bw, by1);
                const bool on = ButtonOfSlot(sSelSlot) == i + 1;
                Button(dl, a, b, on ? T("Equipped", "Terpasang") : T("Equip", "Pasang"), on, fs * 0.9f, kBadges[i]);
                if (Tap(a, b)) {
                    EquipToButton(sSelSlot, i + 1);
                }
            }
        } else {
            TextCentered(dl, T("Tap an item", "Ketuk sebuah item"), ImVec2((da.x + db.x) * 0.5f, (da.y + db.y) * 0.5f), fs,
                         kTextDim);
        }
    } else {
        Panel(dl, pa, db, H * 0.03f);
        static const char* kEn[5] = { "", "Equipment", "Quest", "Map", "Save" };
        static const char* kId[5] = { "", "Perlengkapan", "Misi", "Peta", "Simpan" };
        char msg[96];
        snprintf(msg, sizeof(msg), "%s: %s", T(kEn[sTab], kId[sTab]), T("coming in the next stage", "hadir di tahap berikutnya"));
        TextCentered(dl, msg, ImVec2((pa.x + db.x) * 0.5f, (pa.y + db.y) * 0.5f), fs * 1.1f, kTextDim);
    }

    // Bottom tab bar
    {
        static const char* kEn[5] = { "Items", "Equipment", "Quest", "Map", "Save" };
        static const char* kId[5] = { "Item", "Perlengkapan", "Misi", "Peta", "Simpan" };
        const float tw = W * 0.13f, th = H * 0.11f;
        const float total = tw * 5 + H * 0.012f * 4;
        float x = o.x + (W - total) * 0.5f - W * 0.04f;
        const float y = o.y + H * 0.82f;
        Panel(dl, ImVec2(x - H * 0.015f, y - H * 0.015f), ImVec2(x + total + H * 0.015f, y + th + H * 0.015f), H * 0.04f);
        for (int i = 0; i < 5; i++) {
            const ImVec2 a(x, y), b(x + tw, y + th);
            Button(dl, a, b, T(kEn[i], kId[i]), sTab == i, fs * 0.85f);
            if (Tap(a, b)) {
                sTab = i;
            }
            x += tw + H * 0.012f;
        }
        // Close: sends a Start press, which closes the pause menu the usual way
        const ImVec2 ca(o.x + W * 0.97f - W * 0.13f, y), cb(o.x + W * 0.97f, y + th);
        dl->AddRectFilled(ca, cb, IM_COL32(229, 72, 77, 40), th * 0.28f);
        dl->AddRect(ca, cb, IM_COL32(229, 72, 77, 150), th * 0.28f, 0, 1.5f);
        TextCentered(dl, T("Close", "Tutup"), ImVec2((ca.x + cb.x) * 0.5f, (ca.y + cb.y) * 0.5f), fs * 0.9f, kText);
        if (Tap(ca, cb) && sStartPhase == 0) {
            TouchHud_SetButton(kBtnStart, 1);
            sStartPhase = 1;
        }
    }
}
