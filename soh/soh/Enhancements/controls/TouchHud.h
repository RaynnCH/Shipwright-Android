#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int TouchHud_IsActive(void);
int TouchHud_RegularHudVisible(void);
void TouchHud_SetRegularHudVisible(int visible);
int TouchHud_ItemHidden(int slot);
int TouchHud_ItemRect(int slot, int16_t* x, int16_t* y, int16_t* size);
void TouchHud_MarkContent(int slot);
int TouchHud_MapPressed(void);
int TouchHud_NaviUtilityIcon(void);
int TouchHud_NaviPressed(void);
uint32_t TouchHud_Buttons(void);
void TouchHud_Stick(int8_t* x, int8_t* y);
int TouchHud_SetRightStick(int x, int y);
uint32_t TouchHud_RightStick(int8_t* x, int8_t* y);
// Platform-neutral interface used by Android JNI and the native Apple overlay.
int TouchHud_GetState(void);
int TouchHud_GetBindings(int style, int32_t* bindings, int count);
void TouchHud_SetButton(uint32_t mask, int down);
void TouchHud_SetStick(int x, int y);
void TouchHud_Reset(void);
void TouchHud_SetLayout(const float* values, int count, int visible, int useNaviIcon);
// Native touch menus: direct taps in the tabbed pause menu / save prompt / Quest Journal.
// Pointer coordinates are normalized to 0..1 across the screen; phase is 0=down, 1=move, 2=up, 3=cancel.
// TouchHud_GetState bits: 1<<19 pause touch active (Glass also covers the
// opening/save-prompt/closing states), 1<<20 Quest Journal open, 1<<21 save
// prompt, 1<<22 Glass pause (suppress Back/OK pills only, keep touch routing).
#define TOUCH_MENU_ACTION_BACK 1
#define TOUCH_MENU_ACTION_OK 2
int TouchMenu_Enabled(void);
int TouchMenu_PauseActive(void); // native touch pause is on screen (tabbed, state 6): hide gameplay HUD
void TouchMenu_Pointer(float x, float y, int phase, int pointerId);
int TouchMenu_PollPointer(float* x, float* y, int* phase, int* pointerId);
void TouchMenu_ClearPointers(void);
void TouchMenu_QueueAction(int action);
int TouchMenu_PollAction(void);
int TouchMenu_BackPressed(void);
#ifdef __cplusplus
}
#endif
