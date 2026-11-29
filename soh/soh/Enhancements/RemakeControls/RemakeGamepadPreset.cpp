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

const ButtonBind kButtons[] = {
    { BTN_CLEFT, SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
    { BTN_CRIGHT, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
    { BTN_B, SDL_CONTROLLER_BUTTON_Y },
    { BTN_CDOWN, SDL_CONTROLLER_BUTTON_X },
    { BTN_A, SDL_CONTROLLER_BUTTON_A },
    { BTN_L, SDL_CONTROLLER_BUTTON_B },
    { BTN_R, SDL_CONTROLLER_BUTTON_BACK },
    { BTN_START, SDL_CONTROLLER_BUTTON_START },
};
const AxisBind kAxes[] = {
    { BTN_Z, SDL_CONTROLLER_AXIS_TRIGGERLEFT },
    { BTN_CUP, SDL_CONTROLLER_AXIS_TRIGGERRIGHT },
};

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
    for (const ButtonBind& b : kButtons) {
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

void RemakeGamepadPreset_Draw() {
    static double messageUntil = 0.0;
    static bool failed = false;
    ImGui::TextWrapped("Sets the gamepad bindings of port 1 to the layout used by Modern Item Switching (Xbox button "
                       "names) and lets the right stick move the camera.");
    if (ImGui::Button("Apply Remake Gamepad Layout")) ImGui::OpenPopup("Apply Remake Gamepad Layout##Confirm");
    if (ImGui::BeginPopupModal("Apply Remake Gamepad Layout##Confirm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(
            "This replaces the gamepad (SDL) bindings of A, B, L, R, Z, Start and the four C buttons on\n"
            "port 1, and turns on Free Look and Right Stick Aiming. The D-Pad, the sticks and the\n"
            "keyboard bindings are not changed.\n\n"
            "  LT (ZL)  ->  Z\n  RT (ZR)  ->  C-Up\n  LB (L)  ->  C-Left\n  RB (R)  ->  C-Right\n"
            "  Y  ->  B\n  X  ->  C-Down\n  A  ->  A\n  B  ->  L\n  Back (-)  ->  R (raise the shield)\n"
            "  Start (+)  ->  Start\n\n"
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
