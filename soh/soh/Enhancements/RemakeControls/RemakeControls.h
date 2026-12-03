#pragma once

// C-linked functions: also called by z_parameter.c (uses int instead of s32 on purpose).
extern "C" {
// Is the remake controls system on (CVar)?
int RemakeControls_IsEnabled(void);
// Should D-Pad equip items? (modern mode on OR the "D-Pad equips items" option on)
int RemakeControls_DpadEquipsActive(void);
// 1 = the original HUD should not draw the C buttons (the focused item moves to the corner of the screen)
int RemakeControls_HideOriginalCButtons(void);
// Called by Interface_Draw every frame: is the HUD hiding the C buttons right now (Quest/Map tab)?
void RemakeControls_SetCornerHidden(int hidden);
// Called by Interface_Draw every frame (modern mode): position of the D-Pad up slot, in HUD units
// (N64 320x240, already with the D-Pad position chosen in Cosmetics), the D-Pad alpha (0-255) and whether Navi is
// calling (interfaceCtx->naviCalling). The Navi icon is drawn in RemakeControlsOverlay.cpp.
void RemakeControls_SetNaviIcon(int x, int y, int alpha, int lit);
}
bool RemakeControls_IsCornerHidden();

// Carousel item state (RemakeControls.cpp)
bool RemakeControls_IsCarouselOpen();
// Does the item in this inventory slot apply to Link's current age?
bool RemakeControls_IsSlotUsable(int slot);
// Inventory slots shown in the carousel, already in the current order (default = slot order, or "by type").
// Fills outSlots (up to maxSlots) and returns how many there are. L/R and the on-screen strip use this same list.
int RemakeControls_GetCarouselSlots(int* outSlots, int maxSlots);
// Is "by type" sorting on? (toggled with Y while the carousel is open)
bool RemakeControls_IsSortByType();

// Carousel item strip (RemakeControlsOverlay.cpp).
// Call once per frame, from inside Draw() of a host window WITHOUT a frame (no ImGui::Begin).
// Draws directly on a screen layer: there is no window, title or X for the player to close it.
// Also draws the focused item in the top-right corner (replaces the C buttons on the HUD).
void RemakeControlsOverlay_Draw();
void RemakeControlsOverlay_SetMenuOpen(bool open);
