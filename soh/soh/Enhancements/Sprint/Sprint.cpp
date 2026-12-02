#include <libultraship/bridge.h>
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/OTRGlobals.h"
#include "soh/ShipInit.hpp"
#include "Sprint.h"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
void Player_Action_Roll(Player* player, PlayState* play);
}

#define CVAR_SPRINT CVAR_ENHANCEMENT("Sprint")
#define CVAR_SPRINT_MODE CVAR_ENHANCEMENT("SprintMode") // 0 = toggle, 1 = hold, 2 = hold A after a roll
// Settings (Addon Gameplay > Sprint). Defaults reproduce the previous fixed behaviour.
#define CVAR_SPRINT_SPEED CVAR_ENHANCEMENT("SprintSpeed")                   // top speed, percent (default 130)
#define CVAR_SPRINT_SENSITIVITY CVAR_ENHANCEMENT("SprintSensitivity")       // stick push needed to start, percent
#define CVAR_SPRINT_STAMINA CVAR_ENHANCEMENT("SprintStamina")               // sprint uses stamina
#define CVAR_SPRINT_STAMINA_SEC CVAR_ENHANCEMENT("SprintStaminaSeconds")    // full stamina lasts this long
#define CVAR_SPRINT_RECOVER_SEC CVAR_ENHANCEMENT("SprintStaminaRecovery")   // seconds to refill from empty
#define CVAR_SPRINT_BAR CVAR_ENHANCEMENT("SprintStaminaBar")                // show the stamina bar
#define CVAR_SPRINT_CAMERA CVAR_ENHANCEMENT("SprintCamera")                 // widen the field of view
#define CVAR_SPRINT_FOV CVAR_ENHANCEMENT("SprintFovBoost")                  // degrees added at full sprint
#define CVAR_SPRINT_STEPS CVAR_ENHANCEMENT("SprintStepSound")               // footstep intensity, percent
#define CVAR_SPRINT_SURFACE CVAR_ENHANCEMENT("SprintSurfaceDust")           // dust colour follows the floor
#define CVAR_SPRINT_SLOPE CVAR_ENHANCEMENT("SprintSlope")                   // uphill slows, downhill speeds up
#define CVAR_SPRINT_WINDUP CVAR_ENHANCEMENT("SprintWindUp")                 // frames to reach top speed (default 10)
#define CVAR_SPRINT_WINDDOWN CVAR_ENHANCEMENT("SprintWindDown")             // frames to slow back down (default 5)
#define CVAR_SPRINT_POSE CVAR_ENHANCEMENT("SprintPose")                     // lean + wider arm/leg swing
#define CVAR_SPRINT_POSE_STRENGTH CVAR_ENHANCEMENT("SprintPoseIntensity")   // pose strength, percent
#define CVAR_SPRINT_DUST CVAR_ENHANCEMENT("SprintDust")                     // kicked-up dust
#define CVAR_SPRINT_DUST_AMOUNT CVAR_ENHANCEMENT("SprintDustAmount")        // 0 light, 1 normal, 2 heavy
#define CVAR_SPRINT_TIRED CVAR_ENHANCEMENT("SprintTired")                   // tired animation + slowdown when out of stamina
#define CVAR_SPRINT_TIRED_SLOW CVAR_ENHANCEMENT("SprintTiredSlowdown")      // percent slower while tired (default 30)
#define CVAR_SPRINT_BLOCK_TARGET CVAR_ENHANCEMENT("SprintBlockTarget")      // no sprint while Z-targeting
#define CVAR_SPRINT_BLOCK_SHIELD CVAR_ENHANCEMENT("SprintBlockShield")      // no sprint with the shield raised
#define CVAR_SPRINT_BLOCK_CARRY CVAR_ENHANCEMENT("SprintBlockCarry")        // no sprint while carrying an object

constexpr float kRunSpeedRef = 9.0f;       // reference top run speed used for the start threshold
constexpr float kGameFps = 20.0f;          // the player update runs at the game's 20 Hz tick

static bool sToggled = false;
static bool sRolledHeld = false; // mode 2: A was held through a roll
static bool sActive = false;
static int sStillFrames = 0;
static int sDustTimer = 0;
static float sRamp = 0.0f; // 0..1 wind-up toward full sprint speed
static float sTired = 0.0f; // 0..1, rises while out of stamina, falls once it has recovered
static float sStamina = 1.0f; // 0..1
static bool sExhausted = false; // ran out of stamina: sprint stays off until it has recovered a bit
static float sSlope = 1.0f; // smoothed slope speed factor

static bool SprintEnabled() {
    return CVarGetInteger(CVAR_SPRINT, 0) != 0;
}

static void ClearSprint() {
    sToggled = false;
    sRolledHeld = false;
    sActive = false;
    sStillFrames = 0;
    sDustTimer = 0;
    sRamp = 0.0f;
    sTired = 0.0f;
    sSlope = 1.0f;
}

static bool CanSprintNow(Player* player) {
    constexpr u32 blocked = PLAYER_STATE1_ON_HORSE | PLAYER_STATE1_IN_WATER | PLAYER_STATE1_CLIMBING_LEDGE |
                            PLAYER_STATE1_CLIMBING_LADDER | PLAYER_STATE1_FIRST_PERSON | PLAYER_STATE1_TALKING |
                            PLAYER_STATE1_IN_CUTSCENE;
    u32 extra = 0;
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_TARGET, 0)) {
        extra |= PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL;
    }
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_SHIELD, 0)) {
        extra |= PLAYER_STATE1_SHIELDING;
    }
    if (CVarGetInteger(CVAR_SPRINT_BLOCK_CARRY, 0)) {
        extra |= PLAYER_STATE1_CARRYING_ACTOR;
    }
    return (player->stateFlags1 & (blocked | extra)) == 0 && player->currentBoots != PLAYER_BOOTS_IRON &&
           (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
}


// Speed factor from the ground's slope along the direction Link runs: uphill slows, downhill speeds up a little.
static float SlopeTarget(Player* player) {
    CollisionPoly* poly = player->actor.floorPoly;
    if (poly == nullptr || !CVarGetInteger(CVAR_SPRINT_SLOPE, 1)) {
        return 1.0f;
    }
    float nx = COLPOLY_GET_NORMAL(poly->normal.x);
    float ny = COLPOLY_GET_NORMAL(poly->normal.y);
    float nz = COLPOLY_GET_NORMAL(poly->normal.z);
    if (ny < 0.3f) {
        return 1.0f;
    }
    s16 yaw = player->actor.world.rot.y;
    float grade = -(nx * Math_SinS(yaw) + nz * Math_CosS(yaw)) / ny; // > 0 when the ground rises ahead
    return std::clamp(1.0f - grade * 0.5f, 0.75f, 1.15f);
}

// Dust colour from the floor's sound type (the same value the footsteps use).
static void DustColors(Player* player, Color_RGBA8* prim, Color_RGBA8* env) {
    *prim = { 255, 255, 255, 255 };
    *env = { 170, 130, 90, 255 }; // dirt (default, same as the game's own dust)
    if (!CVarGetInteger(CVAR_SPRINT_SURFACE, 1)) {
        return;
    }
    switch (player->floorSfxOffset) {
        case 1: // sand
            *prim = { 255, 245, 210, 255 };
            *env = { 215, 190, 120, 255 };
            break;
        case 2: // stone
            *prim = { 235, 235, 235, 255 };
            *env = { 140, 140, 150, 255 };
            break;
        case 6: // tall grass
        case 8: // grass
            *prim = { 225, 255, 200, 255 };
            *env = { 90, 140, 70, 255 };
            break;
        case 12: // ice / snow
            *prim = { 255, 255, 255, 255 };
            *env = { 190, 215, 240, 255 };
            break;
        default:
            break;
    }
}

static void UpdateSprint() {
    if (gPlayState == nullptr || !SprintEnabled()) {
        ClearSprint();
        return;
    }
    Player* player = GET_PLAYER(gPlayState);
    Input* input = &gPlayState->state.input[0];
    const bool held = CHECK_BTN_ALL(input->cur.button, BTN_CUSTOM_SPRINT);
    const bool pressed = CHECK_BTN_ALL(input->press.button, BTN_CUSTOM_SPRINT);
    // "Stick sensitivity": how fast Link must already be moving (as a share of a full run) before sprint starts.
    const float startSpeed = std::clamp(CVarGetInteger(CVAR_SPRINT_SENSITIVITY, 35), 10, 90) / 100.0f * kRunSpeedRef;
    const bool moving = player->linearVelocity > startSpeed;
    const bool allowed = CanSprintNow(player);

    if (CVarGetInteger(CVAR_SPRINT_MODE, 0) == 2) {
        // Same button as the roll (A): roll as usual, keep A held and Link keeps going as a sprint.
        const bool aHeld = CHECK_BTN_ALL(input->cur.button, BTN_A);
        if (aHeld && player->actionFunc == Player_Action_Roll) {
            sRolledHeld = true;
        }
        if (!aHeld || !allowed) {
            sRolledHeld = false;
        }
        sActive = sRolledHeld && moving && allowed;
    } else if (CVarGetInteger(CVAR_SPRINT_MODE, 0) == 1) {
        sActive = held && moving && allowed;
    } else {
        if (pressed) {
            sToggled = !sToggled;
        }
        // Toggle ends when Link stops for a moment or can no longer sprint (water, ladders, talking...).
        sStillFrames = moving ? 0 : sStillFrames + 1;
        if (!allowed || sStillFrames > 10) {
            sToggled = false;
        }
        sActive = sToggled && moving && allowed;
    }

    // Stamina: drains while sprinting, refills otherwise. At zero sprint stops until a third has recovered.
    if (CVarGetInteger(CVAR_SPRINT_STAMINA, 0)) {
        const float drain = 1.0f / (std::max(1, CVarGetInteger(CVAR_SPRINT_STAMINA_SEC, 8)) * kGameFps);
        const float refill = 1.0f / (std::max(1, CVarGetInteger(CVAR_SPRINT_RECOVER_SEC, 5)) * kGameFps);
        if (sExhausted && sStamina >= 0.33f) {
            sExhausted = false;
        }
        if (sExhausted) {
            sActive = false;
            sToggled = false;
            sRolledHeld = false;
        }
        sStamina = sActive ? std::max(0.0f, sStamina - drain) : std::min(1.0f, sStamina + refill);
        if (sStamina <= 0.0f) {
            sExhausted = true;
            sActive = false;
            sToggled = false;
            sRolledHeld = false;
        }
    } else {
        sStamina = 1.0f;
        sExhausted = false;
    }

    // Tiredness follows the exhausted state (eased, so Link slumps and recovers gradually).
    sTired += ((sExhausted && CVarGetInteger(CVAR_SPRINT_TIRED, 1) ? 1.0f : 0.0f) - sTired) * 0.2f;
    if (sTired < 0.01f) {
        sTired = 0.0f;
    }

    // Ease into the sprint instead of snapping to speed; ease back out when it ends.
    {
        // 0 frames means "no easing": jump straight to the end value.
        const int upFrames = std::clamp(CVarGetInteger(CVAR_SPRINT_WINDUP, 10), 0, 30);
        const int downFrames = std::clamp(CVarGetInteger(CVAR_SPRINT_WINDDOWN, 5), 0, 30);
        if (sActive) {
            sRamp = upFrames == 0 ? 1.0f : std::min(1.0f, sRamp + 1.0f / upFrames);
        } else {
            sRamp = downFrames == 0 ? 0.0f : std::max(0.0f, sRamp - 1.0f / downFrames);
        }
    }
    sSlope += (SlopeTarget(player) - sSlope) * 0.2f;

    if (sActive && CVarGetInteger(CVAR_SPRINT_DUST, 1)) {
        // Kicked-up dust at the feet, a few frames apart, like the run-dust used when stopping.
        if (--sDustTimer <= 0) {
            static const int kDustInterval[] = { 7, 4, 2 }; // light, normal, heavy
            sDustTimer = kDustInterval[std::clamp(CVarGetInteger(CVAR_SPRINT_DUST_AMOUNT, 1), 0, 2)];
            Vec3f vel = { 0.0f, 0.5f, 0.0f };
            Vec3f accel = { 0.0f, 0.1f, 0.0f };
            Vec3f* foot = &player->actor.shape.feetPos[(gPlayState->gameplayFrames & 4) ? FOOT_LEFT : FOOT_RIGHT];
            Vec3f pos = *foot;
            Color_RGBA8 prim, env;
            DustColors(player, &prim, &env);
            EffectSsDust_Spawn(gPlayState, 5, &pos, &vel, &accel, &prim, &env, 60, 25, 10, 0);
        }
    } else {
        sDustTimer = 0;
    }
}

extern "C" float Sprint_GetRunFactor(Player* player) {
    if (sRamp <= 0.0f || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    const float t = sRamp * sRamp * (3.0f - 2.0f * sRamp); // smoothstep
    const float top = std::clamp(CVarGetInteger(CVAR_SPRINT_SPEED, 130), 100, 200) / 100.0f;
    return (1.0f + (top - 1.0f) * t) * (1.0f + (sSlope - 1.0f) * t);
}

// Field of view added to the main camera while sprinting (eases in and out with the sprint pose).
extern "C" float Sprint_GetFovBoost(void) {
    if (!CVarGetInteger(CVAR_SPRINT_CAMERA, 1) || sRamp <= 0.0f) {
        return 0.0f;
    }
    const float t = sRamp * sRamp * (3.0f - 2.0f * sRamp);
    return t * std::clamp(CVarGetInteger(CVAR_SPRINT_FOV, 6), 0, 15);
}

// Multiplier for the footstep sound's speed input: sprinting steps sound faster and heavier.
extern "C" float Sprint_GetStepFactor(Player* player) {
    if (sRamp <= 0.0f || gPlayState == nullptr || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    return 1.0f + (CVarGetInteger(CVAR_SPRINT_STEPS, 25) / 100.0f) * sRamp;
}

// ---- Stamina display -------------------------------------------------------------------------------------------
// Layouts: 0 bar at the top, 1 bar under the magic meter, 2 wheel beside Link, 3 wheel above Link's head, 4 hidden.
// Styles: 0 Breath of the Wild (thin ring/bar, smooth), 1 Skyward Sword (thick ring/bar split in three, dark centre).
#define CVAR_SPRINT_LAYOUT CVAR_ENHANCEMENT("SprintStaminaLayout")
#define CVAR_SPRINT_STYLE CVAR_ENHANCEMENT("SprintStaminaStyle")
#define CVAR_SPRINT_HUD_SIZE CVAR_ENHANCEMENT("SprintStaminaSize")
#define CVAR_SPRINT_HUD_ALPHA CVAR_ENHANCEMENT("SprintStaminaOpacity")
#define CVAR_SPRINT_HUD_HIDE CVAR_ENHANCEMENT("SprintStaminaHideFull")
#define CVAR_SPRINT_HUD_X CVAR_ENHANCEMENT("SprintStaminaOffsetX")
#define CVAR_SPRINT_HUD_Y CVAR_ENHANCEMENT("SprintStaminaOffsetY")
#define CVAR_SPRINT_HUD_PREVIEW CVAR_ENHANCEMENT("SprintStaminaPreview")

static ImU32 StaminaColor(float v, bool exhausted, int style, float alpha) {
    auto mix = [](int a, int b, float t) { return (int)(a + (b - a) * t); };
    int r, g, b;
    if (exhausted) {
        // Blinks while empty so it is obvious sprint is off until it has recovered.
        const float blink = 0.6f + 0.4f * std::sin((float)ImGui::GetTime() * 14.0f);
        return IM_COL32(230, 60, 50, (int)(255 * alpha * blink));
    }
    if (style == 0) { // Breath of the Wild: green, then yellow when it runs low
        if (v > 0.35f) {
            r = 120; g = 225; b = 80;
        } else {
            const float t = v / 0.35f;
            r = mix(235, 120, t); g = mix(190, 225, t); b = mix(50, 80, t);
        }
    } else { // Skyward Sword: continuous green -> yellow -> red
        if (v > 0.5f) {
            const float t = (v - 0.5f) / 0.5f;
            r = mix(240, 110, t); g = mix(210, 220, t); b = mix(60, 80, t);
        } else {
            const float t = v / 0.5f;
            r = mix(230, 240, t); g = mix(70, 210, t); b = mix(60, 60, t);
        }
    }
    return IM_COL32(r, g, b, (int)(255 * alpha));
}

static void DrawStaminaWheel(ImDrawList* dl, ImVec2 c, float radius, float v, bool exhausted, int style, float alpha) {
    const float pi = 3.14159265f;
    const float thick = style == 0 ? radius * 0.22f : radius * 0.40f;
    const float r = radius - thick * 0.5f;
    const float a0 = -pi * 0.5f;
    if (style == 1) {
        dl->AddCircleFilled(c, radius - thick, IM_COL32(15, 15, 20, (int)(140 * alpha)), 40);
    } else {
        dl->AddCircleFilled(c, radius, IM_COL32(0, 0, 0, (int)(70 * alpha)), 40);
    }
    dl->PathClear();
    dl->PathArcTo(c, r, 0.0f, 2.0f * pi, 48);
    dl->PathStroke(IM_COL32(20, 20, 25, (int)(190 * alpha)), ImDrawFlags_Closed, thick);
    if (v > 0.001f) {
        dl->PathClear();
        dl->PathArcTo(c, r, a0, a0 + 2.0f * pi * std::min(1.0f, v), 48);
        dl->PathStroke(StaminaColor(v, exhausted, style, alpha), 0, thick * (style == 0 ? 0.8f : 0.85f));
    }
    if (style == 1) { // three segments, like the Skyward Sword gauge
        for (int i = 0; i < 3; i++) {
            const float a = a0 + 2.0f * pi * i / 3.0f;
            dl->AddLine(ImVec2(c.x + std::cos(a) * (radius - thick), c.y + std::sin(a) * (radius - thick)),
                        ImVec2(c.x + std::cos(a) * radius, c.y + std::sin(a) * radius),
                        IM_COL32(10, 10, 12, (int)(230 * alpha)), 2.0f);
        }
    }
}

static void DrawStaminaBarShape(ImDrawList* dl, ImVec2 p, float w, float h, float v, bool exhausted, int style,
                                float alpha) {
    dl->AddRectFilled(ImVec2(p.x - 2, p.y - 2), ImVec2(p.x + w + 2, p.y + h + 2), IM_COL32(0, 0, 0, (int)(150 * alpha)),
                      style == 0 ? h * 0.5f + 2 : 3.0f);
    if (v > 0.001f) {
        dl->AddRectFilled(p, ImVec2(p.x + w * std::min(1.0f, v), p.y + h), StaminaColor(v, exhausted, style, alpha),
                          style == 0 ? h * 0.5f : 2.0f);
    }
    if (style == 1) {
        for (int i = 1; i < 3; i++) {
            const float x = p.x + w * i / 3.0f;
            dl->AddLine(ImVec2(x, p.y - 2), ImVec2(x, p.y + h + 2), IM_COL32(10, 10, 12, (int)(230 * alpha)), 2.0f);
        }
    }
}

static bool ProjectToScreen(PlayState* play, Vec3f pos, ImVec2* out) {
    Vec3f dst;
    f32 w = 0.0f;
    SkinMatrix_Vec3fMtxFMultXYZW(&play->viewProjectionMtxF, &pos, &dst, &w);
    if (w <= 0.01f) {
        return false;
    }
    const ImVec2 sz = ImGui::GetIO().DisplaySize;
    out->x = (dst.x / w * 0.5f + 0.5f) * sz.x;
    out->y = (0.5f - dst.y / w * 0.5f) * sz.y;
    return true;
}

// Draws the stamina display in the layout chosen in Enhancements > Sprint.
extern "C" void Sprint_DrawStaminaBar(void) {
    static float sFade = 0.0f;
    const bool preview = CVarGetInteger(CVAR_SPRINT_HUD_PREVIEW, 0) != 0;
    const int layout = std::clamp(CVarGetInteger(CVAR_SPRINT_LAYOUT, 1), 0, 4);
    const bool use = SprintEnabled() && CVarGetInteger(CVAR_SPRINT_STAMINA, 0) &&
                     CVarGetInteger(CVAR_SPRINT_BAR, 1) && layout != 4;
    if (!use || gPlayState == nullptr) {
        sFade = 0.0f;
        return;
    }
    const bool full = sStamina >= 0.999f && !sExhausted;
    const bool wanted = preview || !full || !CVarGetInteger(CVAR_SPRINT_HUD_HIDE, 1);
    sFade += ((wanted ? 1.0f : 0.0f) - sFade) * 0.15f;
    if (sFade < 0.02f) {
        return;
    }
    const float v = preview ? 0.65f : sStamina;
    const bool exhausted = !preview && sExhausted;
    const float alpha = sFade * std::clamp(CVarGetInteger(CVAR_SPRINT_HUD_ALPHA, 90), 20, 100) / 100.0f;
    const int style = std::clamp(CVarGetInteger(CVAR_SPRINT_STYLE, 0), 0, 1);
    const float scale = std::clamp(CVarGetInteger(CVAR_SPRINT_HUD_SIZE, 100), 50, 200) / 100.0f;
    const ImVec2 sz = ImGui::GetIO().DisplaySize;
    const float H = sz.y;
    const float ox = CVarGetInteger(CVAR_SPRINT_HUD_X, 0) / 100.0f * H;
    const float oy = CVarGetInteger(CVAR_SPRINT_HUD_Y, 0) / 100.0f * H;
    ImDrawList* dl = ImGui::GetForegroundDrawList();

    if (layout == 0) { // bar, top centre
        const float w = sz.x * 0.18f * scale, h = std::max(6.0f, H * 0.012f) * scale;
        DrawStaminaBarShape(dl, ImVec2((sz.x - w) * 0.5f + ox, H * 0.075f + oy), w, h, v, exhausted, style, alpha);
    } else if (layout == 1) { // bar, under the magic meter (same left edge as the meter, just below it)
        const float w = H * 0.21f * scale, h = H * 0.014f * scale;
        DrawStaminaBarShape(dl, ImVec2(H * 0.09f + ox, H * 0.225f + oy), w, h, v, exhausted, style, alpha);
    } else { // wheel next to Link
        Player* player = GET_PLAYER(gPlayState);
        Vec3f p = player->actor.world.pos;
        p.y += layout == 2 ? 35.0f : 85.0f;
        ImVec2 s;
        if (!ProjectToScreen(gPlayState, p, &s)) {
            return;
        }
        const float radius = H * 0.045f * scale;
        if (layout == 2) {
            s.x += H * 0.12f * scale + radius; // to the right of Link
        } else {
            s.y -= radius * 1.4f; // floats above his head
        }
        DrawStaminaWheel(dl, ImVec2(s.x + ox, s.y + oy), radius, v, exhausted, style, alpha);
    }
}

// Small diagram in the menu showing where the chosen layout puts the stamina display.
extern "C" void Sprint_DrawLayoutPreview(void) {
    const int layout = std::clamp(CVarGetInteger(CVAR_SPRINT_LAYOUT, 1), 0, 4);
    const int style = std::clamp(CVarGetInteger(CVAR_SPRINT_STYLE, 0), 0, 1);
    const float w = std::min(ImGui::GetContentRegionAvail().x, 320.0f), h = w * 0.5625f;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(30, 45, 35, 255), 4.0f);
    dl->AddRectFilled(ImVec2(p.x, p.y + h * 0.78f), ImVec2(p.x + w, p.y + h), IM_COL32(60, 85, 50, 255), 0.0f);
    for (int i = 0; i < 6; i++) { // hearts
        dl->AddCircleFilled(ImVec2(p.x + w * (0.06f + i * 0.03f), p.y + h * 0.07f), w * 0.011f, IM_COL32(220, 60, 60, 255));
    }
    dl->AddRectFilled(ImVec2(p.x + w * 0.05f, p.y + h * 0.13f), ImVec2(p.x + w * 0.30f, p.y + h * 0.17f),
                      IM_COL32(60, 190, 80, 255), 2.0f); // magic meter
    const ImVec2 link(p.x + w * 0.5f, p.y + h * 0.62f);
    dl->AddRectFilled(ImVec2(link.x - w * 0.03f, link.y - h * 0.12f), ImVec2(link.x + w * 0.03f, link.y + h * 0.16f),
                      IM_COL32(70, 160, 70, 255), 3.0f);
    dl->AddCircleFilled(ImVec2(link.x, link.y - h * 0.17f), w * 0.028f, IM_COL32(235, 200, 160, 255));
    const float v = 0.65f;
    if (layout == 0) {
        DrawStaminaBarShape(dl, ImVec2(p.x + w * 0.41f, p.y + h * 0.075f), w * 0.18f, h * 0.025f, v, false, style, 1.0f);
    } else if (layout == 1) {
        DrawStaminaBarShape(dl, ImVec2(p.x + w * 0.05f, p.y + h * 0.215f), w * 0.25f, h * 0.025f, v, false, style, 1.0f);
    } else if (layout == 2) {
        DrawStaminaWheel(dl, ImVec2(link.x + w * 0.14f, link.y - h * 0.02f), w * 0.05f, v, false, style, 1.0f);
    } else if (layout == 3) {
        DrawStaminaWheel(dl, ImVec2(link.x, link.y - h * 0.34f), w * 0.05f, v, false, style, 1.0f);
    } else {
        dl->AddText(ImVec2(p.x + w * 0.3f, p.y + h * 0.4f), IM_COL32(220, 220, 220, 255), "Stamina display hidden");
    }
}

extern "C" float Sprint_GetPose(Player* player) {
    if (sRamp <= 0.0f || gPlayState == nullptr || player != GET_PLAYER(gPlayState) ||
        !CVarGetInteger(CVAR_SPRINT_POSE, 1)) {
        return 0.0f;
    }
    return sRamp * sRamp * (3.0f - 2.0f * sRamp) * (std::clamp(CVarGetInteger(CVAR_SPRINT_POSE_STRENGTH, 100), 25, 150) / 100.0f);
}

// Tiredness 0..1 (out of stamina): used for the slumped, panting pose.
extern "C" float Sprint_GetTired(Player* player) {
    if (sTired <= 0.0f || gPlayState == nullptr || player != GET_PLAYER(gPlayState)) {
        return 0.0f;
    }
    return sTired * sTired * (3.0f - 2.0f * sTired);
}

// Speed multiplier while tired (1.0 normally); applied on top of the normal run speed.
extern "C" float Sprint_GetTiredFactor(Player* player) {
    const float t = Sprint_GetTired(player);
    if (t <= 0.0f) {
        return 1.0f;
    }
    return 1.0f - t * std::clamp(CVarGetInteger(CVAR_SPRINT_TIRED_SLOW, 30), 0, 60) / 100.0f;
}

extern "C" float Sprint_GetAnimFactor(Player* player) {
    if (sRamp <= 0.0f || player != GET_PLAYER(gPlayState)) {
        return 1.0f;
    }
    // Run playback already scales with velocity. Like Dawnlight, play the run cycle at only half the speed bonus
    // (130% movement -> 115% playback) so the stride does not look sped up; divide out the velocity scaling.
    float run = Sprint_GetRunFactor(player);
    return (1.0f + (run - 1.0f) * 0.5f) / run;
}

static void RegisterSprint() {
    ClearSprint();
    COND_HOOK(OnPlayerUpdate, SprintEnabled(), UpdateSprint);
    COND_HOOK(OnPlayDestroy, true, ClearSprint);
}

static RegisterShipInitFunc initFunc(RegisterSprint, { CVAR_SPRINT });
