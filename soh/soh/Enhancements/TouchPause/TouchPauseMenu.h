#pragma once

// Touch pause menu (Settings > Enhancements > Pause Menu > "Touch Pause Menu"): an ImGui overlay drawn over the game's
// pause screen. The game's own menu keeps running underneath (it is only the "engine"); everything here is tap driven.
void TouchPauseMenu_Draw();
bool TouchPauseMenu_IsOpen();
