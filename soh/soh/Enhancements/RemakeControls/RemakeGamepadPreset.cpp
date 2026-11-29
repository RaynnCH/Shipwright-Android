// Gamepad layout preset for Modern Item Switching (ported from ReDemake's "Apply Remake Layout").
#include <imgui.h>
#include <cstdint>
#include <memory>

#include <libultraship/bridge/consolevariablebridge.h>
#include <ship/Context.h>
#include <ship/controller/controldeck/ControlDeck.h>
#include <ship/controller/controldevice/controller/mapping/sdl/SDLButtonToButtonMapping.h>
#include <ship/controller/controldevice/controller/mapping/sdl/SDLAxisDirectionToButtonMapping.h>
#include "soh/cvar_prefixes.h"
#include "soh/OTRGlobals.h"

extern "C" {
#include "z64.h"
}

namespace {
constexpr uint8_t kPort = 0;
constexpr int32_t kAxisPositive = 1;

struct ButtonBind {
    CONTROLLERBUTTONS_T bitmask;
    SDL_GameControllerButton button;
};
struct AxisBind {
    CONTROLLERBUTTONS_T bitmask;
    SDL_GameControllerAxis axis;
};

// Layout of the Xbox/PlayStation controller diagram.
const ButtonBind kButtons[] = {
    { BTN_CLEFT, SDL_CONTROLLER_BUTTON_LEFTSHOULDER },   // LB: hold to open quick select; D-Pad / left stick picks
    { BTN_R, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },         // RB: R (shield, next pause page)
    { BTN_A, SDL_CONTROLLER_BUTTON_A },                  // A: actions, hold after a roll to sprint
    { BTN_L, SDL_CONTROLLER_BUTTON_B },                  // B: put away
    { BTN_CDOWN, SDL_CONTROLLER_BUTTON_Y },              // Y: jump
    { BTN_B, SDL_CONTROLLER_BUTTON_X },                  // X: attack
    { BTN_CUSTOM_MAP, SDL_CONTROLLER_BUTTON_BACK },      // View: open map
    { BTN_START, SDL_CONTROLLER_BUTTON_START },          // Menu: open menu
};
const AxisBind kAxes[] = {
    { BTN_Z, SDL_CONTROLLER_AXIS_TRIGGERLEFT },    // LT: target
    { BTN_CUP, SDL_CONTROLLER_AXIS_TRIGGERRIGHT }, // RT: use item
};
// Slots that must end up with no gamepad binding so no button works twice.
const CONTROLLERBUTTONS_T kClearOnly[] = { BTN_CRIGHT };

void Bind(const std::shared_ptr<Ship::ControllerButton>& button,
          const std::shared_ptr<Ship::ControllerButtonMapping>& mapping) {
    button->AddButtonMapping(mapping);
    mapping->SaveToConfig();
    button->SaveButtonMappingIdsToConfig();
}

bool Apply() {
    auto controller = Ship::Context::GetRawInstance()->GetControlDeck()->GetControllerByPort(kPort);
    if (controller == nullptr) return false;
#ifdef CVAR_PREFIX_CONTROLLERS
    CVarSetInteger(CVAR_PREFIX_CONTROLLERS ".Port1.HasConfig", 1);
#endif
    CVarSetInteger(CVAR_SETTING("FreeLook.Enabled"), 1);
    CVarSetInteger(CVAR_SETTING("Controls.RightStickAim"), 1);
    CVarSetInteger(CVAR_ENHANCEMENT("Sprint"), 1);
    CVarSetInteger(CVAR_ENHANCEMENT("SprintMode"), 2); // hold A after a roll
    for (CONTROLLERBUTTONS_T bitmask : kClearOnly) {
        auto button = controller->GetButton(bitmask);
        if (button) button->ClearAllButtonMappingsForDeviceType(Ship::PhysicalDeviceType::SDLGamepad);
    }
    // Switch layout (button swap): Actions on the right button (SDL B) and Put Away on the bottom one (SDL A).
    const bool switchLayout = CVarGetInteger(CVAR_ENHANCEMENT("RemakeControlsPrompts"), 0) == 2;
    for (ButtonBind b : kButtons) {
        if (switchLayout && b.bitmask == BTN_A) b.button = SDL_CONTROLLER_BUTTON_B;
        else if (switchLayout && b.bitmask == BTN_L) b.button = SDL_CONTROLLER_BUTTON_A;
        auto button = controller->GetButton(b.bitmask);
        if (!button) continue;
        button->ClearAllButtonMappingsForDeviceType(Ship::PhysicalDeviceType::SDLGamepad);
        Bind(button, std::make_shared<Ship::SDLButtonToButtonMapping>(kPort, b.bitmask,
                                                                      static_cast<int32_t>(b.button)));
    }
    for (const AxisBind& a : kAxes) {
        auto button = controller->GetButton(a.bitmask);
        if (!button) continue;
        button->ClearAllButtonMappingsForDeviceType(Ship::PhysicalDeviceType::SDLGamepad);
        Bind(button, std::make_shared<Ship::SDLAxisDirectionToButtonMapping>(
                         kPort, a.bitmask, static_cast<int32_t>(a.axis), kAxisPositive));
    }
    return true;
}
} // namespace

extern "C" void RemakeGamepadPreset_Draw() {
    static double messageUntil = 0.0;
    static bool failed = false;
    ImGui::TextWrapped("Sets the gamepad bindings of port 1 to the layout used by Modern Item Switching (Xbox button "
                       "names) and lets the right stick move the camera.");
    if (ImGui::Button("Apply Remake Gamepad Layout")) ImGui::OpenPopup("Apply Remake Gamepad Layout##Confirm");
    if (ImGui::BeginPopupModal("Apply Remake Gamepad Layout##Confirm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(
            "This replaces the gamepad (SDL) bindings of A, B, L, R, Z, Start, Open Map and the four C buttons\n"
            "on port 1, and turns on Free Look, Right Stick Aiming and Sprint (hold A after a roll). The D-Pad,\n"
            "the sticks and the keyboard bindings are not changed.\n\n"
            "  LT  ->  Target (Z)\n  RT  ->  Use Item (C-Up)\n  LB  ->  Hold: Quick Select Items. D-Pad left/right or the left\n         stick picks, release LB, then use with RT\n  RB  ->  R (shield, next page in the pause menu)\n"
            "  View (Back)  ->  Open Map\n  Menu (Start)  ->  Open Menu\n"
            "  A  ->  Actions (roll, then hold A to sprint)\n  B  ->  Put Away\n  Y  ->  Jump (C-Down)\n"
            "  X  ->  Attack\n  D-Pad Up  ->  Talk to Navi\n  D-Pad Left / Right / Down  ->  free item slots\n"
            "                (Accessory, Ocarina, Boots: choose them in the pause menu)\n\n"
            "To undo, use Set Defaults in the controller editor.");
        ImGui::Spacing();
        if (ImGui::Button("Apply")) {
            failed = !Apply();
            messageUntil = ImGui::GetTime() + 4.0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::GetTime() < messageUntil)
        ImGui::TextWrapped("%s", failed ? "Could not find the controller on port 1." : "Remake gamepad layout applied.");
}
