// Standalone ReDemake Glass pause menu.
//
// This is a second pause menu that stands on its own: when Glass is active,
// KaleidoScope_Draw calls KaleidoScope_GlassDraw instead of drawing the old
// tabbed pages, info panel, detail panels and Map sidebar, so nothing is
// stacked or duplicated. It shares the kaleido lifecycle (open/close states,
// page indices, save prompt, load flow, QuestLog, Link framebuffer) and the
// single item assignment model (ItemAssign.h), but owns its layout, focus
// zones and input.
//
// Every element is a colour fill, a scanline polygon (rings, hearts,
// hexagons), the tab font, or a verified item icon. The IA8 quest disc
// texture that garbled in the old stacked chrome is never used here.
//
// Layout reserves space for the left rail and the bottom bar; the same rect
// functions feed drawing and hit-testing, so what is drawn is what is tapped.

#include "z_kaleido_scope.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/controls/TouchHud.h"
#include "soh/Enhancements/controls/ItemAssign.h"

// Defined in soh/soh/OTRGlobals.cpp (C linkage). Declared directly instead of
// including OTRGlobals.h: in C mode that header also declares the randomizer
// item-table API, so it only parses after the full global.h type set.
s16 OTRGetRectDimensionFromLeftEdge(f32 v);
s16 OTRGetRectDimensionFromRightEdge(f32 v);

// Defined in soh/soh/SohGui/Menu.cpp and QuestLog.cpp (C linkage)
void SohGui_ToggleMenuFromPause(void);
int RemakeControls_IsEnabled(void);
int QuestLog_IsOpen(void);
void QuestLog_OpenFromPause(void);

#define GLASS_RAIL_W 58
#define GLASS_RAIL_Y0 44 // hearts live above the rail, clear of the page title
#define GLASS_RAIL_STEP 32
#define GLASS_RAIL_COUNT 5
#define GLASS_BAR_Y 214
#define GLASS_BAR_H 22
#define GLASS_BAR_COUNT 5 // Back, Save, Load, Settings, OK
#define GLASS_CONTENT_Y0 24
#define GLASS_CONTENT_Y1 208

enum GlassZone { GLASS_ZONE_CONTENT, GLASS_ZONE_RAIL, GLASS_ZONE_BAR, GLASS_ZONE_PICKER, GLASS_ZONE_PANEL };
enum GlassPanel { GLASS_PANEL_NONE, GLASS_PANEL_SLOTS, GLASS_PANEL_CONFIRM, GLASS_PANEL_SAVE, GLASS_PANEL_CONTINUE };

static const u8 sGlassRailPages[GLASS_RAIL_COUNT] = { PAUSE_QUEST, PAUSE_EQUIP, PAUSE_ITEM, PAUSE_MAP, 0xFF };

static s32 sZone = GLASS_ZONE_CONTENT;
static s32 sRailIndex = 2;
static s32 sBarIndex = 1;
static s32 sPendingPage = -1;   // tab target still being stepped to, -1 = none
static s32 sDeferredAction = 0; // Back/OK held until a pending tab jump arrives
static s32 sSlideOffset = 0;    // content slide-in after a tab change (screen units)
static s32 sLastPage = -1;
static s32 sEquipCategory = -1; // equipment row whose picker is open, -1 = none
static s32 sEquipPreviewSlot = -1;
static s32 sPanelView = GLASS_PANEL_NONE;
static s32 sPanelIndex = 0;
static s32 sPanelSlot = 0;
static s32 sStickPrevX = 0;
static s32 sStickPrevY = 0;
static s32 sCollectionTab = 0; // 0 collection, 1 ocarina songs
static s32 sPrevPauseState = 0;
static bool sTouchGestureActive = false;
static s32 sTouchGestureId = -1;
static f32 sTouchDownX = 0.0f;
static f32 sTouchDownY = 0.0f;
static f32 sTouchMaxDevX = 0.0f;
static f32 sTouchMaxDevY = 0.0f;

static void GlassClosePicker(void);
static void GlassSaveSync(PlayState* play);

static bool GlassIndonesian(void) {
    return gSaveContext.language == LANGUAGE_INDONESIAN_SETTING;
}

static const char* GlassText(const char* en, const char* id) {
    return GlassIndonesian() ? id : en;
}

static void GlassSfx(u16 sfxId) {
    Audio_PlaySfxGeneral(sfxId, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultReverb);
}

static u8 GlassAlpha(PlayState* play) {
    return (play->pauseCtx.alpha > 255) ? 255 : (u8)play->pauseCtx.alpha;
}

// ---------------------------------------------------------------------------------------------------------------
// Geometry: one source for draw and hit-test
// ---------------------------------------------------------------------------------------------------------------
static void GlassEdges(s32* left, s32* right) {
    *left = OTRGetRectDimensionFromLeftEdge(0);
    *right = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
}

static void GlassContentRect(s32* x0, s32* x1) {
    s32 left, right;
    GlassEdges(&left, &right);
    *x0 = left + 4 + GLASS_RAIL_W + 8;
    *x1 = right - 8;
}

static void GlassRailRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 left, right;
    GlassEdges(&left, &right);
    *x0 = left + 4;
    *x1 = *x0 + GLASS_RAIL_W;
    *y0 = GLASS_RAIL_Y0 + index * GLASS_RAIL_STEP;
    *y1 = *y0 + GLASS_RAIL_STEP - 2;
}

static void GlassBarRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 left, right;
    s32 btnW = 52;
    s32 gap = 5;
    s32 total = GLASS_BAR_COUNT * btnW + (GLASS_BAR_COUNT - 1) * gap;
    s32 start;

    GlassEdges(&left, &right);
    if (total > right - left - 8) {
        btnW = (right - left - 8 - (GLASS_BAR_COUNT - 1) * gap) / GLASS_BAR_COUNT;
        total = GLASS_BAR_COUNT * btnW + (GLASS_BAR_COUNT - 1) * gap;
    }
    start = left + (right - left - total) / 2;
    *x0 = start + index * (btnW + gap);
    *x1 = *x0 + btnW;
    *y0 = GLASS_BAR_Y;
    *y1 = *y0 + GLASS_BAR_H;
}

// Items: grid on the left, detail panel on the right, assignment chips under the grid.
static void GlassItemLayout(s32* gridX, s32* gridY, s32* cell, s32* detailX, s32* detailW) {
    s32 x0, x1, contentW, gridW;

    GlassContentRect(&x0, &x1);
    contentW = x1 - x0;
    *detailW = contentW * 34 / 100;
    if (*detailW < 76) {
        *detailW = 76;
    }
    if (*detailW > 120) {
        *detailW = 120;
    }
    *detailX = x1 - *detailW;
    gridW = *detailX - 6 - x0;
    *cell = gridW / 6;
    if (*cell > 34) {
        *cell = 34;
    }
    *gridX = x0 + (gridW - *cell * 6) / 2 + sSlideOffset;
    *gridY = GLASS_CONTENT_Y0 + 6;
}

static void GlassItemCellRect(s32 slot, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 gridX, gridY, cell, detailX, detailW;

    GlassItemLayout(&gridX, &gridY, &cell, &detailX, &detailW);
    *x0 = gridX + (slot % 6) * cell;
    *y0 = gridY + (slot / 6) * cell;
    *x1 = *x0 + cell;
    *y1 = *y0 + cell;
}

static void GlassChipRect(s32 index, s32 count, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 gridX, gridY, cell, detailX, detailW;
    s32 gridW, chipW;

    GlassItemLayout(&gridX, &gridY, &cell, &detailX, &detailW);
    gridW = cell * 6;
    chipW = (gridW - (count - 1) * 4) / count;
    *x0 = gridX + index * (chipW + 4);
    *x1 = *x0 + chipW;
    *y0 = gridY + cell * 4 + 8;
    *y1 = *y0 + 22;
}

// Equipment: Link oval in the middle, category chips around it, detail on the right.
static void GlassEquipLayout(s32* ovalCx, s32* ovalCy, s32* ovalHw, s32* ovalHh, s32* detailX, s32* detailW) {
    s32 x0, x1;

    GlassContentRect(&x0, &x1);
    *detailW = 92;
    *detailX = x1 - *detailW;
    *ovalCx = x0 + (*detailX - x0) / 2 + sSlideOffset;
    *ovalCy = (GLASS_CONTENT_Y0 + GLASS_CONTENT_Y1) / 2;
    *ovalHw = 40;
    *ovalHh = 64;
}

// Category rows: 0 sword (top), 1 shield (right), 2 tunic (left), 3 boots (bottom)
static void GlassEquipCategoryCenter(s32 category, s32* cx, s32* cy) {
    s32 ovalCx, ovalCy, ovalHw, ovalHh, detailX, detailW;

    GlassEquipLayout(&ovalCx, &ovalCy, &ovalHw, &ovalHh, &detailX, &detailW);
    switch (category) {
        case 0:
            *cx = ovalCx;
            *cy = ovalCy - ovalHh - 2;
            break;
        case 1:
            *cx = ovalCx + ovalHw + 16;
            *cy = ovalCy - 24;
            break;
        case 2:
            *cx = ovalCx - ovalHw - 16;
            *cy = ovalCy - 24;
            break;
        default:
            *cx = ovalCx;
            *cy = ovalCy + ovalHh + 2;
            break;
    }
    if (*cy < GLASS_CONTENT_Y0 + 28) {
        *cy = GLASS_CONTENT_Y0 + 28;
    }
    if (*cy > GLASS_CONTENT_Y1 - 14) {
        *cy = GLASS_CONTENT_Y1 - 14;
    }
}

// Picker choices arc out from the category chip towards the detail panel.
static void GlassEquipChoiceCenter(s32 category, s32 col, s32* cx, s32* cy) {
    s32 catCx, catCy;
    s32 ovalCx, ovalCy, ovalHw, ovalHh, detailX, detailW;
    f32 baseAngle;
    f32 angle;

    GlassEquipCategoryCenter(category, &catCx, &catCy);
    GlassEquipLayout(&ovalCx, &ovalCy, &ovalHw, &ovalHh, &detailX, &detailW);
    if (category == 0 || category == 3) {
        // Sword/boots choices are a horizontal row clear of the title and the
        // bottom bar; a vertical arc clamped all three onto the bar.
        *cx = ovalCx + (col - 2) * 40;
        *cy = (category == 0) ? GLASS_CONTENT_Y0 + 30 : GLASS_CONTENT_Y1 - 20;
        return;
    }
    baseAngle = atan2f((f32)(catCy - ovalCy), (f32)(catCx - ovalCx));
    angle = baseAngle + (f32)(col - 2) * 0.62f;
    *cx = catCx + (s32)(cosf(angle) * 40.0f);
    *cy = catCy + (s32)(sinf(angle) * 40.0f);
    if (*cx < ovalCx - ovalHw - 34) {
        *cx = ovalCx - ovalHw - 34;
    }
    if (*cx > detailX - 18) {
        *cx = detailX - 18;
    }
    if (*cy < GLASS_CONTENT_Y0 + 28) {
        *cy = GLASS_CONTENT_Y0 + 28;
    }
    if (*cy > GLASS_CONTENT_Y1 - 20) {
        *cy = GLASS_CONTENT_Y1 - 20;
    }
}

static void GlassEquipButtonRect(s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 ovalCx, ovalCy, ovalHw, ovalHh, detailX, detailW;

    GlassEquipLayout(&ovalCx, &ovalCy, &ovalHw, &ovalHh, &detailX, &detailW);
    *x0 = detailX + 6 + sSlideOffset;
    *x1 = detailX + detailW - 6 + sSlideOffset;
    *y0 = GLASS_CONTENT_Y1 - 30;
    *y1 = *y0 + 24;
}

// Collection: medallion hexagon, spiritual stones below, column on the right of the hexagon,
// detail panel at the far right. Slot ids follow the quest page (0..5, 18..24).
static const s16 sGlassQuestSlots[] = { 0, 1, 2, 3, 4, 5, 18, 19, 20, 21, 22, 23, 24 };
#define GLASS_QUEST_COUNT 13

static bool GlassQuestSlotCenter(s32 slot, s32* cx, s32* cy, s32* radius) {
    s32 x0, x1;
    s32 detailW = 100;
    s32 areaW;
    s32 hexCx, hexCy, hexR;

    GlassContentRect(&x0, &x1);
    areaW = (x1 - detailW) - x0;
    hexCx = x0 + areaW * 38 / 100 + sSlideOffset;
    hexCy = 104;
    hexR = 42;
    *radius = 15;
    if (slot >= 0 && slot < 6) {
        f32 angle = -1.5708f + (f32)slot * 1.0472f;
        *cx = hexCx + (s32)(cosf(angle) * (f32)hexR);
        *cy = hexCy + (s32)(sinf(angle) * (f32)hexR);
        return true;
    }
    if (slot >= 18 && slot <= 20) {
        *cx = hexCx + (slot - 19) * 38;
        *cy = 176;
        return true;
    }
    if (slot >= 21 && slot <= 24) {
        *cx = x0 + areaW - 24 + sSlideOffset;
        *cy = 52 + (slot - 21) * 40;
        return true;
    }
    return false;
}

static void GlassPanelRect(s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 left, right;

    GlassEdges(&left, &right);
    *x0 = (left + right) / 2 - 86;
    *x1 = (left + right) / 2 + 86;
    *y0 = 54;
    *y1 = 196;
}

static void GlassPanelButtonRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 px0, py0, px1, py1;

    GlassPanelRect(&px0, &py0, &px1, &py1);
    *x0 = px0 + 16;
    *x1 = px1 - 16;
    *y0 = py0 + 38 + index * 27;
    *y1 = *y0 + 22;
}

static s32 sSaveChoiceCount = 2;

static s32 GlassPanelButtonCount(void) {
    if (sPanelView == GLASS_PANEL_CONFIRM || sPanelView == GLASS_PANEL_SAVE) {
        return 2;
    }
    if (sPanelView == GLASS_PANEL_CONTINUE) {
        return sSaveChoiceCount;
    }
    return 4;
}

// ---------------------------------------------------------------------------------------------------------------
// Polygon primitives (scanline fills; no disc texture anywhere in Glass)
// ---------------------------------------------------------------------------------------------------------------
static void GlassFill(PlayState* play, s32 x0, s32 y0, s32 x1, s32 y1, u8 r, u8 g, u8 b, u8 a) {
    if (x1 > x0 && y1 > y0 && a != 0) {
        KaleidoScope_TabBarFill(play, x0, y0, x1, y1, r, g, b, a);
    }
}

static void GlassDisc(PlayState* play, s32 cx, s32 cy, s32 radius, u8 r, u8 g, u8 b, u8 a) {
    s32 dy;

    for (dy = -radius; dy <= radius; dy++) {
        s32 half = (s32)sqrtf((f32)(radius * radius - dy * dy));
        GlassFill(play, cx - half, cy + dy, cx + half + 1, cy + dy + 1, r, g, b, a);
    }
}

static void GlassRing(PlayState* play, s32 cx, s32 cy, s32 radius, s32 thick, u8 r, u8 g, u8 b, u8 a) {
    s32 dy;
    s32 inner = radius - thick;

    if (inner < 0) {
        inner = 0;
    }
    for (dy = -radius; dy <= radius; dy++) {
        s32 halfOut = (s32)sqrtf((f32)(radius * radius - dy * dy));
        if (dy > -inner && dy < inner) {
            s32 halfIn = (s32)sqrtf((f32)(inner * inner - dy * dy));
            GlassFill(play, cx - halfOut, cy + dy, cx - halfIn, cy + dy + 1, r, g, b, a);
            GlassFill(play, cx + halfIn + 1, cy + dy, cx + halfOut + 1, cy + dy + 1, r, g, b, a);
        } else {
            GlassFill(play, cx - halfOut, cy + dy, cx + halfOut + 1, cy + dy + 1, r, g, b, a);
        }
    }
}

static void GlassEllipseRing(PlayState* play, s32 cx, s32 cy, s32 hw, s32 hh, s32 thick, u8 r, u8 g, u8 b, u8 a) {
    s32 dy;

    for (dy = -hh; dy <= hh; dy++) {
        f32 t = (f32)dy / (f32)hh;
        s32 halfOut = (s32)((f32)hw * sqrtf(1.0f - t * t));
        s32 ihw = hw - thick;
        s32 ihh = hh - thick;
        if (dy > -ihh && dy < ihh) {
            f32 it = (f32)dy / (f32)ihh;
            s32 halfIn = (s32)((f32)ihw * sqrtf(1.0f - it * it));
            GlassFill(play, cx - halfOut, cy + dy, cx - halfIn, cy + dy + 1, r, g, b, a);
            GlassFill(play, cx + halfIn + 1, cy + dy, cx + halfOut + 1, cy + dy + 1, r, g, b, a);
        } else {
            GlassFill(play, cx - halfOut, cy + dy, cx + halfOut + 1, cy + dy + 1, r, g, b, a);
        }
    }
}

static void GlassHexagon(PlayState* play, s32 cx, s32 cy, s32 radius, u8 r, u8 g, u8 b, u8 a) {
    s32 dy;

    for (dy = -radius; dy <= radius; dy++) {
        s32 ady = (dy < 0) ? -dy : dy;
        s32 half = radius;
        if (ady > radius / 2) {
            half = radius - (ady - radius / 2);
        }
        GlassFill(play, cx - half, cy + dy, cx + half + 1, cy + dy + 1, r, g, b, a);
    }
}

// Heart with a filled fraction (1 = full, 0.5 = half, 0 = empty container).
// Upper half is two round lobes, which leaves the notch at the top centre;
// lower half tapers continuously from full width at the centre line to a
// point at the tip (the old profile jumped from full width to half width at
// the centre, which read as a thin stem).
static void GlassHeartSegment(PlayState* play, s32 x0, s32 x1, s32 y, s32 splitX, u8 alpha) {
    if (splitX > x1) {
        splitX = x1;
    }
    if (splitX < x0) {
        splitX = x0;
    }
    GlassFill(play, x0, y, splitX, y + 1, 220, 48, 56, alpha);
    GlassFill(play, splitX, y, x1, y + 1, 70, 34, 40, alpha);
}

static void GlassHeart(PlayState* play, s32 cx, s32 cy, s32 size, f32 fill, u8 alpha) {
    s32 dy;

    if (size < 2) {
        size = 2;
    }
    if (fill < 0.0f) {
        fill = 0.0f;
    } else if (fill > 1.0f) {
        fill = 1.0f;
    }
    for (dy = -size; dy <= size; dy++) {
        s32 splitX = cx - size + (s32)((f32)(2 * size) * fill);

        if (dy <= 0) {
            // Lobes centred at cx +/- 0.45*size, cy - 0.45*size, radius 0.55*size.
            f32 lobeCy = -0.45f * (f32)size;
            f32 lobeR = 0.55f * (f32)size;
            f32 rem = lobeR * lobeR - ((f32)dy - lobeCy) * ((f32)dy - lobeCy);
            s32 lobeHalf = (rem > 0.0f) ? (s32)(sqrtf(rem) + 0.5f) : 0;
            s32 lobeOff = (s32)(0.45f * (f32)size + 0.5f);

            if (lobeHalf < 1) {
                lobeHalf = 1;
            }
            GlassHeartSegment(play, cx - lobeOff - lobeHalf, cx - lobeOff + lobeHalf + 1, cy + dy, splitX, alpha);
            GlassHeartSegment(play, cx + lobeOff - lobeHalf, cx + lobeOff + lobeHalf + 1, cy + dy, splitX, alpha);
        } else {
            f32 t = 1.0f - (f32)dy / (f32)(size + 1);
            s32 half = (s32)((f32)size * powf(t, 0.75f) + 0.5f);

            if (half < 1) {
                half = 1;
            }
            GlassHeartSegment(play, cx - half, cx + half + 1, cy + dy, splitX, alpha);
        }
    }
}

static void GlassRectBorder(PlayState* play, s32 x0, s32 y0, s32 x1, s32 y1, u8 r, u8 g, u8 b, u8 a) {
    GlassFill(play, x0, y0, x1, y0 + 1, r, g, b, a);
    GlassFill(play, x0, y1 - 1, x1, y1, r, g, b, a);
    GlassFill(play, x0, y0, x0 + 1, y1, r, g, b, a);
    GlassFill(play, x1 - 1, y0, x1, y1, r, g, b, a);
}

// Verified item icon (RGBA32 32x32 from the item icon segment), tinted by prim colour.
static void GlassIcon(PlayState* play, u16 item, s32 cx, s32 cy, s32 size, u8 tintR, u8 tintG, u8 tintB, u8 alpha) {
    if (item >= ARRAY_COUNT(gItemIcons) || gItemIcons[item] == NULL || size < 4) {
        return;
    }
    // Quest icons (medallions, stones, dungeon items) are 24x24 textures;
    // loading them as 32x32 shears them into diagonal stripes.
    s32 texSize = (item >= ITEM_MEDALLION_FOREST && item <= ITEM_KEY_SMALL && item != ITEM_HEART_CONTAINER &&
                   item != ITEM_HEART_PIECE)
                      ? 24
                      : 32;

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    // Upscaled 32x32 detail icons stay crisp with point filtering; 24x24
    // quest icons and small grid icons smooth instead of chunking up.
    gDPSetTextureFilter(POLY_OPA_DISP++, (size > 40 && texSize == 32) ? G_TF_POINT : G_TF_BILERP);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, tintR, tintG, tintB, alpha);
    gDPLoadTextureBlock(POLY_OPA_DISP++, gItemIcons[item], G_IM_FMT_RGBA, G_IM_SIZ_32b, texSize, texSize, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
    gSPWideTextureRectangle(POLY_OPA_DISP++, (cx - size / 2) << 2, (cy - size / 2) << 2, (cx + size / 2) << 2,
                            (cy + size / 2) << 2, G_TX_RENDERTILE, 0, 0, (1 << 10) * texSize / size,
                            (1 << 10) * texSize / size);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void GlassTextFit(PlayState* play, const char* str, s32 cx, s32 y, s32 maxW, s32 sc, u8 r, u8 g, u8 b, u8 a) {
    s32 wq = KaleidoScope_FontWidthQ(str, -1, sc);

    if (wq > maxW * 4 && wq > 0) {
        sc = sc * maxW * 4 / wq;
        if (sc < 45) {
            sc = 45;
        }
    }
    KaleidoScope_FontDrawCentered(play, str, cx * 4, y, sc, r, g, b, a);
}

// ---------------------------------------------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------------------------------------------
// Ornament detail frame in the reference language: double gold border, corner
// ornaments and a small Triforce on the top edge. Pure scanline polygons.
static void GlassOrnamentFrame(PlayState* play, s32 x0, s32 y0, s32 x1, s32 y1, u8 alpha) {
    s32 i;
    s32 cx = (x0 + x1) / 2;

    GlassFill(play, x0, y0, x1, y1, 10, 12, 18, (u8)(alpha * 80 / 255)); // translucent: detail icon sits inside
    GlassRectBorder(play, x0, y0, x1, y1, 190, 154, 92, alpha);
    GlassRectBorder(play, x0 + 3, y0 + 3, x1 - 3, y1 - 3, 120, 94, 54, alpha);
    // Corner ornaments: L brackets with a diamond
    for (i = 0; i < 4; i++) {
        s32 cornerX = (i % 2 == 0) ? x0 + 5 : x1 - 5;
        s32 cornerY = (i < 2) ? y0 + 5 : y1 - 5;
        s32 dx = (i % 2 == 0) ? 1 : -1;
        s32 dy = (i < 2) ? 1 : -1;
        GlassFill(play, (dx > 0) ? cornerX : cornerX - 10, cornerY, (dx > 0) ? cornerX + 10 : cornerX, cornerY + 1,
                  236, 200, 116, alpha);
        GlassFill(play, cornerX, (dy > 0) ? cornerY : cornerY - 10, cornerX + 1, (dy > 0) ? cornerY + 10 : cornerY,
                  236, 200, 116, alpha);
        KaleidoScope_DrawDiamond(play, cornerX + dx * 4, cornerY + dy * 4, 2, 236, 200, 116, alpha);
    }
    // Triforce on the top edge
    for (i = 0; i < 5; i++) {
        GlassFill(play, cx - i, y0 - 5 + i, cx + i + 1, y0 - 4 + i, 236, 200, 116, alpha);
        GlassFill(play, cx - 5 - i, y0 + i, cx - 5 + i + 1, y0 + 1 + i, 236, 200, 116, alpha);
        GlassFill(play, cx + 5 - i, y0 + i, cx + 5 + i + 1, y0 + 1 + i, 236, 200, 116, alpha);
    }
}

// Big page title at the top of the content area with L/R tab hints, borrowed
// from the reference layout; the vertical rail stays (touch-first, Journal).
static void GlassDrawTitle(PlayState* play, u8 alpha) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 x0, x1;
    s32 i;
    const char* title = "";

    GlassContentRect(&x0, &x1);
    for (i = 0; i < 4; i++) {
        if (sGlassRailPages[i] == pauseCtx->pageIndex) {
            title = KaleidoScope_GlassLabel(i);
        }
    }
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    KaleidoScope_FontDraw(play, title, -1, x0 * 4, 4, 150, 255, 248, 230, alpha);
    // L / R pills
    {
        s32 titleW = KaleidoScope_FontWidthQ(title, -1, 150) / 4;
        s32 pillX = x0 + titleW + 14;
        GlassFill(play, pillX, 5, pillX + 16, 19, 236, 230, 214, alpha);
        GlassTextFit(play, "L", pillX + 8, 8, 14, 80, 30, 28, 24, alpha);
        GlassTextFit(play, GlassText("Tab", "Tab"), pillX + 30, 8, 30, 72, 222, 212, 186, alpha);
        GlassFill(play, pillX + 48, 5, pillX + 64, 19, 236, 230, 214, alpha);
        GlassTextFit(play, "R", pillX + 56, 8, 14, 80, 30, 28, 24, alpha);
    }
    GlassFill(play, x0, 21, x1, 22, 150, 118, 66, (u8)(alpha * 170 / 255));
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void GlassDrawHearts(PlayState* play, u8 alpha) {
    s32 left, right;
    s32 capacity = gSaveContext.healthCapacity / 16;
    s32 i;

    // Hearts are plain fills: never inherit a text/icon combiner from the
    // previous element, or they come out modulated by its last glyph.
    KaleidoScope_SetupFillState(play);
    GlassEdges(&left, &right);
    if (capacity > 20) {
        capacity = 20;
    }
    if (capacity < 0) {
        capacity = 0;
    }
    // Five hearts per row above the rail, clear of the page title (ten per
    // row ran under the title and read as stacked red pixels).
    for (i = 0; i < capacity; i++) {
        s32 row = i / 5;
        s32 col = i % 5;
        f32 fill = 0.0f;
        if (gSaveContext.health >= (i + 1) * 16) {
            fill = 1.0f;
        } else if (gSaveContext.health > i * 16) {
            fill = (gSaveContext.health - i * 16 >= 8) ? 0.5f : 0.25f;
        }
        GlassHeart(play, left + 10 + col * 11, 7 + row * 9, 4, fill, alpha);
    }
    // Rupees, top right
    {
        char buf[24];
        s32 x0, x1;
        GlassContentRect(&x0, &x1);
        snprintf(buf, sizeof(buf), "%d", (int)gSaveContext.rupees);
        KaleidoScope_DrawDiamond(play, x1 - 44, 12, 4, 90, 220, 130, alpha);
        KaleidoScope_FontDraw(play, buf, -1, (x1 - 36) * 4, 7, 80, 236, 226, 196, alpha);
    }
}

static void GlassDrawRail(PlayState* play, u8 alpha) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 slide = (255 - alpha) / 16;
    s32 i;

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    {
        s32 x0, y0, x1, y1;
        GlassRailRect(0, &x0, &y0, &x1, &y1);
        GlassFill(play, x0 - slide, GLASS_RAIL_Y0 - 4, x1 - slide,
                  GLASS_RAIL_Y0 + GLASS_RAIL_COUNT * GLASS_RAIL_STEP + 2, 10, 12, 18, (u8)(alpha * 210 / 255));
        GlassFill(play, x1 - 1 - slide, GLASS_RAIL_Y0 - 4, x1 - slide,
                  GLASS_RAIL_Y0 + GLASS_RAIL_COUNT * GLASS_RAIL_STEP + 2, 150, 118, 66, alpha);
    }
    for (i = 0; i < GLASS_RAIL_COUNT; i++) {
        s32 x0, y0, x1, y1;
        bool active = (i < 4) && (sGlassRailPages[i] == pauseCtx->pageIndex);
        bool focused = (sZone == GLASS_ZONE_RAIL && sRailIndex == i);
        s32 cx, cy;

        GlassRailRect(i, &x0, &y0, &x1, &y1);
        x0 -= slide;
        x1 -= slide;
        cx = (x0 + x1) / 2;
        cy = y0 + 10;
        if (active) {
            // Gold pill behind the active tab (reference language)
            GlassFill(play, x0 + 3, y0 + 1, x1 - 3, y1 - 1, 122, 92, 48, (u8)(alpha * 235 / 255));
            GlassFill(play, x0 + 1, y0 + 4, x0 + 3, y1 - 4, 122, 92, 48, (u8)(alpha * 235 / 255));
            GlassFill(play, x1 - 3, y0 + 4, x1 - 1, y1 - 4, 122, 92, 48, (u8)(alpha * 235 / 255));
            GlassRectBorder(play, x0 + 2, y0 + 1, x1 - 2, y1 - 1, 236, 200, 116, alpha);
        }
        if (focused) {
            GlassRectBorder(play, x0 + 1, y0 + 1, x1 - 1, y1 - 1, 255, 244, 214, alpha);
        }
        GlassDisc(play, cx, cy, 9, active ? 92 : 24, active ? 68 : 28, active ? 40 : 38, alpha);
        GlassRing(play, cx, cy, 10, focused ? 2 : 1, 236, 200, 116, alpha);
        // Texture item icons (bilinear 32x32) instead of scanline glyphs: smooth rail.
        {
            static const u16 railIcons[GLASS_RAIL_COUNT] = { ITEM_MEDALLION_FOREST, ITEM_SHIELD_HYLIAN,
                                                             ITEM_BOMB_BAG_20, ITEM_DUNGEON_MAP, ITEM_LETTER_ZELDA };
            u8 tint = active ? 255 : 175;
            GlassIcon(play, railIcons[i], cx, cy, 17, tint, tint, tint, alpha);
        }
        GlassTextFit(play, KaleidoScope_GlassLabel(i), cx, y0 + 21, GLASS_RAIL_W - 2, 68, active ? 255 : 190,
                     active ? 244 : 176, active ? 214 : 146, alpha);
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void GlassDrawBar(PlayState* play, u8 alpha) {
    static const char* en[GLASS_BAR_COUNT] = { "Back", "Save", "Load", "Settings", "Confirm" };
    static const char* id[GLASS_BAR_COUNT] = { "Kembali", "Simpan", "Muat", "Opsi", "Setuju" };
    s32 left, right;
    s32 i;

    GlassEdges(&left, &right);
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, left + 4, GLASS_BAR_Y - 3, right - 4, GLASS_BAR_Y + GLASS_BAR_H + 3, 10, 12, 18,
              (u8)(alpha * 210 / 255));
    for (i = 0; i < GLASS_BAR_COUNT; i++) {
        s32 x0, y0, x1, y1;
        bool focused = (sZone == GLASS_ZONE_BAR && sBarIndex == i);

        GlassBarRect(i, &x0, &y0, &x1, &y1);
        GlassFill(play, x0, y0, x1, y1, focused ? 92 : 46, focused ? 68 : 40, focused ? 40 : 30, alpha);
        GlassRectBorder(play, x0, y0, x1, y1, focused ? 255 : 150, focused ? 244 : 118, focused ? 214 : 66, alpha);
        {
            const char* label = GlassIndonesian() ? id[i] : en[i];
            if (i == 4 && sZone == GLASS_ZONE_PICKER) {
                label = GlassText("Equip", "Pasang");
            }
            GlassTextFit(play, label, (x0 + x1) / 2, y0 + 7, x1 - x0 - 4, 78, 236, 226, 196, alpha);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void GlassDrawDetailText(PlayState* play, s32 detailX, s32 detailW, const char* name, const char* desc,
                                const char* extra, u8 alpha) {
    s32 cx = detailX + detailW / 2 + sSlideOffset;
    s32 y = GLASS_CONTENT_Y0 + 66;

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassOrnamentFrame(play, detailX + 2 + sSlideOffset, GLASS_CONTENT_Y0 + 2, detailX + detailW - 2 + sSlideOffset,
                       GLASS_CONTENT_Y1 - 2, alpha);
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
    if (name != NULL) {
        // Title pill
        s32 nameW = KaleidoScope_FontWidthQ(name, -1, 100) / 4 + 16;
        if (nameW > detailW - 8) {
            nameW = detailW - 8;
        }
        OPEN_DISPS(play->state.gfxCtx);
        KaleidoScope_SetupFillState(play);
        GlassFill(play, cx - nameW / 2, y - 2, cx + nameW / 2, y + 13, 92, 68, 40, alpha);
        GlassRectBorder(play, cx - nameW / 2, y - 2, cx + nameW / 2, y + 13, 190, 154, 92, alpha);
        gDPPipeSync(POLY_OPA_DISP++);
        CLOSE_DISPS(play->state.gfxCtx);
        GlassTextFit(play, name, cx, y, detailW - 14, 100, 255, 244, 214, alpha);
        y += 17;
    }
    GlassFill(play, detailX + 10 + sSlideOffset, y, cx - 6, y + 1, 150, 118, 66, alpha);
    GlassFill(play, cx + 7, y, detailX + detailW - 10 + sSlideOffset, y + 1, 150, 118, 66, alpha);
    KaleidoScope_DrawDiamond(play, cx, y, 2, 190, 150, 84, alpha);
    y += 6;
    if (desc != NULL && desc[0] != '\0') {
        s32 lines = KaleidoScope_FontDrawWrapped(play, desc, cx * 4, y, 10, (detailW - 12) * 4, 88, 222, 212, 186,
                                                 alpha);
        y += lines * 10 + 4;
    }
    if (extra != NULL && extra[0] != '\0') {
        GlassTextFit(play, extra, cx, y, detailW - 6, 84, 170, 210, 255, alpha);
    }
}

static void GlassDrawItems(PlayState* play, u8 alpha) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 gridX, gridY, cell, detailX, detailW;
    s32 slot;
    s32 cursor = pauseCtx->cursorSlot[PAUSE_ITEM];
    s32 count = ItemAssign_TargetCount();
    s32 i;

    if (cursor < 0 || cursor >= 24) {
        cursor = 0;
    }
    GlassItemLayout(&gridX, &gridY, &cell, &detailX, &detailW);

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, detailX - 3 + sSlideOffset, GLASS_CONTENT_Y0, detailX - 2 + sSlideOffset, GLASS_CONTENT_Y1, 150,
              118, 66, (u8)(alpha * 160 / 255));
    for (slot = 0; slot < 24; slot++) {
        s32 x0, y0, x1, y1;
        s32 cx, cy;
        u16 item = gSaveContext.inventory.items[slot];
        bool selected = (slot == cursor && sZone == GLASS_ZONE_CONTENT);

        GlassItemCellRect(slot, &x0, &y0, &x1, &y1);
        cx = (x0 + x1) / 2;
        cy = (y0 + y1) / 2;
        GlassDisc(play, cx, cy, cell / 2 - 2, selected ? 92 : 16, selected ? 68 : 18, selected ? 40 : 26,
                  (u8)(alpha * 220 / 255));
        GlassRing(play, cx, cy, cell / 2 - 1, selected ? 3 : 1, 236, 200, 116,
                  selected ? alpha : (u8)(alpha * 110 / 255));
        if (item != ITEM_NONE && item != ITEM_SOLD_OUT) {
            s32 qty, maxQty;
            GlassIcon(play, item, cx, cy, cell - 6, 255, 255, 255, alpha);
            if (KaleidoScope_GetItemQty(item, &qty, &maxQty)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", (int)qty);
                KaleidoScope_FontDraw(play, buf, -1, (x1 - 11) * 4, y1 - 10, 62, 255, 244, 214, alpha);
            }
        } else if (item == ITEM_SOLD_OUT) {
            GlassTextFit(play, GlassText("Sold", "Habis"), cx, cy - 4, cell - 2, 55, 200, 160, 140, alpha);
        }
    }
    // Assignment chips: one per logical target of the active scheme
    for (i = 0; i < count; i++) {
        s32 target = ItemAssign_TargetAt(i);
        s32 x0, y0, x1, y1;
        bool held = ItemAssign_IsAssigned(target, cursor, gSaveContext.inventory.items[cursor]);
        u16 heldItem = gSaveContext.equips.buttonItems[target + 1];

        GlassChipRect(i, count, &x0, &y0, &x1, &y1);
        GlassFill(play, x0, y0, x1, y1, held ? 92 : 30, held ? 68 : 32, held ? 40 : 44, alpha);
        GlassRectBorder(play, x0, y0, x1, y1, held ? 255 : 150, held ? 244 : 118, held ? 214 : 66, alpha);
        if (heldItem != ITEM_NONE && heldItem < ARRAY_COUNT(gItemIcons)) {
            GlassIcon(play, heldItem, x0 + 11, (y0 + y1) / 2, 16, 255, 255, 255, alpha);
        }
        GlassTextFit(play, ItemAssign_TargetLabel(target), (x0 + x1) / 2 + 6, y0 + 7, x1 - x0 - 22, 72, 236, 226,
                     196, alpha);
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);

    // Detail panel
    {
        u16 item = gSaveContext.inventory.items[cursor];
        const char* name = NULL;
        const char* desc = NULL;
        const char* magic = NULL;
        char extra[48];
        s32 qty, maxQty;

        extra[0] = '\0';
        if (item != ITEM_NONE && item != ITEM_SOLD_OUT) {
            GlassIcon(play, item, detailX + detailW / 2 + sSlideOffset, GLASS_CONTENT_Y0 + 32, 52, 255, 255, 255,
                      alpha);
            KaleidoScope_GetItemText(item, &name, &desc, &magic);
            if (KaleidoScope_GetItemQty(item, &qty, &maxQty)) {
                if (maxQty > 0) {
                    snprintf(extra, sizeof(extra), "%d/%d", (int)qty, (int)maxQty);
                } else {
                    snprintf(extra, sizeof(extra), "%d", (int)qty);
                }
            }
            if (magic != NULL && magic[0] != '\0') {
                char joined[96];
                snprintf(joined, sizeof(joined), "%s  %s", extra, magic);
                GlassDrawDetailText(play, detailX, detailW, name, desc, joined, alpha);
            } else {
                GlassDrawDetailText(play, detailX, detailW, name, desc, extra, alpha);
            }
        }
    }
}

static void GlassDrawEquipment(PlayState* play, u8 alpha) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 ovalCx, ovalCy, ovalHw, ovalHh, detailX, detailW;
    s32 category;
    s32 previewSlot = (sEquipPreviewSlot >= 0) ? sEquipPreviewSlot : pauseCtx->cursorSlot[PAUSE_EQUIP];

    GlassEquipLayout(&ovalCx, &ovalCy, &ovalHw, &ovalHh, &detailX, &detailW);
    if (previewSlot < 0 || previewSlot >= 16) {
        previewSlot = 1;
    }

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, detailX - 3 + sSlideOffset, GLASS_CONTENT_Y0, detailX - 2 + sSlideOffset, GLASS_CONTENT_Y1, 150,
              118, 66, (u8)(alpha * 160 / 255));
    // Oval backdrop + gold ring; Link himself is the guarded framebuffer image.
    {
        s32 dy;
        for (dy = -ovalHh; dy <= ovalHh; dy++) {
            f32 t = (f32)dy / (f32)ovalHh;
            s32 half = (s32)((f32)ovalHw * sqrtf(1.0f - t * t));
            GlassFill(play, ovalCx - half, ovalCy + dy, ovalCx + half + 1, ovalCy + dy + 1, 14, 16, 24,
                      (u8)(alpha * 225 / 255));
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);

    KaleidoScope_DrawPlayerWork(play);
    KaleidoScope_DrawLinkOvalScreen(play, ovalCx, ovalCy, ovalHw - 2, ovalHh - 2);

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassEllipseRing(play, ovalCx, ovalCy, ovalHw, ovalHh, 3, 236, 200, 116, alpha);

    // Upgrade column (left edge of the content area)
    {
        s32 x0, x1;
        s32 row;
        GlassContentRect(&x0, &x1);
        for (row = 0; row < 4; row++) {
            s32 slot = row * 4;
            s32 cx = x0 + 15 + sSlideOffset;
            s32 cy = 52 + row * 40;
            u16 item = KaleidoScope_EquipCursorItemForSlot(play, (s16)slot);
            bool owned = KaleidoScope_EquipSlotOwned((s16)slot);

            GlassDisc(play, cx, cy, 13, 16, 18, 26, (u8)(alpha * 220 / 255));
            GlassRing(play, cx, cy, 14, 1, 236, 200, 116, (u8)(alpha * 130 / 255));
            if (item != ITEM_NONE) {
                GlassIcon(play, item, cx, cy, 20, owned ? 255 : 60, owned ? 255 : 60, owned ? 255 : 70, alpha);
            }
        }
    }

    // Category chips around Link, showing the currently equipped piece
    for (category = 0; category < 4; category++) {
        s32 cx, cy;
        s32 col;
        u16 item = ITEM_NONE;
        bool open = (sEquipCategory == category);

        GlassEquipCategoryCenter(category, &cx, &cy);
        for (col = 1; col <= 3; col++) {
            if (KaleidoScope_EquipSlotEquipped((s16)(category * 4 + col))) {
                item = KaleidoScope_EquipCursorItemForSlot(play, (s16)(category * 4 + col));
            }
        }
        GlassDisc(play, cx, cy, 15, open ? 92 : 16, open ? 68 : 18, open ? 40 : 26, (u8)(alpha * 230 / 255));
        GlassRing(play, cx, cy, 16, open ? 3 : 2, 236, 200, 116, alpha);
        if (item != ITEM_NONE) {
            GlassIcon(play, item, cx, cy, 24, 255, 255, 255, alpha);
        } else {
            KaleidoScope_DrawDiamond(play, cx, cy, 4, 150, 140, 120, alpha);
        }
    }

    // Picker choices arcing out from the open category; unowned pieces are silhouettes.
    if (sEquipCategory >= 0) {
        s32 col;
        for (col = 1; col <= 3; col++) {
            s32 slot = sEquipCategory * 4 + col;
            s32 cx, cy;
            u16 item = KaleidoScope_EquipCursorItemForSlot(play, (s16)slot);
            bool owned = KaleidoScope_EquipSlotOwned((s16)slot);
            bool equipped = KaleidoScope_EquipSlotEquipped((s16)slot);
            bool preview = (slot == previewSlot);

            GlassEquipChoiceCenter(sEquipCategory, col, &cx, &cy);
            GlassDisc(play, cx, cy, 15, preview ? 92 : 16, preview ? 68 : 18, preview ? 40 : 26,
                      (u8)(alpha * 235 / 255));
            GlassRing(play, cx, cy, 16, preview ? 3 : 2, 236, 200, 116, alpha);
            if (item != ITEM_NONE) {
                GlassIcon(play, item, cx, cy, 24, owned ? 255 : 45, owned ? 255 : 45, owned ? 255 : 55, alpha);
            }
            if (equipped) {
                KaleidoScope_DrawDiamond(play, cx, cy + 18, 3, 140, 230, 150, alpha);
            }
            if (!owned) {
                GlassTextFit(play, GlassText("Locked", "Terkunci"), cx, cy + 7, 30, 45, 230, 210, 180, alpha);
            }
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);

    // Detail + Equip button
    {
        u16 item = KaleidoScope_EquipCursorItemForSlot(play, (s16)previewSlot);
        const char* name = NULL;
        const char* desc = NULL;
        const char* magic = NULL;
        s32 x0, y0, x1, y1;
        bool equipped = KaleidoScope_EquipSlotEquipped((s16)previewSlot);
        bool owned = KaleidoScope_EquipSlotOwned((s16)previewSlot);

        if (item != ITEM_NONE) {
            GlassIcon(play, item, detailX + detailW / 2 + sSlideOffset, GLASS_CONTENT_Y0 + 32, 52,
                      owned ? 255 : 60, owned ? 255 : 60, owned ? 255 : 70, alpha);
            KaleidoScope_GetItemText(item, &name, &desc, &magic);
        }
        GlassDrawDetailText(play, detailX, detailW, name, desc,
                            equipped ? GlassText("Equipped", "Terpasang")
                                     : (owned ? "" : GlassText("Not owned yet", "Belum dimiliki")),
                            alpha);
        GlassEquipButtonRect(&x0, &y0, &x1, &y1);
        OPEN_DISPS(play->state.gfxCtx);
        KaleidoScope_SetupFillState(play);
        GlassFill(play, x0, y0, x1, y1, owned ? 92 : 30, owned ? 68 : 32, owned ? 40 : 44, alpha);
        GlassRectBorder(play, x0, y0, x1, y1, 236, 200, 116, alpha);
        GlassTextFit(play, equipped ? GlassText("Remove", "Lepas") : GlassText("Equip", "Pasang"), (x0 + x1) / 2,
                     y0 + 8, x1 - x0 - 4, 84, 255, 244, 214, alpha);
        gDPPipeSync(POLY_OPA_DISP++);
        CLOSE_DISPS(play->state.gfxCtx);
    }
}


// One ocarina note as a gold-ring chip with an arrow glyph (A = letter chip).
static void GlassNoteChip(PlayState* play, s32 cx, s32 cy, s32 pitch, u8 alpha) {
    s32 i;
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassDisc(play, cx, cy, 6, 24, 28, 38, alpha);
    GlassRing(play, cx, cy, 7, 1, 236, 200, 116, alpha);
    for (i = 0; i < 4; i++) {
        s32 w = 3 - i;
        if (pitch == 14) { // C-Up
            GlassFill(play, cx - w, cy - 3 + i, cx + w + 1, cy - 2 + i, 255, 220, 90, alpha);
        } else if (pitch == 5) { // C-Down
            GlassFill(play, cx - w, cy + 3 - i, cx + w + 1, cy + 4 - i, 140, 220, 255, alpha);
        } else if (pitch == 11) { // C-Left
            GlassFill(play, cx - 3 + i, cy - w, cx - 2 + i, cy + w + 1, 255, 170, 90, alpha);
        } else if (pitch == 9) { // C-Right
            GlassFill(play, cx + 3 - i, cy - w, cx + 4 - i, cy + w + 1, 170, 255, 170, alpha);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
    if (pitch == 2) { // A button
        GlassTextFit(play, "A", cx, cy - 4, 10, 70, 140, 200, 255, alpha);
    }
}

static void GlassDrawSongs(PlayState* play, u8 alpha) {
    static const struct {
        const char* name;
        s32 questItem;
        s32 songId;
    } kSongs[12] = {
        { "Minuet of Forest", QUEST_SONG_MINUET, 0 },  { "Bolero of Fire", QUEST_SONG_BOLERO, 1 },
        { "Serenade of Water", QUEST_SONG_SERENADE, 2 }, { "Requiem of Spirit", QUEST_SONG_REQUIEM, 3 },
        { "Nocturne of Shadow", QUEST_SONG_NOCTURNE, 4 }, { "Prelude of Light", QUEST_SONG_PRELUDE, 5 },
        { "Zelda's Lullaby", QUEST_SONG_LULLABY, 8 }, { "Epona's Song", QUEST_SONG_EPONA, 7 },
        { "Saria's Song", QUEST_SONG_SARIA, 6 },      { "Sun's Song", QUEST_SONG_SUN, 9 },
        { "Song of Time", QUEST_SONG_TIME, 10 },      { "Song of Storms", QUEST_SONG_STORMS, 11 },
    };
    s32 x0, x1;
    s32 i;

    GlassContentRect(&x0, &x1);
    for (i = 0; i < 12; i++) {
        s32 col = i / 6;
        s32 row = i % 6;
        s32 rx = x0 + sSlideOffset + col * ((x1 - x0) / 2);
        s32 ry = GLASS_CONTENT_Y0 + 24 + row * 26;
        bool learned = CHECK_QUEST_ITEM(kSongs[i].questItem) != 0;
        s32 pitches[8];
        s32 pitchCount = 0;
        s32 note;

        if (learned) {
            for (note = 0; note < 20 && pitchCount < 8; note++) {
                s32 pitch = sOcarinaSongNotes[kSongs[i].songId][note].pitch;
                if (pitch == 2 || pitch == 5 || pitch == 9 || pitch == 11 || pitch == 14) {
                    pitches[pitchCount++] = pitch;
                } else if (note > 0 && sOcarinaSongNotes[kSongs[i].songId][note].length > 20) {
                    break;
                }
            }
        }
        OPEN_DISPS(play->state.gfxCtx);
        KaleidoScope_SetupFillState(play);
        GlassFill(play, rx, ry, rx + (x1 - x0) / 2 - 8, ry + 22, 14, 16, 24, (u8)(alpha * 190 / 255));
        GlassRectBorder(play, rx, ry, rx + (x1 - x0) / 2 - 8, ry + 22, 120, 94, 54, alpha);
        gDPPipeSync(POLY_OPA_DISP++);
        CLOSE_DISPS(play->state.gfxCtx);
        KaleidoScope_FontDraw(play, learned ? kSongs[i].name : "???", -1, (rx + 6) * 4, ry + 2, 74,
                              learned ? 255 : 150, learned ? 244 : 140, learned ? 214 : 130, alpha);
        if (learned) {
            s32 n;
            s32 cardW = (x1 - x0) / 2 - 8;
            s32 step = 17;
            if (pitchCount > 1 && (cardW - 18) / (pitchCount - 1) < step) {
                step = (cardW - 18) / (pitchCount - 1);
            }
            for (n = 0; n < pitchCount; n++) {
                GlassNoteChip(play, rx + 13 + n * step, ry + 16, pitches[n], alpha);
            }
        } else {
            KaleidoScope_FontDraw(play, GlassText("Not learned yet", "Belum dipelajari"), -1, (rx + 6) * 4, ry + 12,
                                  64, 222, 212, 186, alpha);
        }
    }
}

static void GlassDrawCollection(PlayState* play, u8 alpha) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 cursor = pauseCtx->cursorSlot[PAUSE_QUEST];
    s32 x0, x1;
    s32 detailW = 100;
    s32 detailX;
    s32 i;

    GlassContentRect(&x0, &x1);
    detailX = x1 - detailW;

    // Sub-tabs: Koleksi / Lagu (reference Collection sub-tabs), tap or Z
    {
        s32 tab;
        OPEN_DISPS(play->state.gfxCtx);
        KaleidoScope_SetupFillState(play);
        for (tab = 0; tab < 2; tab++) {
            s32 px0 = x0 + sSlideOffset + tab * 74;
            bool active = (sCollectionTab == tab);
            GlassFill(play, px0, GLASS_CONTENT_Y0, px0 + 68, GLASS_CONTENT_Y0 + 16, active ? 122 : 30,
                      active ? 92 : 32, active ? 48 : 44, alpha);
            GlassRectBorder(play, px0, GLASS_CONTENT_Y0, px0 + 68, GLASS_CONTENT_Y0 + 16, 190, 154, 92, alpha);
            GlassTextFit(play, tab == 0 ? GlassText("Collection", "Koleksi") : GlassText("Songs", "Lagu"),
                         px0 + 34, GLASS_CONTENT_Y0 + 4, 64, 72, 255, 244, 214, alpha);
        }
        gDPPipeSync(POLY_OPA_DISP++);
        CLOSE_DISPS(play->state.gfxCtx);
    }
    if (sCollectionTab == 1) {
        GlassDrawSongs(play, alpha);
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, detailX - 3 + sSlideOffset, GLASS_CONTENT_Y0, detailX - 2 + sSlideOffset, GLASS_CONTENT_Y1, 150,
              118, 66, (u8)(alpha * 160 / 255));
    // Hexagon frame behind the medallions (polygon, not the garbled disc texture)
    {
        s32 cx, cy, radius;
        GlassQuestSlotCenter(0, &cx, &cy, &radius);
        // centre of the six medallions is 42 units below the top one
        GlassHexagon(play, cx, cy + 42, 60, 18, 20, 30, (u8)(alpha * 200 / 255));
        GlassHexagon(play, cx, cy + 42, 57, 12, 14, 22, (u8)(alpha * 200 / 255));
    }
    for (i = 0; i < GLASS_QUEST_COUNT; i++) {
        s32 slot = sGlassQuestSlots[i];
        s32 cx, cy, radius;
        bool owned = KaleidoScope_IsQuestSlotOwned((s16)slot);
        bool selected = (slot == cursor && sZone == GLASS_ZONE_CONTENT);
        u16 item = ITEM_NONE;

        if (!GlassQuestSlotCenter(slot, &cx, &cy, &radius)) {
            continue;
        }
        if (slot < 6) {
            item = (u16)(ITEM_MEDALLION_FOREST + slot);
        } else if (slot < 21) {
            item = (u16)(ITEM_KOKIRI_EMERALD + slot - 18);
        } else if (slot < 24) {
            item = (u16)(ITEM_STONE_OF_AGONY + slot - 21);
        }
        GlassDisc(play, cx, cy, radius, selected ? 92 : 16, selected ? 68 : 18, selected ? 40 : 26,
                  (u8)(alpha * 220 / 255));
        GlassRing(play, cx, cy, radius + 1, selected ? 3 : 1, 236, 200, 116,
                  selected ? alpha : (u8)(alpha * 110 / 255));
        if (slot == 24) {
            s32 pieces = (gSaveContext.inventory.questItems >> 28) & 0xF;
            GlassHeart(play, cx, cy, 9, (f32)pieces / 4.0f, alpha);
        } else if (item != ITEM_NONE) {
            GlassIcon(play, item, cx, cy, 24, owned ? 255 : 45, owned ? 255 : 45, owned ? 255 : 55, alpha);
        }
        if (slot == 23 && owned) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%d", (int)gSaveContext.inventory.gsTokens);
            KaleidoScope_FontDraw(play, buf, -1, (cx + 8) * 4, cy + 8, 62, 255, 244, 214, alpha);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);

    // Detail
    if (cursor >= 0 && cursor < 25 && KaleidoScope_IsQuestSlotOwned((s16)cursor)) {
        const char* name = NULL;
        const char* desc = NULL;
        char extra[32];
        u16 item = ITEM_NONE;

        extra[0] = '\0';
        if (cursor < 6) {
            item = (u16)(ITEM_MEDALLION_FOREST + cursor);
        } else if (cursor >= 18 && cursor < 21) {
            item = (u16)(ITEM_KOKIRI_EMERALD + cursor - 18);
        } else if (cursor >= 21 && cursor < 24) {
            item = (u16)(ITEM_STONE_OF_AGONY + cursor - 21);
        }
        if (cursor == 24) {
            s32 pieces = (gSaveContext.inventory.questItems >> 28) & 0xF;
            GlassHeart(play, detailX + detailW / 2 + sSlideOffset, GLASS_CONTENT_Y0 + 32, 20, (f32)pieces / 4.0f,
                       alpha);
            snprintf(extra, sizeof(extra), "%d/4", (int)pieces);
        } else if (item != ITEM_NONE) {
            GlassIcon(play, item, detailX + detailW / 2 + sSlideOffset, GLASS_CONTENT_Y0 + 32, 52, 255, 255, 255,
                      alpha);
            if (cursor == 23) {
                snprintf(extra, sizeof(extra), "%d", (int)gSaveContext.inventory.gsTokens);
            }
        }
        KaleidoScope_GetQuestSlotText((s16)cursor, &name, &desc);
        GlassDrawDetailText(play, detailX, detailW, name, desc, extra, alpha);
    }
}

static void GlassDrawMap(PlayState* play, u8 alpha) {
    s32 x0, x1;

    GlassContentRect(&x0, &x1);
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, x0 + sSlideOffset, GLASS_CONTENT_Y0, x1 + sSlideOffset, GLASS_CONTENT_Y1, 10, 14, 20,
              (u8)(alpha * 200 / 255));
    GlassRectBorder(play, x0 + sSlideOffset, GLASS_CONTENT_Y0, x1 + sSlideOffset, GLASS_CONTENT_Y1, 150, 118, 66,
                    alpha);
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
    // Interface strip inside the frame: what the map is and how to move it.
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, x0 + sSlideOffset, GLASS_CONTENT_Y0, x1 + sSlideOffset, GLASS_CONTENT_Y0 + 15, 14, 16, 24,
              (u8)(alpha * 230 / 255));
    {
        char buf[64];
        s32 point = play->pauseCtx.cursorPoint[PAUSE_WORLD_MAP];
        s32 visited = 0;
        s32 i;

        for (i = 0; i < 12; i++) {
            if (play->pauseCtx.worldMapPoints[i] != 0) {
                visited++;
            }
        }
        if (point < 0 || point > 11) {
            point = 0;
        }
        snprintf(buf, sizeof(buf), "%s  %d / %d", GlassText("Tap left / right to browse places",
                                                             "Tap kiri / kanan untuk melihat tempat"),
                 (int)point + 1, (int)visited);
        GlassTextFit(play, buf, (x0 + x1) / 2 + sSlideOffset, GLASS_CONTENT_Y0 + 4, x1 - x0 - 16, 70, 222, 212, 186,
                     alpha);
        // Edge arrow chips: the tap targets, drawn where they are tapped.
        for (i = 0; i < 2; i++) {
            s32 cx = (i == 0) ? x0 + 16 + sSlideOffset : x1 - 16 + sSlideOffset;
            s32 cy = (GLASS_CONTENT_Y0 + GLASS_CONTENT_Y1) / 2;
            s32 dir = (i == 0) ? -1 : 1;
            s32 r;

            GlassDisc(play, cx, cy, 12, 14, 16, 24, (u8)(alpha * 220 / 255));
            GlassRing(play, cx, cy, 13, 2, 236, 200, 116, alpha);
            for (r = 0; r < 5; r++) {
                GlassFill(play, cx + dir * (4 - r), cy - 4 + r, cx + dir * (5 - r), cy - 3 + r, 255, 244, 214, alpha);
                GlassFill(play, cx + dir * (4 - r), cy + 4 - r, cx + dir * (5 - r), cy + 5 - r, 255, 244, 214, alpha);
            }
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
    // The map itself (dungeon/world, cursor, marks) inside the Glass frame, shifted
    // right to clear the rail. No old page sections, no old sidebar.
    KaleidoScope_GlassDrawMapContent(play, 30.0f + (f32)sSlideOffset);
}

static void GlassDrawPanel(PlayState* play, u8 alpha) {
    s32 px0, py0, px1, py1;
    s32 left, right;
    s32 count = GlassPanelButtonCount();
    s32 i;
    const char* title;

    GlassEdges(&left, &right);
    GlassPanelRect(&px0, &py0, &px1, &py1);
    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    GlassFill(play, left, 0, right, SCREEN_HEIGHT, 4, 5, 8, (u8)(alpha * 235 / 255));
    GlassFill(play, px0, py0, px1, py1, 14, 16, 24, alpha);
    GlassRectBorder(play, px0, py0, px1, py1, 236, 200, 116, alpha);
    title = (sPanelView == GLASS_PANEL_CONFIRM)  ? GlassText("Load this file?", "Muat file ini?")
            : (sPanelView == GLASS_PANEL_SAVE)   ? GlassText("Would you like to save?", "Simpan permainan?")
            : (sPanelView == GLASS_PANEL_CONTINUE)
                ? (sSaveChoiceCount == 1 ? GlassText("Saved!", "Tersimpan!") : GlassText("Continue?", "Lanjutkan?"))
                : GlassText("Load file", "Muat file");
    GlassTextFit(play, title, (px0 + px1) / 2, py0 + 12, px1 - px0 - 12, 100, 255, 244, 214, alpha);
    if (sPanelView == GLASS_PANEL_CONFIRM) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s %d", GlassText("File", "File"), (int)sPanelSlot + 1);
        GlassTextFit(play, buf, (px0 + px1) / 2, py0 + 28, px1 - px0 - 12, 80, 222, 212, 186, alpha);
    }
    for (i = 0; i < count; i++) {
        s32 x0, y0, x1, y1;
        bool focused = (sZone == GLASS_ZONE_PANEL && sPanelIndex == i);
        const char* label;
        char fileBuf[24];
        bool usable = true;

        GlassPanelButtonRect(i, &x0, &y0, &x1, &y1);
        if (sPanelView == GLASS_PANEL_SLOTS) {
            if (i < 3) {
                snprintf(fileBuf, sizeof(fileBuf), "%s %d", GlassText("File", "File"), i + 1);
                label = fileBuf;
                usable = KaleidoScope_MapSidebarSlotUsable(i);
            } else {
                label = GlassText("Back", "Kembali");
            }
        } else if (sPanelView == GLASS_PANEL_SAVE) {
            label = (i == 0) ? GlassText("Yes", "Ya") : GlassText("No", "Tidak");
        } else if (sPanelView == GLASS_PANEL_CONTINUE) {
            if (sSaveChoiceCount == 1) {
                label = GlassText("Continue", "Lanjutkan");
            } else if (sSaveChoiceCount == 3) {
                label = (i == 0)   ? GlassText("Continue", "Lanjutkan")
                        : (i == 1) ? GlassText("Restart", "Ulangi")
                                   : GlassText("Return to Spawn", "Kembali ke Awal");
            } else {
                label = (i == 0) ? GlassText("Continue", "Lanjutkan") : GlassText("Return to Spawn", "Kembali ke Awal");
            }
        } else {
            label = (i == 0) ? GlassText("Load", "Muat") : GlassText("Cancel", "Batal");
        }
        GlassFill(play, x0, y0, x1, y1, focused ? 92 : 30, focused ? 68 : 32, focused ? 40 : 44, alpha);
        GlassRectBorder(play, x0, y0, x1, y1, focused ? 255 : 150, focused ? 244 : 118, focused ? 214 : 66, alpha);
        GlassTextFit(play, label, (x0 + x1) / 2, y0 + 8, x1 - x0 - 8, 84, usable ? 255 : 130, usable ? 244 : 124,
                     usable ? 214 : 110, alpha);
    }
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

void KaleidoScope_GlassDraw(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = GlassAlpha(play);

    if (pauseCtx->state != sPrevPauseState) {
        if ((pauseCtx->state == 4 || pauseCtx->state == 5) && sPrevPauseState == 0) {
            // Fresh open: no stale zone/panel/picker from the last session.
            sZone = GLASS_ZONE_CONTENT;
            sPanelView = GLASS_PANEL_NONE;
            sPendingPage = -1;
            sDeferredAction = 0;
            sCollectionTab = 0;
            GlassClosePicker();
        }
        sPrevPauseState = pauseCtx->state;
    }
    if (pauseCtx->pageIndex != sLastPage) {
        if (sLastPage >= 0 && pauseCtx->state == 6) {
            sSlideOffset = 16; // content slides in on a tab change
        }
        sLastPage = pauseCtx->pageIndex;
        if (pauseCtx->pageIndex != PAUSE_EQUIP && sEquipCategory >= 0) {
            GlassClosePicker();
        }
        if (sZone == GLASS_ZONE_PICKER && pauseCtx->pageIndex != PAUSE_EQUIP) {
            sZone = GLASS_ZONE_CONTENT;
        }
    }

    if ((TouchHud_GetState() & 1) != 0) {
        return; // SoH menu open: pause chrome hides instead of stacking under it
    }
    GlassDrawHearts(play, alpha);
    GlassDrawTitle(play, alpha);
    GlassDrawRail(play, alpha);
    GlassDrawBar(play, alpha);
    if (pauseCtx->state == 7) {
        // The save prompt is a Glass panel, not the blue textbox: sync the
        // panel view with the prompt state machine and draw it over chrome.
        if (pauseCtx->unk_1EC == 4) {
            sPanelView = GLASS_PANEL_CONTINUE;
        } else if (pauseCtx->unk_1EC <= 1) {
            sPanelView = GLASS_PANEL_SAVE;
        }
        if (sPanelView == GLASS_PANEL_SAVE || sPanelView == GLASS_PANEL_CONTINUE) {
            GlassSaveSync(play);
            GlassDrawPanel(play, alpha);
        }
        return;
    }
    if (sPanelView == GLASS_PANEL_SAVE || sPanelView == GLASS_PANEL_CONTINUE) {
        sPanelView = GLASS_PANEL_NONE; // prompt finished: back to the page
        sZone = GLASS_ZONE_CONTENT;
    }
    if (sPendingPage >= 0 || sPanelView != GLASS_PANEL_NONE) {
        // Stepping between tabs draws chrome only (intermediate pages used
        // to flash/ghost), and an open panel replaces the page under it.
        if (sPanelView != GLASS_PANEL_NONE) {
            GlassDrawPanel(play, alpha);
        }
        return;
    }
    switch (pauseCtx->pageIndex) {
        case PAUSE_ITEM:
            GlassDrawItems(play, alpha);
            break;
        case PAUSE_EQUIP:
            GlassDrawEquipment(play, alpha);
            break;
        case PAUSE_QUEST:
            GlassDrawCollection(play, alpha);
            break;
        case PAUSE_MAP:
            GlassDrawMap(play, alpha);
            break;
        default:
            break;
    }
    if (sPanelView != GLASS_PANEL_NONE) {
        GlassDrawPanel(play, alpha);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Input: focus zones (rail / content / picker / bar / panel), contextual Back.
// Gamepad works with Native Touch Menus off; touch taps hit the same rects that are drawn.
// ---------------------------------------------------------------------------------------------------------------
static s32 sEquipFocusCategory = 0;

static void GlassInject(PlayState* play, u16 button) {
    play->state.input[0].press.button |= button;
    play->state.input[0].cur.button |= button;
}

static void GlassSyncItemCursor(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 cursor = pauseCtx->cursorSlot[PAUSE_ITEM];

    if (cursor < 0 || cursor >= 24) {
        cursor = 0;
    }
    pauseCtx->cursorSlot[PAUSE_ITEM] = (s16)cursor;
    pauseCtx->cursorPoint[PAUSE_ITEM] = (s16)cursor;
    pauseCtx->cursorItem[PAUSE_ITEM] = gSaveContext.inventory.items[cursor];
    pauseCtx->cursorSpecialPos = 0;
}

static void GlassSyncEquipCursor(PlayState* play, s32 slot) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (slot < 0 || slot >= 16) {
        slot = 1;
    }
    pauseCtx->cursorSlot[PAUSE_EQUIP] = (s16)slot;
    pauseCtx->cursorPoint[PAUSE_EQUIP] = (s16)slot;
    pauseCtx->cursorItem[PAUSE_EQUIP] = KaleidoScope_EquipCursorItemForSlot(play, (s16)slot);
    pauseCtx->cursorSpecialPos = 0;
}

static void GlassClosePicker(void) {
    sEquipCategory = -1;
    sEquipPreviewSlot = -1;
    KaleidoScope_ClearEquipPreview();
    if (sZone == GLASS_ZONE_PICKER) {
        sZone = GLASS_ZONE_CONTENT;
    }
}

static void GlassOpenPicker(PlayState* play, s32 category) {
    s32 col;

    sEquipCategory = category;
    sEquipFocusCategory = category;
    sZone = GLASS_ZONE_PICKER;
    sEquipPreviewSlot = category * 4 + 1;
    for (col = 1; col <= 3; col++) {
        if (KaleidoScope_EquipSlotEquipped((s16)(category * 4 + col))) {
            sEquipPreviewSlot = category * 4 + col;
        }
    }
    GlassSyncEquipCursor(play, sEquipPreviewSlot);
    KaleidoScope_SetEquipPreview((s16)category, (s16)(sEquipPreviewSlot & 3));
    GlassSfx(NA_SE_SY_CURSOR);
}

static void GlassSetPreview(PlayState* play, s32 slot) {
    sEquipPreviewSlot = slot;
    GlassSyncEquipCursor(play, slot);
    KaleidoScope_SetEquipPreview((s16)(slot >> 2), (s16)(slot & 3));
    GlassSfx(NA_SE_SY_CURSOR);
}

static void GlassGoToPage(PlayState* play, s32 page) {
    PauseContext* pauseCtx = &play->pauseCtx;

    GlassClosePicker();
    sPanelView = GLASS_PANEL_NONE;
    if (page == pauseCtx->pageIndex) {
        sZone = GLASS_ZONE_CONTENT;
        return;
    }
    sPendingPage = page;
    sZone = GLASS_ZONE_CONTENT;
    GlassSfx(NA_SE_SY_CURSOR);
}

static void GlassRailActivate(PlayState* play, s32 index) {
    if (index == 4) {
        QuestLog_OpenFromPause();
        GlassSfx(NA_SE_SY_DECIDE);
        return;
    }
    GlassGoToPage(play, sGlassRailPages[index]);
}

static void GlassAssignCursorItem(PlayState* play, s32 target) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 slot = pauseCtx->cursorSlot[PAUSE_ITEM];
    u16 item;
    s32 x0, y0, x1, y1;

    GlassSyncItemCursor(play);
    slot = pauseCtx->cursorSlot[PAUSE_ITEM];
    item = gSaveContext.inventory.items[slot];
    if (!ItemAssign_Validate(slot, item) || !CHECK_AGE_REQ_SLOT(slot)) {
        GlassSfx(NA_SE_SY_ERROR);
        return;
    }
    GlassItemCellRect(slot, &x0, &y0, &x1, &y1);
    KaleidoScope_SetupItemEquipToTarget(play, target, item, (u16)slot,
                                        (s16)(((x0 + x1) / 2 - 160) / 1.03f),
                                        (s16)((120 - (y0 + y1) / 2) / 1.03f));
}

static void GlassAssignEquipPreview(PlayState* play, s32 target) {
    s32 slot = sEquipPreviewSlot;
    u16 item;
    s16 assignSlot;

    if (slot < 0 || slot >= 16 || (slot & 3) == 0) {
        GlassSfx(NA_SE_SY_ERROR);
        return;
    }
    item = KaleidoScope_EquipCursorItemForSlot(play, (s16)slot);
    assignSlot = KaleidoScope_EquipAssignableSlot(item);
    if (assignSlot < 0 || !KaleidoScope_EquipSlotOwned((s16)slot) ||
        !CHECK_AGE_REQ_EQUIP(slot >> 2, (slot & 3) - 1)) {
        GlassSfx(NA_SE_SY_ERROR);
        return;
    }
    KaleidoScope_SetupItemEquipToTarget(play, target, item, (u16)assignSlot, 0, 0);
}

static void GlassEquipPreviewCommit(PlayState* play) {
    if (sEquipPreviewSlot < 0) {
        return;
    }
    if (KaleidoScope_EquipCommitSlot(play, (s16)sEquipPreviewSlot)) {
        GlassSyncEquipCursor(play, sEquipPreviewSlot);
    } else {
        GlassSfx(NA_SE_SY_ERROR);
    }
}

// Mirror the save prompt state machine (BetterSaveMenu or vanilla) in the
// Glass panel: how many choices it has, and keep its choice in sync.
static void GlassSaveSync(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    bool betterSave = CVarGetInteger(CVAR_ENHANCEMENT("BetterSaveMenu"), 1) != 0;

    if (pauseCtx->unk_1EC == 4 && !betterSave) {
        sSaveChoiceCount = 1; // vanilla "saved" confirmation
    } else if (pauseCtx->unk_1EC == 4) {
        s16 scene = gSaveContext.savedSceneNum;
        bool dungeon = scene == SCENE_DEKU_TREE || scene == SCENE_DEKU_TREE_BOSS || scene == SCENE_DODONGOS_CAVERN ||
                       scene == SCENE_DODONGOS_CAVERN_BOSS || scene == SCENE_JABU_JABU ||
                       scene == SCENE_JABU_JABU_BOSS || scene == SCENE_FOREST_TEMPLE ||
                       scene == SCENE_FOREST_TEMPLE_BOSS || scene == SCENE_FIRE_TEMPLE ||
                       scene == SCENE_FIRE_TEMPLE_BOSS || scene == SCENE_WATER_TEMPLE ||
                       scene == SCENE_WATER_TEMPLE_BOSS || scene == SCENE_SPIRIT_TEMPLE ||
                       scene == SCENE_SPIRIT_TEMPLE_BOSS || scene == SCENE_SHADOW_TEMPLE ||
                       scene == SCENE_SHADOW_TEMPLE_BOSS || scene == SCENE_BOTTOM_OF_THE_WELL ||
                       scene == SCENE_GERUDO_TRAINING_GROUND || scene == SCENE_ICE_CAVERN ||
                       scene == SCENE_INSIDE_GANONS_CASTLE || scene == SCENE_GANONS_TOWER ||
                       scene == SCENE_GANONS_TOWER_COLLAPSE_EXTERIOR || scene == SCENE_GANONS_TOWER_COLLAPSE_INTERIOR ||
                       scene == SCENE_GANONDORF_BOSS || scene == SCENE_GANON_BOSS ||
                       scene == SCENE_INSIDE_GANONS_CASTLE_COLLAPSE;
        sSaveChoiceCount = (dungeon || CVarGetInteger(CVAR_ENHANCEMENT("RememberSaveLocation"), 0) != 0) ? 3 : 2;
    } else {
        sSaveChoiceCount = 2;
    }
    if (sPanelIndex < 0) {
        sPanelIndex = 0;
    } else if (sPanelIndex >= GlassPanelButtonCount()) {
        sPanelIndex = GlassPanelButtonCount() - 1;
    }
    play->msgCtx.choiceIndex = (u8)sPanelIndex;
    pauseCtx->promptChoice = (s16)sPanelIndex;
}

static void GlassPanelActivate(PlayState* play) {
    if (sPanelView == GLASS_PANEL_SLOTS) {
        if (sPanelIndex < 3) {
            if (!KaleidoScope_MapSidebarSlotUsable(sPanelIndex)) {
                GlassSfx(NA_SE_SY_ERROR);
                return;
            }
            sPanelSlot = sPanelIndex;
            sPanelView = GLASS_PANEL_CONFIRM;
            sPanelIndex = 1; // default to Cancel
            GlassSfx(NA_SE_SY_DECIDE);
        } else {
            sPanelView = GLASS_PANEL_NONE;
            sZone = GLASS_ZONE_CONTENT;
            GlassSfx(NA_SE_SY_CANCEL);
        }
    } else if (sPanelView == GLASS_PANEL_CONFIRM) {
        if (sPanelIndex == 0) {
            sPanelView = GLASS_PANEL_NONE;
            KaleidoScope_MapSidebarLoadSlot(play, sPanelSlot);
        } else {
            sPanelView = GLASS_PANEL_SLOTS;
            sPanelIndex = sPanelSlot;
            GlassSfx(NA_SE_SY_CANCEL);
        }
    } else if (sPanelView == GLASS_PANEL_SAVE || sPanelView == GLASS_PANEL_CONTINUE) {
        GlassSaveSync(play);
        GlassSfx(NA_SE_SY_DECIDE);
        GlassInject(play, BTN_A); // the prompt state machine advances on A
        if (sPanelView == GLASS_PANEL_SAVE && sPanelIndex == 0) {
            sPanelIndex = 0; // Continue panel starts on Continue
        }
    }
}

static void GlassBack(PlayState* play) {
    if (sPanelView == GLASS_PANEL_SAVE) {
        sPanelIndex = 1; // No
        GlassPanelActivate(play);
    } else if (sPanelView == GLASS_PANEL_CONTINUE) {
        sPanelIndex = 0; // Continue
        GlassPanelActivate(play);
    } else if (sPanelView == GLASS_PANEL_CONFIRM) {
        sPanelView = GLASS_PANEL_SLOTS;
        sPanelIndex = sPanelSlot;
        GlassSfx(NA_SE_SY_CANCEL);
    } else if (sPanelView == GLASS_PANEL_SLOTS) {
        sPanelView = GLASS_PANEL_NONE;
        sZone = GLASS_ZONE_CONTENT;
        GlassSfx(NA_SE_SY_CANCEL);
    } else if (sZone == GLASS_ZONE_PICKER) {
        GlassClosePicker();
        GlassSfx(NA_SE_SY_CANCEL);
    } else if (sZone == GLASS_ZONE_RAIL || sZone == GLASS_ZONE_BAR) {
        sZone = GLASS_ZONE_CONTENT;
        GlassSfx(NA_SE_SY_CANCEL);
    } else {
        GlassInject(play, BTN_START); // close like Start
    }
}

static void GlassOk(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (sZone == GLASS_ZONE_PANEL) {
        GlassPanelActivate(play);
    } else if (sZone == GLASS_ZONE_RAIL) {
        GlassRailActivate(play, sRailIndex);
    } else if (sZone == GLASS_ZONE_PICKER) {
        GlassEquipPreviewCommit(play);
    } else if (pauseCtx->pageIndex == PAUSE_EQUIP) {
        GlassOpenPicker(play, sEquipFocusCategory);
    } else if (pauseCtx->pageIndex == PAUSE_ITEM || pauseCtx->pageIndex == PAUSE_MAP) {
        GlassInject(play, BTN_A); // item cycling / map cursor consume A
    } else {
        GlassSfx(NA_SE_SY_DECIDE);
    }
}

static void GlassBarActivate(PlayState* play, s32 index) {
    switch (index) {
        case 0:
            // Bar Back closes the pause (like Start); only an open panel or
            // picker steps back first. Returning focus to content here made
            // the bar Back button look broken.
            if (sPanelView != GLASS_PANEL_NONE || sZone == GLASS_ZONE_PICKER) {
                GlassBack(play);
            } else {
                GlassInject(play, BTN_START);
            }
            break;
        case 1:
            sPanelView = GLASS_PANEL_SAVE;
            sPanelIndex = 0;
            sZone = GLASS_ZONE_PANEL;
            KaleidoScope_MapSidebarOpenSavePrompt(play);
            break;
        case 2:
            sPanelView = GLASS_PANEL_SLOTS;
            sPanelIndex = 0;
            sZone = GLASS_ZONE_PANEL;
            GlassSfx(NA_SE_SY_DECIDE);
            break;
        case 3:
            SohGui_ToggleMenuFromPause();
            break;
        default:
            sZone = GLASS_ZONE_CONTENT;
            GlassOk(play);
            break;
    }
}

static void GlassMoveContent(PlayState* play, s32 dirX, s32 dirY) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (pauseCtx->pageIndex == PAUSE_ITEM) {
        s32 cursor = pauseCtx->cursorSlot[PAUSE_ITEM];
        s32 col, row;

        if (cursor < 0 || cursor >= 24) {
            cursor = 0;
        }
        col = cursor % 6;
        row = cursor / 6;
        if (dirX < 0 && col == 0) {
            sZone = GLASS_ZONE_RAIL;
            sRailIndex = 2;
            GlassSfx(NA_SE_SY_CURSOR);
            return;
        }
        if (dirY > 0 && row == 3) {
            sZone = GLASS_ZONE_BAR;
            GlassSfx(NA_SE_SY_CURSOR);
            return;
        }
        col = (col + dirX + 6) % 6;
        row = (row + dirY + 4) % 4;
        pauseCtx->cursorSlot[PAUSE_ITEM] = (s16)(row * 6 + col);
        GlassSyncItemCursor(play);
        GlassSfx(NA_SE_SY_CURSOR);
    } else if (pauseCtx->pageIndex == PAUSE_EQUIP) {
        // Spatial category choice around Link: up sword, left tunic, right shield, down boots.
        if (dirY < 0) {
            sEquipFocusCategory = 0;
        } else if (dirY > 0) {
            sEquipFocusCategory = 3;
        } else if (dirX < 0) {
            sEquipFocusCategory = 2;
        } else if (dirX > 0) {
            sEquipFocusCategory = 1;
        }
        GlassSyncEquipCursor(play, sEquipFocusCategory * 4 + 1);
        GlassSfx(NA_SE_SY_CURSOR);
    } else if (pauseCtx->pageIndex == PAUSE_QUEST) {
        s32 i;
        s32 index = 0;

        for (i = 0; i < GLASS_QUEST_COUNT; i++) {
            if (sGlassQuestSlots[i] == pauseCtx->cursorSlot[PAUSE_QUEST]) {
                index = i;
            }
        }
        if (dirX < 0 && index == 0) {
            sZone = GLASS_ZONE_RAIL;
            sRailIndex = 0;
            GlassSfx(NA_SE_SY_CURSOR);
            return;
        }
        index = (index + dirX + dirY + GLASS_QUEST_COUNT) % GLASS_QUEST_COUNT;
        pauseCtx->cursorSlot[PAUSE_QUEST] = sGlassQuestSlots[index];
        pauseCtx->cursorPoint[PAUSE_QUEST] = sGlassQuestSlots[index];
        pauseCtx->cursorSpecialPos = 0;
        GlassSfx(NA_SE_SY_CURSOR);
    }
    // Map content navigation lives in the map draw; Glass only gates it by zone.
}

void KaleidoScope_GlassUpdateInput(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    Input* input = &play->state.input[0];
    s32 press;
    s32 dirX = 0;
    s32 dirY = 0;
    s32 stickX, stickY;

    if (sSlideOffset > 0) {
        sSlideOffset -= 2;
        if (sSlideOffset < 0) {
            sSlideOffset = 0;
        }
    }
    if (pauseCtx->state == 6 && pauseCtx->unk_1E4 == 7) {
        KaleidoScope_EquipTimerTick(play); // equipment equip timer normally ticks in the old draw
    }
    if (pauseCtx->state == 7) {
        // Save prompt panel: gamepad moves/activates, B always steps out
        // (No on the save question, Continue after saving).
        s32 press7 = input->press.button;

        if (sPanelView != GLASS_PANEL_SAVE && sPanelView != GLASS_PANEL_CONTINUE) {
            sPanelView = (pauseCtx->unk_1EC == 4) ? GLASS_PANEL_CONTINUE : GLASS_PANEL_SAVE;
            sPanelIndex = 0;
            sZone = GLASS_ZONE_PANEL;
        }
        GlassSaveSync(play);
        if (CHECK_BTN_ALL(press7, BTN_DUP) || pauseCtx->stickRelY > 30) {
            sPanelIndex = (sPanelIndex + GlassPanelButtonCount() - 1) % GlassPanelButtonCount();
            GlassSfx(NA_SE_SY_CURSOR);
        } else if (CHECK_BTN_ALL(press7, BTN_DDOWN) || pauseCtx->stickRelY < -30) {
            sPanelIndex = (sPanelIndex + 1) % GlassPanelButtonCount();
            GlassSfx(NA_SE_SY_CURSOR);
        }
        GlassSaveSync(play);
        if (CHECK_BTN_ALL(press7, BTN_B)) {
            input->press.button &= ~BTN_B;
            input->cur.button &= ~BTN_B;
            GlassBack(play);
        } else if (CHECK_BTN_ALL(press7, BTN_A)) {
            GlassSaveSync(play); // A itself advances the prompt
        }
        return;
    }
    if (pauseCtx->state != 6 || pauseCtx->unk_1E4 != 0) {
        return;
    }
    if (QuestLog_IsOpen() || (TouchHud_GetState() & 1) != 0) {
        return; // Journal / SoH menu own input while open
    }

    // One ring step per frame towards a tapped tab; Back/OK wait for arrival so an
    // intermediate page (Map) never consumes them.
    if (sPendingPage >= 0) {
        if (sPendingPage == pauseCtx->pageIndex) {
            sPendingPage = -1;
            pauseCtx->cursorSpecialPos = 0;
            sZone = GLASS_ZONE_CONTENT;
            if (sDeferredAction == TOUCH_MENU_ACTION_BACK) {
                sDeferredAction = 0;
                GlassBack(play);
            } else if (sDeferredAction == TOUCH_MENU_ACTION_OK) {
                sDeferredAction = 0;
                GlassOk(play);
            }
        } else {
            s32 diff = (sPendingPage - pauseCtx->pageIndex + 4) % 4;
            KaleidoScope_SwitchPage(pauseCtx, (diff == 3) ? 0 : 2);
        }
        return;
    }

    // Map draw leaves the cursor on a page arrow at its edges: that means rail/bar focus here.
    if (pauseCtx->pageIndex == PAUSE_MAP && sZone == GLASS_ZONE_CONTENT) {
        if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) {
            pauseCtx->cursorSpecialPos = 0;
            sZone = GLASS_ZONE_RAIL;
            sRailIndex = 3;
        } else if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_RIGHT) {
            pauseCtx->cursorSpecialPos = 0;
            sZone = GLASS_ZONE_BAR;
        }
    } else if (pauseCtx->cursorSpecialPos != 0) {
        pauseCtx->cursorSpecialPos = 0;
    }

    press = input->press.button; // capture B before consuming it below
    if (CHECK_BTN_ALL(press, BTN_B)) {
        // Glass owns B in pause: consume it so the vanilla update does not
        // also open the save prompt on the same press (double action).
        input->press.button &= ~BTN_B;
        input->cur.button &= ~BTN_B;
    }
    stickX = (pauseCtx->stickRelX > 30) ? 1 : (pauseCtx->stickRelX < -30) ? -1 : 0;
    stickY = (pauseCtx->stickRelY > 30) ? -1 : (pauseCtx->stickRelY < -30) ? 1 : 0; // stick up = menu up
    if (stickX != 0 && sStickPrevX == 0) {
        dirX = stickX;
    }
    if (stickY != 0 && sStickPrevY == 0) {
        dirY = stickY;
    }
    sStickPrevX = stickX;
    sStickPrevY = stickY;

    if (sZone == GLASS_ZONE_PANEL) {
        if (CHECK_BTN_ALL(press, BTN_DUP)) {
            dirY = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DDOWN)) {
            dirY = 1;
        }
        if (dirY != 0) {
            sPanelIndex = (sPanelIndex + dirY + GlassPanelButtonCount()) % GlassPanelButtonCount();
            GlassSfx(NA_SE_SY_CURSOR);
        }
        if (CHECK_BTN_ALL(press, BTN_A)) {
            GlassPanelActivate(play);
        } else if (CHECK_BTN_ALL(press, BTN_B)) {
            GlassBack(play);
        }
        return;
    }

    if (sZone == GLASS_ZONE_RAIL) {
        if (CHECK_BTN_ALL(press, BTN_DUP)) {
            dirY = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DDOWN)) {
            dirY = 1;
        }
        if (dirY != 0) {
            sRailIndex = (sRailIndex + dirY + GLASS_RAIL_COUNT) % GLASS_RAIL_COUNT;
            GlassSfx(NA_SE_SY_CURSOR);
        }
        if (dirX > 0 || CHECK_BTN_ALL(press, BTN_DRIGHT)) {
            sZone = GLASS_ZONE_CONTENT;
            GlassSfx(NA_SE_SY_CURSOR);
        } else if (CHECK_BTN_ALL(press, BTN_A)) {
            GlassRailActivate(play, sRailIndex);
        } else if (CHECK_BTN_ALL(press, BTN_B)) {
            GlassBack(play);
        }
        return;
    }

    if (sZone == GLASS_ZONE_BAR) {
        if (CHECK_BTN_ALL(press, BTN_DLEFT)) {
            dirX = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DRIGHT)) {
            dirX = 1;
        }
        if (dirX != 0) {
            sBarIndex = (sBarIndex + dirX + GLASS_BAR_COUNT) % GLASS_BAR_COUNT;
            GlassSfx(NA_SE_SY_CURSOR);
        }
        if (dirY < 0 || CHECK_BTN_ALL(press, BTN_DUP)) {
            sZone = GLASS_ZONE_CONTENT;
            GlassSfx(NA_SE_SY_CURSOR);
        } else if (CHECK_BTN_ALL(press, BTN_A)) {
            GlassBarActivate(play, sBarIndex);
        } else if (CHECK_BTN_ALL(press, BTN_B)) {
            GlassBack(play);
        }
        return;
    }

    if (sZone == GLASS_ZONE_PICKER) {
        s32 target;

        if (CHECK_BTN_ALL(press, BTN_DLEFT) && !RemakeControls_IsEnabled()) {
            dirX = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DRIGHT) && !RemakeControls_IsEnabled()) {
            dirX = 1;
        }
        if (dirX != 0 && sEquipPreviewSlot >= 0) {
            s32 col = (sEquipPreviewSlot & 3) + dirX;
            if (col < 1) {
                col = 3;
            }
            if (col > 3) {
                col = 1;
            }
            GlassSetPreview(play, sEquipCategory * 4 + col);
        }
        target = ItemAssign_TargetForPress((unsigned int)press, 1);
        if (target >= 0) {
            GlassAssignEquipPreview(play, target);
        } else if (CHECK_BTN_ALL(press, BTN_A)) {
            GlassEquipPreviewCommit(play);
        } else if (CHECK_BTN_ALL(press, BTN_B)) {
            GlassBack(play);
        }
        return;
    }

    // Content zone
    if (pauseCtx->pageIndex == PAUSE_ITEM) {
        s32 target;

        KaleidoScope_HandleItemCycles(play); // mask/trade/Nayru cycling + bomb-arrow mode (A press)
        target = ItemAssign_TargetForPress((unsigned int)press, 1);
        if (target >= 0) {
            GlassAssignCursorItem(play, target);
            return;
        }
        if (!RemakeControls_IsEnabled()) {
            if (CHECK_BTN_ALL(press, BTN_DLEFT)) {
                dirX = -1;
            }
            if (CHECK_BTN_ALL(press, BTN_DRIGHT)) {
                dirX = 1;
            }
            if (CHECK_BTN_ALL(press, BTN_DUP)) {
                dirY = -1;
            }
            if (CHECK_BTN_ALL(press, BTN_DDOWN)) {
                dirY = 1;
            }
        }
    } else if (pauseCtx->pageIndex != PAUSE_MAP) {
        if (CHECK_BTN_ALL(press, BTN_DLEFT)) {
            dirX = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DRIGHT)) {
            dirX = 1;
        }
        if (CHECK_BTN_ALL(press, BTN_DUP)) {
            dirY = -1;
        }
        if (CHECK_BTN_ALL(press, BTN_DDOWN)) {
            dirY = 1;
        }
    }
    if (pauseCtx->pageIndex == PAUSE_QUEST && CHECK_BTN_ALL(press, BTN_Z)) {
        sCollectionTab = (sCollectionTab == 0) ? 1 : 0;
        GlassSfx(NA_SE_SY_CURSOR);
    }
    if (dirX != 0 || dirY != 0) {
        GlassMoveContent(play, dirX, dirY);
    }
    if (CHECK_BTN_ALL(press, BTN_A) && pauseCtx->pageIndex == PAUSE_EQUIP) {
        GlassOpenPicker(play, sEquipFocusCategory);
    }
    // B keeps its vanilla meaning (save prompt) outside Glass sub-views; the
    // contextual Back is the touch Back pill / bar button.
    if (CHECK_BTN_ALL(press, BTN_B)) {
        sPanelView = GLASS_PANEL_SAVE;
        sPanelIndex = 0;
        sZone = GLASS_ZONE_PANEL;
        KaleidoScope_MapSidebarOpenSavePrompt(play);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Touch: taps hit the same rects that are drawn; swipe switches tab.
// ---------------------------------------------------------------------------------------------------------------
static bool GlassInRect(f32 x, f32 y, s32 x0, s32 y0, s32 x1, s32 y1) {
    return x >= x0 && x < x1 && y >= y0 && y < y1;
}

static void GlassHandleTap(PlayState* play, f32 x, f32 y) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 i;

    if (sPanelView != GLASS_PANEL_NONE) {
        for (i = 0; i < GlassPanelButtonCount(); i++) {
            s32 x0, y0, x1, y1;
            GlassPanelButtonRect(i, &x0, &y0, &x1, &y1);
            if (GlassInRect(x, y, x0, y0, x1, y1)) {
                sZone = GLASS_ZONE_PANEL;
                sPanelIndex = i;
                GlassPanelActivate(play);
                return;
            }
        }
        return;
    }
    for (i = 0; i < GLASS_RAIL_COUNT; i++) {
        s32 x0, y0, x1, y1;
        GlassRailRect(i, &x0, &y0, &x1, &y1);
        if (GlassInRect(x, y, x0, y0, x1, y1)) {
            sRailIndex = i;
            GlassRailActivate(play, i);
            return;
        }
    }
    for (i = 0; i < GLASS_BAR_COUNT; i++) {
        s32 x0, y0, x1, y1;
        GlassBarRect(i, &x0, &y0, &x1, &y1);
        if (GlassInRect(x, y, x0, y0 - 2, x1, y1 + 2)) {
            sBarIndex = i;
            sZone = GLASS_ZONE_BAR;
            GlassBarActivate(play, i);
            return;
        }
    }
    sZone = (sEquipCategory >= 0) ? GLASS_ZONE_PICKER : GLASS_ZONE_CONTENT;
    if (pauseCtx->pageIndex == PAUSE_ITEM) {
        s32 count = ItemAssign_TargetCount();
        s32 slot;
        for (i = 0; i < count; i++) {
            s32 x0, y0, x1, y1;
            GlassChipRect(i, count, &x0, &y0, &x1, &y1);
            if (GlassInRect(x, y, x0, y0, x1, y1)) {
                GlassAssignCursorItem(play, ItemAssign_TargetAt(i));
                return;
            }
        }
        for (slot = 0; slot < 24; slot++) {
            s32 x0, y0, x1, y1;
            GlassItemCellRect(slot, &x0, &y0, &x1, &y1);
            if (GlassInRect(x, y, x0, y0, x1, y1)) {
                if (pauseCtx->cursorSlot[PAUSE_ITEM] == slot) {
                    GlassInject(play, BTN_A); // second tap: cycle mask/trade item
                } else {
                    pauseCtx->cursorSlot[PAUSE_ITEM] = (s16)slot;
                    GlassSyncItemCursor(play);
                    GlassSfx(NA_SE_SY_CURSOR);
                }
                return;
            }
        }
    } else if (pauseCtx->pageIndex == PAUSE_EQUIP) {
        s32 x0, y0, x1, y1;
        GlassEquipButtonRect(&x0, &y0, &x1, &y1);
        if (GlassInRect(x, y, x0, y0, x1, y1)) {
            GlassEquipPreviewCommit(play);
            return;
        }
        if (sEquipCategory >= 0) {
            s32 col;
            for (col = 1; col <= 3; col++) {
                s32 cx, cy;
                s32 slot = sEquipCategory * 4 + col;
                GlassEquipChoiceCenter(sEquipCategory, col, &cx, &cy);
                if (GlassInRect(x, y, cx - 17, cy - 17, cx + 17, cy + 17)) {
                    if (sEquipPreviewSlot == slot) {
                        GlassEquipPreviewCommit(play); // tap again to equip
                    } else {
                        GlassSetPreview(play, slot);
                    }
                    return;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            s32 cx, cy;
            GlassEquipCategoryCenter(i, &cx, &cy);
            if (GlassInRect(x, y, cx - 17, cy - 17, cx + 17, cy + 17)) {
                if (sEquipCategory == i) {
                    GlassClosePicker();
                    GlassSfx(NA_SE_SY_CANCEL);
                } else {
                    GlassOpenPicker(play, i);
                }
                return;
            }
        }
        // Upgrade column: tap shows its detail
        {
            s32 cx0, cx1;
            s32 row;
            GlassContentRect(&cx0, &cx1);
            for (row = 0; row < 4; row++) {
                s32 cx = cx0 + 15 + sSlideOffset;
                s32 cy = 52 + row * 40;
                if (GlassInRect(x, y, cx - 15, cy - 15, cx + 15, cy + 15)) {
                    GlassClosePicker();
                    sEquipPreviewSlot = row * 4;
                    GlassSyncEquipCursor(play, row * 4);
                    GlassSfx(NA_SE_SY_CURSOR);
                    return;
                }
            }
        }
    } else if (pauseCtx->pageIndex == PAUSE_QUEST) {
        s32 cx0, cx1;
        s32 tab;
        GlassContentRect(&cx0, &cx1);
        for (tab = 0; tab < 2; tab++) {
            s32 px0 = cx0 + sSlideOffset + tab * 74;
            if (GlassInRect(x, y, px0, GLASS_CONTENT_Y0, px0 + 68, GLASS_CONTENT_Y0 + 16)) {
                sCollectionTab = tab;
                GlassSfx(NA_SE_SY_CURSOR);
                return;
            }
        }
        if (sCollectionTab == 1) {
            return;
        }
        for (i = 0; i < GLASS_QUEST_COUNT; i++) {
            s32 cx, cy, radius;
            if (GlassQuestSlotCenter(sGlassQuestSlots[i], &cx, &cy, &radius) &&
                GlassInRect(x, y, cx - radius - 2, cy - radius - 2, cx + radius + 2, cy + radius + 2)) {
                pauseCtx->cursorSlot[PAUSE_QUEST] = sGlassQuestSlots[i];
                pauseCtx->cursorPoint[PAUSE_QUEST] = sGlassQuestSlots[i];
                pauseCtx->cursorSpecialPos = 0;
                GlassSfx(NA_SE_SY_CURSOR);
                return;
            }
        }
    } else if (pauseCtx->pageIndex == PAUSE_MAP) {
        s32 x0, x1;
        s32 dirX = 0;
        s32 dirY = 0;

        GlassContentRect(&x0, &x1);
        if (!GlassInRect(x, y, x0, GLASS_CONTENT_Y0, x1, GLASS_CONTENT_Y1)) {
            return;
        }
        // Edge thirds step the map cursor (world point / dungeon floor);
        // the middle third only takes focus back from the rail/bar.
        if (x < x0 + (x1 - x0) / 3) {
            dirX = -1;
        } else if (x > x1 - (x1 - x0) / 3) {
            dirX = 1;
        }
        if (y < GLASS_CONTENT_Y0 + (GLASS_CONTENT_Y1 - GLASS_CONTENT_Y0) / 3) {
            dirY = -1;
        } else if (y > GLASS_CONTENT_Y1 - (GLASS_CONTENT_Y1 - GLASS_CONTENT_Y0) / 3) {
            dirY = 1;
        }
        sZone = GLASS_ZONE_CONTENT;
        if (KaleidoScope_GlassMapTapStep(play, dirX, dirY)) {
            GlassSfx(NA_SE_SY_CURSOR);
        } else if (dirX != 0 || dirY != 0) {
            GlassSfx(NA_SE_SY_ERROR);
        } else {
            GlassSfx(NA_SE_SY_CURSOR);
        }
    }
}

void KaleidoScope_GlassTouchUpdate(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 action;

    if (!TouchMenu_Enabled()) {
        sTouchGestureActive = false;
        return;
    }
    if (QuestLog_IsOpen() || (TouchHud_GetState() & 1) != 0) {
        sTouchGestureActive = false;
        return;
    }
    if ((pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0 && sPendingPage < 0) || pauseCtx->state == 7) {
        s32 leftEdge = OTRGetRectDimensionFromLeftEdge(0);
        s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
        float nx, ny;
        int phase, pointerId;

        while (TouchMenu_PollPointer(&nx, &ny, &phase, &pointerId)) {
            f32 x, y;
            if (nx < 0.0f) {
                nx = 0.0f;
            } else if (nx > 1.0f) {
                nx = 1.0f;
            }
            if (ny < 0.0f) {
                ny = 0.0f;
            } else if (ny > 1.0f) {
                ny = 1.0f;
            }
            x = leftEdge + nx * (rightEdge - leftEdge);
            y = ny * SCREEN_HEIGHT;
            if (phase == 0) { // down
                if (!sTouchGestureActive) {
                    sTouchGestureActive = true;
                    sTouchGestureId = pointerId;
                    sTouchDownX = x;
                    sTouchDownY = y;
                    sTouchMaxDevX = 0.0f;
                    sTouchMaxDevY = 0.0f;
                }
            } else if (sTouchGestureActive && pointerId == sTouchGestureId) {
                f32 devX = fabsf(x - sTouchDownX);
                f32 devY = fabsf(y - sTouchDownY);
                if (devX > sTouchMaxDevX) {
                    sTouchMaxDevX = devX;
                }
                if (devY > sTouchMaxDevY) {
                    sTouchMaxDevY = devY;
                }
                if (phase == 2) { // up
                    f32 dx = x - sTouchDownX;
                    f32 dy = y - sTouchDownY;
                    sTouchGestureActive = false;
                    if (fabsf(dx) >= 40.0f && fabsf(dx) >= 2.0f * fabsf(dy)) {
                        s32 order[4] = { PAUSE_QUEST, PAUSE_EQUIP, PAUSE_ITEM, PAUSE_MAP };
                        s32 index = 2;
                        s32 i;
                        for (i = 0; i < 4; i++) {
                            if (order[i] == pauseCtx->pageIndex) {
                                index = i;
                            }
                        }
                        index = (index + ((dx < 0.0f) ? 1 : 3)) % 4;
                        if (pauseCtx->state == 6) {
                            GlassGoToPage(play, order[index]);
                        }
                    } else if (sTouchMaxDevX <= 14.0f && sTouchMaxDevY <= 14.0f) {
                        GlassHandleTap(play, sTouchDownX, sTouchDownY);
                    }
                } else if (phase == 3) { // cancel
                    sTouchGestureActive = false;
                }
            }
        }
    } else {
        TouchMenu_ClearPointers();
        sTouchGestureActive = false;
    }

    if (pauseCtx->state == 6 || pauseCtx->state == 7) {
        while ((action = TouchMenu_PollAction()) != 0) {
            if (sPendingPage >= 0) {
                if (sDeferredAction == 0) {
                    sDeferredAction = action;
                }
            } else if (pauseCtx->state == 7) {
                if (action == TOUCH_MENU_ACTION_BACK) {
                    GlassBack(play); // No / Continue: Back always exits the prompt
                } else {
                    GlassPanelActivate(play);
                }
            } else if (action == TOUCH_MENU_ACTION_BACK) {
                GlassBack(play);
            } else if (action == TOUCH_MENU_ACTION_OK) {
                GlassOk(play);
            }
        }
    } else {
        while (TouchMenu_PollAction() != 0) {
        }
    }
}
