// Carousel item strip (remake style): darkened background, square slots in a row with the selected one
// larger and gold, arrows, item name, position bar and a "Select" hint. Drawn with the foreground draw list,
// same as OcarinaSongMenu.
#include "RemakeControls.h"

#include <ship/Context.h>
#include <fast/Fast3dGui.h>
#include <imgui.h>
#include <SDL2/SDL.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;
}


namespace {

float sFade = 0.0f;         // 0 = invisible, 1 = fully visible
float sScroll = 0.0f;       // position (in items) the strip is showing, animated
bool sScrollValid = false;  // false = next opening starts already at the current item, without sliding
bool sLastSortByType = false; // to detect the sort change and not slide through the reshuffled strip

// Navi icon on D-Pad up (filled by RemakeControls_SetNaviIcon, called by Interface_Draw)
int sNaviX = 0;            // slot center, in HUD units (320x240)
int sNaviY = 0;
int sNaviAlpha = 0;        // alpha do D-Pad (0-255)
bool sNaviCalling = false; // the game's naviCalling
float sNaviLit = 0.0f;     // 0 = off, 1 = on (smoothly animates between the two)

std::shared_ptr<Fast::Fast3dGui> GetFastGui() {
    return std::dynamic_pointer_cast<Fast::Fast3dGui>(Ship::Context::GetRawInstance()->GetWindow()->GetGui());
}

// Registers the item icon in ImGui the first time it is used (same table as the HUD: gItemIcons).
ImTextureID GetItemTexture(int item) {
    static bool sRegistered[256] = {};
    if (item < 0 || item >= ITEM_NONE) {
        return nullptr;
    }
    auto gui = GetFastGui();
    if (gui == nullptr) {
        return nullptr;
    }
    char name[32];
    snprintf(name, sizeof(name), "RemakeItem_%d", item);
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

// Same rule as the original HUD (Interface_DrawAmmoCount): which items show a quantity and when it is "full".
bool GetAmmoInfo(int item, int* outAmmo, bool* outFull) {
    int i = item;
    if (i >= ITEM_BOW_ARROW_FIRE && i <= ITEM_BOW_ARROW_LIGHT) {
        i = ITEM_BOW; // magic arrows show the bow's quantity
    }
    if (!(i == ITEM_STICK || i == ITEM_NUT || i == ITEM_BOMB || i == ITEM_BOW || i == ITEM_SLINGSHOT ||
          i == ITEM_BOMBCHU || i == ITEM_BEAN)) {
        return false;
    }
    const int ammo = AMMO(i);
    *outAmmo = ammo;
    *outFull = (i == ITEM_BOW && ammo == CUR_CAPACITY(UPG_QUIVER)) ||
               (i == ITEM_BOMB && ammo == CUR_CAPACITY(UPG_BOMB_BAG)) ||
               (i == ITEM_SLINGSHOT && ammo == CUR_CAPACITY(UPG_BULLET_BAG)) ||
               (i == ITEM_STICK && ammo == CUR_CAPACITY(UPG_STICKS)) ||
               (i == ITEM_NUT && ammo == CUR_CAPACITY(UPG_NUTS)) || (i == ITEM_BOMBCHU && ammo == 50) ||
               (i == ITEM_BEAN && ammo == 15);
    return true;
}

// Item name, by the game's inventory item numbering (same values as ITEM_*).
const char* GetItemName(int item) {
    switch (item) {
        case 0x00: return "Deku Stick";
        case 0x01: return "Deku Nut";
        case 0x02: return "Bomb";
        case 0x03: return "Fairy Bow";
        case 0x04: return "Fire Arrow";
        case 0x05: return "Din's Fire";
        case 0x06: return "Fairy Slingshot";
        case 0x07: return "Fairy Ocarina";
        case 0x08: return "Ocarina of Time";
        case 0x09: return "Bombchu";
        case 0x0A: return "Hookshot";
        case 0x0B: return "Longshot";
        case 0x0C: return "Ice Arrow";
        case 0x0D: return "Farore's Wind";
        case 0x0E: return "Boomerang";
        case 0x0F: return "Lens of Truth";
        case 0x10: return "Magic Beans";
        case 0x11: return "Megaton Hammer";
        case 0x12: return "Light Arrow";
        case 0x13: return "Nayru's Love";
        case 0x14: return "Empty Bottle";
        case 0x15: return "Red Potion";
        case 0x16: return "Green Potion";
        case 0x17: return "Blue Potion";
        case 0x18: return "Fairy";
        case 0x19: return "Fish";
        case 0x1A: return "Lon Lon Milk";
        case 0x1B: return "Ruto's Letter";
        case 0x1C: return "Blue Fire";
        case 0x1D: return "Bug";
        case 0x1E: return "Big Poe";
        case 0x1F: return "Lon Lon Milk (Half)";
        case 0x20: return "Poe";
        case 0x21: return "Weird Egg";
        case 0x22: return "Cucco";
        case 0x23: return "Zelda's Letter";
        case 0x24: return "Keaton Mask";
        case 0x25: return "Skull Mask";
        case 0x26: return "Spooky Mask";
        case 0x27: return "Bunny Hood";
        case 0x28: return "Goron Mask";
        case 0x29: return "Zora Mask";
        case 0x2A: return "Gerudo Mask";
        case 0x2B: return "Mask of Truth";
        case 0x2C: return "SOLD OUT";
        case 0x2D: return "Pocket Egg";
        case 0x2E: return "Pocket Cucco";
        case 0x2F: return "Cojiro";
        case 0x30: return "Odd Mushroom";
        case 0x31: return "Odd Potion";
        case 0x32: return "Poacher's Saw";
        case 0x33: return "Broken Goron's Sword";
        case 0x34: return "Prescription";
        case 0x35: return "Eyeball Frog";
        case 0x36: return "Eye Drops";
        case 0x37: return "Claim Check";
        default: return "";
    }
}

float TextWidth(const char* text, float fs) {
    return ImGui::CalcTextSize(text).x * fs / ImGui::GetFontSize();
}

// Text centered on 'center' (horizontal and vertical), with a dark shadow.
void DrawTextCentered(ImDrawList* dl, const char* text, ImVec2 center, float fs, ImU32 col) {
    const ImVec2 p(center.x - TextWidth(text, fs) * 0.5f, center.y - fs * 0.5f);
    const ImU32 shadow = IM_COL32(0, 0, 0, (col >> IM_COL32_A_SHIFT) & 0xFF);
    const float off = fmaxf(1.0f, fs * 0.05f);
    dl->AddText(ImGui::GetFont(), fs, ImVec2(p.x + off, p.y + off), shadow, text);
    dl->AddText(ImGui::GetFont(), fs, p, col, text);
}

// Button names for the HUD: family 0 = Xbox, 1 = PlayStation, 2 = Nintendo. "Automatic" follows the first
// connected gamepad (Xbox names when there is none, e.g. touch controls).
int ButtonFamily() {
    const int mode = CVarGetInteger(CVAR_ENHANCEMENT("RemakeControlsLabels"), 0);
    if (mode > 0) {
        return mode - 1;
    }
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i)) {
            continue;
        }
        switch (SDL_GameControllerTypeForIndex(i)) {
            case SDL_CONTROLLER_TYPE_PS3:
            case SDL_CONTROLLER_TYPE_PS4:
            case SDL_CONTROLLER_TYPE_PS5:
                return 1;
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
                return 2;
            default:
                return 0;
        }
    }
    return 0;
}

// Octagon with cut corners (the item frame of the remake HUD).
void AddOctagon(ImDrawList* dl, ImVec2 mn, ImVec2 mx, float cut, ImU32 fill, ImU32 border, float thick) {
    const ImVec2 pts[8] = { { mn.x + cut, mn.y }, { mx.x - cut, mn.y }, { mx.x, mn.y + cut }, { mx.x, mx.y - cut },
                            { mx.x - cut, mx.y }, { mn.x + cut, mx.y }, { mn.x, mx.y - cut }, { mn.x, mn.y + cut } };
    dl->AddConvexPolyFilled(pts, 8, fill);
    dl->AddPolyline(pts, 8, border, ImDrawFlags_Closed, thick);
}

// Focused item in the top-right corner (remake style): dark octagonal frame with the icon, the quantity at the
// bottom right, the shoulder button name and position dots above, and the use-button name below.
// Follows the opacity of the original HUD's C-left (fades and darkens along with the HUD).
void DrawCornerItem() {
    // Fine adjustment (fractions of screen height)
    const float kSize = 0.112f;        // side of the frame
    const float kMarginRight = 0.080f; // distance from the right edge
    const float kTop = 0.062f;         // distance from the top to the frame

    if (!RemakeControls_IsEnabled() || gPlayState == nullptr || RemakeControls_IsCornerHidden()) {
        return;
    }
    if (gSaveContext.gameMode != GAMEMODE_NORMAL) {
        return;
    }
    // Pause menu (and debug menu) open: the corner item disappears, otherwise it covers the rupees.
    // The carousel does not use pauseCtx (it is just Play_Update's isPaused), so it is unaffected.
    if (gPlayState->pauseCtx.state != 0 || gPlayState->pauseCtx.debugState != 0) {
        return;
    }
    // With no focused item the frame still shows, empty (just frame and labels), as in the remake
    const int item = gSaveContext.equips.buttonItems[1];
    const bool hasItem = item < 0xF0;
    const float alpha = (float)gPlayState->interfaceCtx.cLeftAlpha / 255.0f;
    if (alpha <= 0.01f) {
        return;
    }

    static const char* kShoulder[3] = { "RB", "R1", "R" };
    static const char* kTrigger[3] = { "RT", "R2", "ZR" };
    const int family = ButtonFamily();

    ImGuiViewport* vp = ImGui::GetMainViewport();
    // ImGui BACKGROUND layer: above the game, but behind the SoH menu (like the real HUD)
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const float W = vp->Size.x;
    const float H = vp->Size.y;
    const float size = H * kSize;
    const ImVec2 mn(vp->Pos.x + W - H * kMarginRight - size, vp->Pos.y + H * kTop);
    const ImVec2 mx(mn.x + size, mn.y + size);
    const ImVec2 c((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f);
    const int a255 = (int)(255.0f * alpha);

    // Nearly black octagon with a thin light border
    AddOctagon(dl, mn, mx, size * 0.16f, IM_COL32(8, 8, 8, (int)(225.0f * alpha)),
               IM_COL32(200, 200, 200, (int)(190.0f * alpha)), fmaxf(1.0f, size * 0.022f));

    // Item icon (large, almost the size of the frame)
    ImTextureID tex = hasItem ? GetItemTexture(item) : nullptr;
    if (tex) {
        const float is = size * 0.86f;
        dl->AddImage(tex, ImVec2(c.x - is * 0.5f, c.y - is * 0.5f), ImVec2(c.x + is * 0.5f, c.y + is * 0.5f),
                     ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, a255));
    }

    // Quantity in the bottom right corner (large number)
    int ammo = 0;
    bool full = false;
    if (hasItem && GetAmmoInfo(item, &ammo, &full)) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", ammo);
        const float fs = size * 0.40f;
        ImU32 col = IM_COL32(255, 255, 255, a255);
        if (ammo == 0) {
            col = IM_COL32(255, 90, 90, a255);
        } else if (full) {
            col = IM_COL32(120, 255, 120, a255);
        }
        const float tw = TextWidth(buf, fs);
        DrawTextCentered(dl, buf, ImVec2(mx.x - size * 0.12f - tw * 0.5f, mx.y - size * 0.10f - fs * 0.5f), fs, col);
    }

    // Above the frame: shoulder button name, then three position dots (where the focused item sits in the list)
    {
        const float bh = size * 0.19f;
        const float bw = bh * (strlen(kShoulder[family]) > 1 ? 1.5f : 1.1f);
        const float cy = mn.y - size * 0.09f - bh * 0.5f;
        const ImVec2 bmn(mn.x + size * 0.12f, cy - bh * 0.5f);
        const ImVec2 bmx(bmn.x + bw, cy + bh * 0.5f);
        dl->AddRectFilled(bmn, bmx, IM_COL32(225, 225, 225, (int)(235.0f * alpha)), bh * 0.3f);
        DrawTextCentered(dl, kShoulder[family], ImVec2((bmn.x + bmx.x) * 0.5f, cy), bh * 0.72f,
                         IM_COL32(30, 30, 30, a255));
        int slots[ARRAY_COUNT(gSaveContext.inventory.items)];
        const int count = RemakeControls_GetCarouselSlots(slots, (int)ARRAY_COUNT(slots));
        int pos = 0;
        for (int i = 0; i < count; i++) {
            if (slots[i] == gSaveContext.equips.cButtonSlots[0]) {
                pos = i;
            }
        }
        const int lit = count > 1 ? (pos * 3) / count : 0;
        const float ds = bh * 0.36f;
        for (int i = 0; i < 3; i++) {
            const float dx = bmx.x + bh * 0.45f + i * ds * 1.9f;
            dl->AddRectFilled(ImVec2(dx, cy - ds * 0.5f), ImVec2(dx + ds, cy + ds * 0.5f),
                              i == lit ? IM_COL32(235, 235, 235, a255) : IM_COL32(150, 150, 150, (int)(130.0f * alpha)),
                              ds * 0.2f);
        }
    }

    // Use-button name in a light box at the bottom right, overlapping the frame edge
    {
        const float bh = size * 0.22f;
        const float bw = bh * 1.5f;
        const ImVec2 bmx(mx.x + size * 0.02f, mx.y + bh * 0.62f);
        const ImVec2 bmn(bmx.x - bw, bmx.y - bh);
        dl->AddRectFilled(bmn, bmx, IM_COL32(235, 235, 235, (int)(240.0f * alpha)), bh * 0.3f);
        DrawTextCentered(dl, kTrigger[family], ImVec2((bmn.x + bmx.x) * 0.5f, (bmn.y + bmx.y) * 0.5f), bh * 0.7f,
                         IM_COL32(30, 30, 30, a255));
    }
}

// Builds a polygon in the shape of a rotated ellipse (for Navi's wings).
void MakeEllipse(ImVec2* pts, int n, ImVec2 c, float rx, float ry, float rot) {
    const float cr = cosf(rot);
    const float sr = sinf(rot);
    for (int i = 0; i < n; i++) {
        const float t = 6.2831853f * (float)i / (float)n;
        const float x = rx * cosf(t);
        const float y = ry * sinf(t);
        pts[i] = ImVec2(c.x + x * cr - y * sr, c.y + x * sr + y * cr);
    }
}

// Navi icon on the D-Pad up slot: dimmed (bluish gray) when she is not calling, lit (bluish white, with
// glow) when she does "Hey, Listen". Follows the HUD's D-Pad position and its opacity.
void DrawNaviIcon() {
    // Fine tuning
    const float kSizeUnits = 16.0f; // side of the slot (same as the other D-Pad items), in HUD units
    const float kScale = 1.0f;      // drawing size multiplier
    const float kOffsetX = 0.0f;    // extra offset, in HUD units
    const float kOffsetY = 0.0f;

    if (!RemakeControls_IsEnabled() || gPlayState == nullptr) {
        return;
    }
    if (gSaveContext.gameMode != GAMEMODE_NORMAL) {
        return;
    }
    if (gPlayState->pauseCtx.state != 0 || gPlayState->pauseCtx.debugState != 0) {
        return; // pause menu open: the HUD's D-Pad also disappears
    }
    if (sNaviX < -1000) {
        return; // D-Pad escondido em Cosmetics
    }
    const float hudAlpha = (float)sNaviAlpha / 255.0f;
    if (hudAlpha <= 0.01f) {
        return;
    }

    const ImGuiIO& io = ImGui::GetIO();
    const float dt = fminf(io.DeltaTime, 0.1f);
    const float target = sNaviCalling ? 1.0f : 0.0f;
    sNaviLit += (target - sNaviLit) * fminf(1.0f, dt * 14.0f);
    const float lit = sNaviLit;
    // Slight pulse while lit
    const float pulse = 1.0f - 0.12f * lit * (0.5f + 0.5f * sinf((float)ImGui::GetTime() * 9.0f));

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImDrawList* dl = ImGui::GetBackgroundDrawList(); // behind the SoH menu, like the rest of the HUD
    const float W = vp->Size.x;
    const float H = vp->Size.y;
    // 1 HUD unit = H/240 pixels; x = 160 is the screen center
    const float unit = H / 240.0f;
    const float s = kSizeUnits * kScale * unit;
    const ImVec2 c(vp->Pos.x + W * 0.5f + ((float)sNaviX + kOffsetX - 160.0f) * unit,
                   vp->Pos.y + ((float)sNaviY + kOffsetY) * unit);

    auto mix = [&](int dim, int on) { return dim + (int)((float)(on - dim) * lit); };

    // Glow around it (only when lit)
    if (lit > 0.02f) {
        const float glowA = lit * pulse * hudAlpha;
        dl->AddCircleFilled(c, s * 0.62f, IM_COL32(110, 190, 255, (int)(22.0f * glowA)), 32);
        dl->AddCircleFilled(c, s * 0.46f, IM_COL32(130, 205, 255, (int)(40.0f * glowA)), 32);
        dl->AddCircleFilled(c, s * 0.33f, IM_COL32(170, 225, 255, (int)(70.0f * glowA)), 32);
    }

    // Four wings: a top pair (larger) and a bottom pair (smaller)
    const int wingA = (int)((float)mix(110, 215) * hudAlpha);
    const ImU32 wingCol = IM_COL32(mix(85, 215), mix(100, 240), mix(120, 255), wingA);
    ImVec2 pts[14];
    MakeEllipse(pts, 14, ImVec2(c.x - s * 0.36f, c.y - s * 0.12f), s * 0.30f, s * 0.13f, 0.46f);
    dl->AddConvexPolyFilled(pts, 14, wingCol);
    MakeEllipse(pts, 14, ImVec2(c.x + s * 0.36f, c.y - s * 0.12f), s * 0.30f, s * 0.13f, -0.46f);
    dl->AddConvexPolyFilled(pts, 14, wingCol);
    MakeEllipse(pts, 14, ImVec2(c.x - s * 0.30f, c.y + s * 0.10f), s * 0.20f, s * 0.09f, -0.40f);
    dl->AddConvexPolyFilled(pts, 14, wingCol);
    MakeEllipse(pts, 14, ImVec2(c.x + s * 0.30f, c.y + s * 0.10f), s * 0.20f, s * 0.09f, 0.40f);
    dl->AddConvexPolyFilled(pts, 14, wingCol);

    // Body: halo and core
    dl->AddCircleFilled(c, s * 0.26f, IM_COL32(mix(60, 130), mix(80, 200), mix(110, 255), (int)((float)mix(70, 170) * hudAlpha)), 24);
    dl->AddCircleFilled(c, s * 0.15f, IM_COL32(mix(110, 255), mix(130, 255), mix(160, 255), (int)(255.0f * hudAlpha)), 20);
}

} // namespace

// Called by Interface_Draw (z_parameter.c) every frame.
extern "C" void RemakeControls_SetNaviIcon(int x, int y, int alpha, int lit) {
    sNaviX = x;
    sNaviY = y;
    sNaviAlpha = alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha);
    sNaviCalling = lit != 0;
}


void RemakeControlsOverlay_Draw() {
    DrawCornerItem(); // drawn before the carousel: the carousel's darkening passes over it
    DrawNaviIcon();
    const ImGuiIO& io = ImGui::GetIO();
    const float dt = fminf(io.DeltaTime, 0.1f);

    // Fade in and out (smoothed, independent of game speed, which is paused)
    const bool open = RemakeControls_IsCarouselOpen();
    sFade += ((open ? 1.0f : 0.0f) - sFade) * fminf(1.0f, dt * 18.0f);
    if (!open && sFade < 0.02f) {
        sFade = 0.0f;
        sScrollValid = false;
        return;
    }

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float W = vp->Size.x;
    const float H = vp->Size.y;

    // Darkened background (the blur comes in a separate step)
    dl->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + W, vp->Pos.y + H), IM_COL32(0, 0, 0, (int)(165.0f * sFade)));

    // Inventory items usable at the current age, in the chosen order (slots or by type)
    int slots[ARRAY_COUNT(gSaveContext.inventory.items)];
    const int count = RemakeControls_GetCarouselSlots(slots, (int)ARRAY_COUNT(slots));
    int sel = -1;
    const int equipped = gSaveContext.equips.cButtonSlots[0];
    for (int i = 0; i < count; i++) {
        if (slots[i] == equipped) {
            sel = i;
            break;
        }
    }
    if (count == 0) {
        // No usable item: shows an empty slot in the center instead of just darkening the screen
        const float ecx = vp->Pos.x + W * 0.5f;
        const float ecy = vp->Pos.y + H * 0.47f;
        const float esize = H * 0.134f * 1.12f;
        const float ehalf = esize * 0.5f;
        const ImVec2 emn(ecx - ehalf, ecy - ehalf);
        const ImVec2 emx(ecx + ehalf, ecy + ehalf);
        const float eround = esize * 0.05f;
        const float einset = esize * 0.04f;
        const int ea = (int)(255.0f * sFade);
        dl->AddRectFilled(emn, emx, IM_COL32(46, 36, 24, (int)(235.0f * sFade)), eround);
        dl->AddRect(emn, emx, IM_COL32(18, 13, 8, ea), eround, 0, 2.0f);
        dl->AddRect(ImVec2(emn.x + einset, emn.y + einset), ImVec2(emx.x - einset, emx.y - einset),
                    IM_COL32(96, 78, 50, (int)(170.0f * sFade)), eround, 0, 1.0f);
        dl->AddRect(emn, emx, IM_COL32(255, 255, 255, ea), eround, 0, 3.0f);
        return;
    }
    if (sel < 0) {
        sel = 0; // only for an instant, until automatic focus takes effect
    }

    // Sort changed: the strip jumps straight to the item's new position, without sliding
    const bool sortByType = RemakeControls_IsSortByType();
    if (sortByType != sLastSortByType) {
        sLastSortByType = sortByType;
        sScrollValid = false;
    }

    // Slides to the selected item by the shortest path (the list wraps around, like L/R)
    if (!sScrollValid) {
        sScroll = (float)sel;
        sScrollValid = true;
    }
    float delta = (float)sel - sScroll;
    const float halfCount = 0.5f * (float)count;
    while (delta > halfCount) {
        delta -= (float)count;
    }
    while (delta < -halfCount) {
        delta += (float)count;
    }
    sScroll += delta * fminf(1.0f, dt * 16.0f);
    if (sScroll < 0.0f) {
        sScroll += (float)count;
    }
    if (sScroll >= (float)count) {
        sScroll -= (float)count;
    }

    // Proportional measures relative to screen height (values taken from the reference image, 1080p)
    const float cx = vp->Pos.x + W * 0.5f;
    const float cy = vp->Pos.y + H * 0.47f;
    const float slotBase = H * 0.134f; // side of a regular slot
    const float spacing = H * 0.213f;  // distance between slot centers

    auto drawSlot = [&](int pos) {
        const int idx = ((pos % count) + count) % count;
        const int item = gSaveContext.inventory.items[slots[idx]];
        const float d = fabsf((float)pos - sScroll);
        const float focus = fmaxf(0.0f, 1.0f - d); // 1 = at the center, 0 = one item or more away
        float alpha = 0.55f + 0.45f * focus;
        if (d > 2.0f) {
            alpha *= fmaxf(0.0f, 3.0f - d); // fades out at the ends of the strip
        }
        alpha *= sFade;
        if (alpha <= 0.01f) {
            return;
        }

        const float size = slotBase * (1.0f + 0.12f * focus);
        const float half = size * 0.5f;
        const ImVec2 c(cx + ((float)pos - sScroll) * spacing, cy);
        const ImVec2 mn(c.x - half, c.y - half);
        const ImVec2 mx(c.x + half, c.y + half);
        const float round = size * 0.05f;

        // Fill: dark brown on a regular slot, light gold on the selected one
        const int fr = (int)(46.0f + 130.0f * focus);
        const int fg = (int)(36.0f + 102.0f * focus);
        const int fb = (int)(24.0f + 42.0f * focus);
        dl->AddRectFilled(mn, mx, IM_COL32(fr, fg, fb, (int)(235.0f * alpha)), round);

        // Glow around the selected one
        if (focus > 0.01f) {
            for (int g = 3; g >= 1; g--) {
                const float o = (float)g * size * 0.025f;
                dl->AddRect(ImVec2(mn.x - o, mn.y - o), ImVec2(mx.x + o, mx.y + o),
                            IM_COL32(255, 255, 255, (int)(34.0f * focus * sFade)), round + o, 0, 2.0f);
            }
        }

        // Frame: dark border, inner fillet and ornamented corners
        const float inset = size * 0.04f;
        dl->AddRect(mn, mx, IM_COL32(18, 13, 8, (int)(255.0f * alpha)), round, 0, 2.0f);
        dl->AddRect(ImVec2(mn.x + inset, mn.y + inset), ImVec2(mx.x - inset, mx.y - inset),
                    IM_COL32(96, 78, 50, (int)(170.0f * alpha)), round, 0, 1.0f);
        const float cs = size * 0.07f;
        const ImU32 cornerCol = IM_COL32(120, 98, 62, (int)(220.0f * alpha));
        dl->AddRectFilled(ImVec2(mn.x + inset, mn.y + inset), ImVec2(mn.x + inset + cs, mn.y + inset + cs), cornerCol);
        dl->AddRectFilled(ImVec2(mx.x - inset - cs, mn.y + inset), ImVec2(mx.x - inset, mn.y + inset + cs), cornerCol);
        dl->AddRectFilled(ImVec2(mn.x + inset, mx.y - inset - cs), ImVec2(mn.x + inset + cs, mx.y - inset), cornerCol);
        dl->AddRectFilled(ImVec2(mx.x - inset - cs, mx.y - inset - cs), ImVec2(mx.x - inset, mx.y - inset), cornerCol);
        if (focus > 0.01f) {
            dl->AddRect(mn, mx, IM_COL32(255, 255, 255, (int)(255.0f * focus * sFade)), round, 0, 3.0f);
        }

        // Item icon
        ImTextureID tex = GetItemTexture(item);
        if (tex) {
            const float is = size * 0.74f;
            dl->AddImage(tex, ImVec2(c.x - is * 0.5f, c.y - is * 0.5f), ImVec2(c.x + is * 0.5f, c.y + is * 0.5f),
                         ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, (int)(255.0f * alpha)));
        }

        // Amount in the bottom-right corner of the slot
        int ammo = 0;
        bool full = false;
        if (GetAmmoInfo(item, &ammo, &full)) {
            char buf[8];
            snprintf(buf, sizeof(buf), "%d", ammo);
            const float fs = size * 0.27f;
            const int a = (int)(255.0f * alpha);
            ImU32 col = IM_COL32(255, 255, 255, a);
            if (ammo == 0) {
                col = IM_COL32(255, 90, 90, a);
            } else if (full) {
                col = IM_COL32(120, 255, 120, a);
            }
            const float tw = TextWidth(buf, fs);
            DrawTextCentered(dl, buf, ImVec2(mx.x - size * 0.07f - tw * 0.5f, mx.y - size * 0.07f - fs * 0.5f), fs, col);
        }
    };

    // Up to 7 visible slots (fewer if the inventory has fewer); the center one is drawn last
    const int base = (int)roundf(sScroll);
    int lo = -3;
    int hi = 3;
    if (count < 7) {
        lo = -((count - 1) / 2);
        hi = lo + count - 1;
    }
    for (int k = lo; k <= hi; k++) {
        if (fabsf((float)(base + k) - sScroll) >= 0.5f) {
            drawSlot(base + k);
        }
    }
    for (int k = lo; k <= hi; k++) {
        if (fabsf((float)(base + k) - sScroll) < 0.5f) {
            drawSlot(base + k);
        }
    }

    const int fadeA = (int)(255.0f * sFade);

    // Arrows on both sides of the selected slot
    {
        const float ax = slotBase * 0.80f;
        const float aw = slotBase * 0.08f;
        const float ah = slotBase * 0.20f;
        const ImU32 col = IM_COL32(255, 255, 255, fadeA);
        dl->AddTriangleFilled(ImVec2(cx - ax - aw, cy), ImVec2(cx - ax, cy - ah * 0.5f), ImVec2(cx - ax, cy + ah * 0.5f),
                              col);
        dl->AddTriangleFilled(ImVec2(cx + ax + aw, cy), ImVec2(cx + ax, cy - ah * 0.5f), ImVec2(cx + ax, cy + ah * 0.5f),
                              col);
    }

    // Name of the selected item
    const char* name = GetItemName(gSaveContext.inventory.items[slots[sel]]);
    if (name[0] != '\0') {
        DrawTextCentered(dl, name, ImVec2(cx, cy + H * 0.206f), H * 0.052f, IM_COL32(255, 255, 255, fadeA));
    }

    // Position bar: track with a marker that moves with the selected item
    {
        const float bw = H * 0.14f;
        const float bh = H * 0.008f;
        const float by = cy + H * 0.262f;
        const float left = cx - bw * 0.5f;
        dl->AddRectFilled(ImVec2(left, by - bh * 0.5f), ImVec2(left + bw, by + bh * 0.5f),
                          IM_COL32(255, 255, 255, (int)(45.0f * sFade)), bh * 0.5f);
        const float tw = bw * 0.2f;
        float t = 0.5f;
        if (count > 1) {
            t = fminf(1.0f, fmaxf(0.0f, sScroll / (float)(count - 1)));
        }
        const float tx = left + t * (bw - tw);
        dl->AddRectFilled(ImVec2(tx, by - bh * 0.5f), ImVec2(tx + tw, by + bh * 0.5f), IM_COL32(240, 200, 110, fadeA),
                          bh * 0.5f);
    }

    // Hint "Select" with the L and R keys
    {
        const char* label = "Select";
        const float fs = H * 0.028f;
        const float r = H * 0.014f;
        const float gap = H * 0.012f;
        const float between = H * 0.006f;
        const float tw = TextWidth(label, fs);
        const float total = tw + gap + 4.0f * r + between;
        // D-Pad left/right (or the left stick) pick the item while the quick select is held
        const float y = cy + H * 0.308f;
        const float startX = cx - total * 0.5f;
        DrawTextCentered(dl, label, ImVec2(startX + tw * 0.5f, y), fs, IM_COL32(255, 255, 255, fadeA));
        for (int i = 0; i < 2; i++) {
            const ImVec2 kc(startX + tw + gap + r + (float)i * (2.0f * r + between), y);
            dl->AddCircleFilled(kc, r, IM_COL32(255, 255, 255, (int)(235.0f * sFade)), 24);
            const float t = r * 0.5f;
            const float d = i == 0 ? -1.0f : 1.0f;
            dl->AddTriangleFilled(ImVec2(kc.x + d * t, kc.y), ImVec2(kc.x - d * t * 0.6f, kc.y - t),
                                  ImVec2(kc.x - d * t * 0.6f, kc.y + t), IM_COL32(30, 30, 30, fadeA));
        }
    }

    // Sort: dots (one per mode, current one lit), mode name and a "Sort" hint with the Y key.
    // Position and sizes are H fractions, easy to adjust here.
    {
        const char* modeNames[2] = { "Default", "By Type" };
        const char* label = modeNames[sortByType ? 1 : 0];
        const char* hint = "Sort";
        const float fs = H * 0.028f;
        const float r = H * 0.014f;
        const float dotR = H * 0.0045f;
        const float dotGap = H * 0.010f;
        const float gap = H * 0.012f;
        const float bigGap = H * 0.030f;
        const float y = cy + H * 0.352f;
        // Fixed width for the mode name: the line does not shift when the text changes
        const float labelW = fmaxf(TextWidth(modeNames[0], fs), TextWidth(modeNames[1], fs));
        const float hintW = TextWidth(hint, fs);
        const float dotsW = 4.0f * dotR + dotGap;
        const float total = dotsW + gap + labelW + bigGap + hintW + gap + 2.0f * r;
        float x = cx - total * 0.5f;

        for (int i = 0; i < 2; i++) {
            const bool on = (i == (sortByType ? 1 : 0));
            dl->AddCircleFilled(ImVec2(x + dotR + (float)i * (2.0f * dotR + dotGap), y), dotR,
                                IM_COL32(255, 255, 255, (int)((on ? 255.0f : 70.0f) * sFade)), 12);
        }
        x += dotsW + gap;
        DrawTextCentered(dl, label, ImVec2(x + labelW * 0.5f, y), fs, IM_COL32(255, 255, 255, fadeA));
        x += labelW + bigGap;
        DrawTextCentered(dl, hint, ImVec2(x + hintW * 0.5f, y), fs, IM_COL32(255, 255, 255, fadeA));
        x += hintW + gap;
        const ImVec2 kc(x + r, y);
        dl->AddCircleFilled(kc, r, IM_COL32(255, 255, 255, (int)(235.0f * sFade)), 24);
        DrawTextCentered(dl, "X", kc, r * 1.45f,
                         IM_COL32(30, 30, 30, fadeA));
    }
}
