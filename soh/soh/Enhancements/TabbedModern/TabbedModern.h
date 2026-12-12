#pragma once

// "Modern" style of the Tabbed Pause Menu (gEnhancements.TabbedPauseStyle = 1): the header (title, tabs, rupees), the
// footer and the item description box are drawn here with ImGui, semi transparent over the game's frozen frame.
// The game keeps running underneath as the engine and still draws the page contents.
void TabbedModern_Draw();
bool TabbedModern_IsActive();
