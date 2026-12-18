// NoJPEG Tier 1: interior shell + living-sky door/window portals.
//
// 3D backdrop mods only model what the vanilla fixed camera could see, so
// the wall behind that camera is missing and free camera reveals the
// outdoor skybox through the hole. This enhancement closes the room with
// a shell box fitted to the scene collision bounds, replaces the indoor
// sky with a dark neutral backdrop, and draws a portal panel on the
// entrance side: a time-of-day sky (dawn/day/dusk/night with stars and
// sun/moon) over a silhouette of the scene outside. It is a backdrop,
// not seamless rendering; the neighbouring scene is not loaded.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/Enhancements/Graphics/NoJPEG.h"

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
#include "z64save.h"
extern SaveContext gSaveContext;
extern PlayState* gPlayState;
}

#define CVAR_PORTAL_NAME CVAR_ENHANCEMENT("NoJPEGPortal")
#define CVAR_PORTAL_BRIGHTNESS_NAME CVAR_ENHANCEMENT("NoJPEGPortalBrightness")
#define CVAR_PORTAL_SIZE_NAME CVAR_ENHANCEMENT("NoJPEGPortalSize")
#define CVAR_PORTAL_VALUE ((NoJPEG_MasterEnabled() && CVarGetInteger(CVAR_PORTAL_NAME, 1) != 0) ? 1 : 0)

extern "C" void FrameInterpolation_RecordOpenChild(const void* a, int b);
extern "C" void FrameInterpolation_RecordCloseChild(void);

namespace {

struct PortalScene {
    SceneID scene;
    const char* outside;
    uint8_t shellR, shellG, shellB;
    bool windowPanel;
};

// The 22 interior/shop NoJPEG scenes. Market/exterior scenes get door
// glow only (see DrawDoorGlow), no shell.
const PortalScene kPortalScenes[] = {
    { SCENE_KNOW_IT_ALL_BROS_HOUSE, "Kokiri Forest", 74, 58, 40, true },
    { SCENE_TWINS_HOUSE, "Kokiri Forest", 74, 58, 40, true },
    { SCENE_MIDOS_HOUSE, "Kokiri Forest", 70, 55, 38, true },
    { SCENE_SARIAS_HOUSE, "Kokiri Forest", 72, 58, 40, true },
    { SCENE_BACK_ALLEY_HOUSE, "Back Alley", 66, 54, 44, true },
    { SCENE_POTION_SHOP_GRANNY, "Kakariko Village", 68, 52, 46, false },
    { SCENE_SHOOTING_GALLERY, "Market", 62, 50, 42, false },
    { SCENE_LINKS_HOUSE, "Kokiri Forest", 78, 60, 40, true },
    { SCENE_DOG_LADY_HOUSE, "Back Alley", 66, 54, 44, true },
    { SCENE_STABLE, "Lon Lon Ranch", 76, 62, 44, true },
    { SCENE_IMPAS_HOUSE, "Kakariko Village", 70, 56, 44, true },
    { SCENE_KAKARIKO_CENTER_GUEST_HOUSE, "Kakariko Village", 72, 58, 46, true },
    { SCENE_CARPENTERS_TENT, "Gerudo Valley", 84, 66, 48, false },
    { SCENE_GRAVEKEEPERS_HUT, "Graveyard", 56, 50, 46, true },
    { SCENE_KOKIRI_SHOP, "Kokiri Forest", 74, 58, 40, false },
    { SCENE_GORON_SHOP, "Goron City", 80, 58, 44, false },
    { SCENE_ZORA_SHOP, "Zora's Domain", 52, 64, 72, false },
    { SCENE_POTION_SHOP_KAKARIKO, "Kakariko Village", 68, 52, 46, false },
    { SCENE_POTION_SHOP_MARKET, "Market", 68, 52, 46, false },
    { SCENE_BOMBCHU_SHOP, "Back Alley", 60, 50, 48, false },
    { SCENE_HAPPY_MASK_SHOP, "Market", 64, 52, 50, false },
    { SCENE_BAZAAR, "Market", 70, 56, 44, false },
};

const PortalScene* FindPortalScene(int16_t sceneNum) {
    for (const auto& s : kPortalScenes) {
        if (static_cast<int16_t>(s.scene) == sceneNum) {
            return &s;
        }
    }
    return nullptr;
}

struct Rgb {
    float r, g, b;
};

Rgb LerpRgb(Rgb a, Rgb b, float t) {
    return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
}

// dayTime 0x0000 = midnight, 0x8000 = noon, full cycle = 24h.
float DayFraction() {
    return gSaveContext.dayTime / 65536.0f;
}

Rgb SkyTopColor(float f) {
    // night, dawn, day, dusk, night
    const Rgb night{ 8, 12, 34 }, dawn{ 84, 96, 150 }, day{ 64, 140, 224 }, dusk{ 70, 62, 120 };
    if (f < 0.22f) return night;
    if (f < 0.30f) return LerpRgb(night, dawn, (f - 0.22f) / 0.08f);
    if (f < 0.38f) return LerpRgb(dawn, day, (f - 0.30f) / 0.08f);
    if (f < 0.68f) return day;
    if (f < 0.76f) return LerpRgb(day, dusk, (f - 0.68f) / 0.08f);
    if (f < 0.84f) return LerpRgb(dusk, night, (f - 0.76f) / 0.08f);
    return night;
}

Rgb SkyHorizonColor(float f) {
    const Rgb night{ 20, 26, 52 }, dawn{ 248, 166, 96 }, day{ 176, 216, 248 }, dusk{ 244, 120, 64 };
    if (f < 0.22f) return night;
    if (f < 0.30f) return LerpRgb(night, dawn, (f - 0.22f) / 0.08f);
    if (f < 0.38f) return LerpRgb(dawn, day, (f - 0.30f) / 0.08f);
    if (f < 0.68f) return day;
    if (f < 0.76f) return LerpRgb(day, dusk, (f - 0.68f) / 0.08f);
    if (f < 0.84f) return LerpRgb(dusk, night, (f - 0.76f) / 0.08f);
    return night;
}

bool IsNight(float f) {
    return f < 0.24f || f > 0.80f;
}

// Entrance anchor captured on the first frames of a scene: the player
// spawn faces into the room, so the door is behind the spawn point.
int16_t sAnchorScene = -1;
Vec3f sAnchorPos{};
float sAnchorYaw = 0.0f;
bool sAnchorValid = false;
int sSceneFrames = 0;

void CaptureAnchor(PlayState* play) {
    if (play->sceneNum == sAnchorScene && sAnchorValid) {
        return;
    }
    Player* player = (Player*)play->actorCtx.actorLists[ACTORCAT_PLAYER].head;
    if (player == nullptr) {
        return;
    }
    sAnchorScene = play->sceneNum;
    sAnchorPos = player->actor.world.pos;
    sAnchorYaw = player->actor.shape.rot.y * (3.14159265f / 32768.0f);
    sAnchorValid = true;
}

std::vector<Gfx> sDl;
std::vector<Vtx> sVtx;
float sBrightness = 1.0f;
float sPanelAlpha = 1.0f;
uint32_t sFrames = 0;

int16_t ClampS16(float v) {
    return static_cast<int16_t>(std::clamp(v, -32000.0f, 32000.0f));
}

Vtx MakeVtx(Vec3f p) {
    Vtx v{};
    v.v.ob[0] = ClampS16(p.x);
    v.v.ob[1] = ClampS16(p.y);
    v.v.ob[2] = ClampS16(p.z);
    v.v.cn[3] = 0xFF;
    return v;
}

void PushQuad(Vec3f a, Vec3f b, Vec3f c, Vec3f d, Rgb color, uint8_t alpha = 255) {
    sDl.push_back(gsDPSetPrimColor(0, 0, static_cast<uint8_t>(std::clamp(color.r * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.g * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.b * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(alpha * sPanelAlpha)));
    const Vec3f pts[4] = { a, b, c, d };
    for (const auto& p : pts) {
        sVtx.push_back(MakeVtx(p));
    }
    sDl.push_back(gsSPVertex(static_cast<uintptr_t>(sVtx.size() - 4), 4, 0));
    sDl.push_back(gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0));
}

void PushTriangle(Vec3f a, Vec3f b, Vec3f c, Rgb color) {
    sDl.push_back(gsDPSetPrimColor(0, 0, static_cast<uint8_t>(std::clamp(color.r * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.g * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.b * sBrightness, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(255 * sPanelAlpha)));
    const Vec3f pts[3] = { a, b, c };
    for (const auto& p : pts) {
        sVtx.push_back(MakeVtx(p));
    }
    sDl.push_back(gsSPVertex(static_cast<uintptr_t>(sVtx.size() - 3), 3, 0));
    sDl.push_back(gsSP1Triangle(0, 1, 2, 0));
}

// A vertical panel: center, facing yaw (direction the viewer looks
// toward it), width/height. Local u = right, v = up.
struct Panel {
    Vec3f center;
    float yaw;
    float width;
    float height;
    Vec3f Point(float u, float v, float depth = 0.0f) const {
        float fx = sinf(yaw), fz = cosf(yaw);
        float rx = cosf(yaw), rz = -sinf(yaw);
        return { center.x + rx * u + fx * depth, center.y + v, center.z + rz * u + fz * depth };
    }
    void Quad(float u0, float u1, float v0, float v1, Rgb color, float depth = 0.0f, uint8_t alpha = 255) const {
        PushQuad(Point(u0, v0, depth), Point(u1, v0, depth), Point(u1, v1, depth), Point(u0, v1, depth), color, alpha);
    }
    void Tri(float u0, float v0, float u1, float v1, float u2, float v2, Rgb color, float depth = 0.0f) const {
        PushTriangle(Point(u0, v0, depth), Point(u1, v1, depth), Point(u2, v2, depth), color);
    }
};

void DrawPortalPanel(const Panel& p, const PortalScene& scene, float f, float parallax) {
    const float hw = p.width / 2.0f, hh = p.height / 2.0f;
    const bool night = IsNight(f);
    const bool kokiri = std::strstr(scene.outside, "Kokiri") != nullptr;
    // Soft drop shadow + wooden frame read as a real opening.
    p.Quad(-hw - 6, hw + 6, -hh - 6, hh + 6, { 18, 12, 8 }, 0.6f, 150);
    // Sky occupies the top 60%; horizon sits at 40% from the bottom.
    const float horizonV = -hh + p.height * 0.40f;
    const int bands = 8;
    Rgb top = SkyTopColor(f), horizon = SkyHorizonColor(f);
    for (int i = 0; i < bands; i++) {
        float t0 = static_cast<float>(i) / bands;
        float t1 = static_cast<float>(i + 1) / bands;
        float v0 = horizonV + (hh - horizonV) * t0;
        float v1 = horizonV + (hh - horizonV) * t1;
        p.Quad(-hw, hw, v0, v1, LerpRgb(horizon, top, (t0 + t1) / 2.0f), 3.0f);
    }
    // Ground base below the horizon.
    float shade = night ? 0.32f : (f > 0.68f && f < 0.84f ? 0.72f : 1.0f);
    Rgb groundFar{ 118 * shade, 152 * shade, 104 * shade };
    Rgb groundMid{ 86 * shade, 124 * shade, 78 * shade };
    Rgb groundNear{ 58 * shade, 92 * shade, 56 * shade };
    if (f > 0.68f && f < 0.84f) { // dusk warms the greens
        groundFar = LerpRgb(groundFar, { 150, 120, 72 }, 0.35f);
        groundMid = LerpRgb(groundMid, { 120, 96, 58 }, 0.35f);
        groundNear = LerpRgb(groundNear, { 88, 72, 46 }, 0.35f);
    }
    p.Quad(-hw, hw, -hh, horizonV, groundFar, 2.8f);
    if (night) {
        for (int i = 0; i < 18; i++) {
            float u = std::clamp(-hw + p.width * ((i * 37 % 97) / 97.0f) + parallax * 0.3f, -hw + 1.0f, hw - 2.0f);
            float v = horizonV + (hh - horizonV) * (0.25f + 0.7f * ((i * 53 % 89) / 89.0f));
            float tw = 0.7f + 0.3f * sinf(sFrames * 0.08f + i * 1.7f);
            p.Quad(u, u + 1.0f, v, v + 1.0f, { 235 * tw, 240 * tw, 255 * tw }, 2.6f, 220);
        }
        float mx = std::clamp(hw * 0.42f + parallax * 0.4f, -hw + 8.0f, hw - 8.0f), my = hh * 0.52f;
        p.Quad(mx - 5, mx + 5, my - 5, my + 5, { 238, 240, 226 }, 2.6f);
        p.Quad(mx - 7, mx + 7, my - 3, my + 3, { 238, 240, 226 }, 2.6f);
        p.Quad(mx - 3, mx + 3, my - 7, my + 7, { 238, 240, 226 }, 2.6f);
    } else {
        float dayT = std::clamp((f - 0.25f) / 0.55f, 0.0f, 1.0f);
        float u = std::clamp(-hw * 0.75f + p.width * 0.75f * dayT + parallax * 0.4f, -hw + 8.0f, hw - 8.0f);
        float v = horizonV + (hh - horizonV) * (0.25f + 0.6f * sinf(dayT * 3.14159265f));
        p.Quad(u - 5, u + 5, v - 5, v + 5, { 255, 240, 180 }, 2.6f);
        p.Quad(u - 7, u + 7, v - 3, v + 3, { 255, 240, 180 }, 2.6f);
        p.Quad(u - 3, u + 3, v - 7, v + 7, { 255, 240, 180 }, 2.6f);
        // Thin drifting clouds.
        for (int i = 0; i < 4; i++) {
            float drift = fmodf(sFrames * 0.015f + i * 37.0f, p.width - 16.0f);
            float cu = std::clamp(-hw + 8.0f + drift + parallax * 0.6f, -hw + 13.0f, hw - 13.0f);
            float cv = horizonV + (hh - horizonV) * (0.55f + 0.11f * i);
            Rgb cloud = LerpRgb({ 255, 255, 255 }, horizon, 0.35f);
            p.Quad(cu - 12, cu + 12, cv - 2.5f, cv + 2.5f, cloud, 2.5f, 170);
            p.Quad(cu - 7, cu + 7, cv + 2.0f, cv + 5.0f, cloud, 2.5f, 170);
        }
    }
    // Three silhouette layers, pale far to dark near, parallax-scaled.
    float pf = parallax * 0.5f, pm = parallax * 0.9f, pn = parallax * 1.4f;
    p.Tri(-hw + pf, horizonV, -hw * 0.25f + pf, horizonV + p.height * 0.13f, hw * 0.45f + pf, horizonV, groundFar, 2.4f);
    p.Tri(hw * 0.05f + pf, horizonV, hw * 0.7f + pf, horizonV + p.height * 0.10f, hw + pf, horizonV, groundFar, 2.4f);
    p.Quad(-hw, hw, -hh, -hh + p.height * 0.30f, groundMid, 2.2f);
    for (int i = 0; i < 5; i++) {
        float tu = -hw * 0.85f + i * hw * 0.42f + pm;
        float th = p.height * (0.16f + 0.03f * ((i * 29) % 3));
        p.Tri(tu - hw * 0.13f, -hh + p.height * 0.28f, tu, -hh + p.height * 0.28f + th, tu + hw * 0.13f,
              -hh + p.height * 0.28f, groundMid, 2.1f);
    }
    p.Quad(-hw, hw, -hh, -hh + p.height * 0.16f, groundNear, 1.9f);
    Rgb roof{ 110 * shade, 76 * shade, 52 * shade };
    Rgb hut{ 132 * shade, 106 * shade, 78 * shade };
    p.Quad(-hw * 0.80f + pn, -hw * 0.52f + pn, -hh + p.height * 0.14f, -hh + p.height * 0.30f, hut, 1.8f);
    p.Tri(-hw * 0.86f + pn, -hh + p.height * 0.30f, -hw * 0.66f + pn, -hh + p.height * 0.42f, -hw * 0.46f + pn,
          -hh + p.height * 0.30f, roof, 1.8f);
    p.Quad(hw * 0.55f + pn, hw * 0.82f + pn, -hh + p.height * 0.14f, -hh + p.height * 0.27f, hut, 1.8f);
    p.Tri(hw * 0.49f + pn, -hh + p.height * 0.27f, hw * 0.68f + pn, -hh + p.height * 0.38f, hw * 0.88f + pn,
          -hh + p.height * 0.27f, roof, 1.8f);
    if (night && kokiri) {
        for (int i = 0; i < 8; i++) {
            float fu = std::clamp(-hw * 0.8f + p.width * 0.8f * ((i * 41 % 83) / 83.0f) + pn +
                                      3.0f * sinf(sFrames * 0.05f + i * 2.3f),
                                  -hw + 2.0f, hw - 2.0f);
            float fv = -hh + p.height * (0.18f + 0.2f * ((i * 31 % 67) / 67.0f)) +
                       2.0f * cosf(sFrames * 0.07f + i * 1.9f);
            float glow = 0.6f + 0.4f * sinf(sFrames * 0.12f + i * 2.7f);
            p.Quad(fu - 1.2f, fu + 1.2f, fv - 1.2f, fv + 1.2f, { 220 * glow, 255 * glow, 150 * glow }, 1.6f, 230);
        }
    }
    // Frame border + cross bars, closest to the viewer.
    Rgb frame{ 64, 46, 30 };
    Rgb frameDark{ 44, 32, 22 };
    const float bw = 4.5f;
    p.Quad(-hw - bw, hw + bw, hh, hh + bw, frame, 0.0f);
    p.Quad(-hw - bw, hw + bw, -hh - bw, -hh, frameDark, 0.0f);
    p.Quad(-hw - bw, -hw, -hh, hh, frame, 0.0f);
    p.Quad(hw, hw + bw, -hh, hh, frameDark, 0.0f);
    p.Quad(-1.6f, 1.6f, -hh, hh, frame, 0.0f);
    p.Quad(-hw, hw, -1.6f, 1.6f, frameDark, 0.0f);
}

void DrawShell(PlayState* play, const PortalScene& scene) {
    Vec3f mn = play->colCtx.minBounds;
    Vec3f mx = play->colCtx.maxBounds;
    if (mx.x - mn.x < 40.0f || mx.z - mn.z < 40.0f) {
        return;
    }
    const float pad = 70.0f;
    mn.x -= pad;
    mn.z -= pad;
    mx.x += pad;
    mx.z += pad;
    float floorY = mn.y - 10.0f;
    float ceilY = std::max(mx.y + 60.0f, floorY + 260.0f);
    Rgb wall{ static_cast<float>(scene.shellR), static_cast<float>(scene.shellG), static_cast<float>(scene.shellB) };
    Rgb wallDark = LerpRgb(wall, { 0, 0, 0 }, 0.45f);
    // Four walls + ceiling, no culling so they read from inside. Real
    // room geometry is closer to the camera and occludes them. Walls
    // are drawn as horizontal plank bands with alternating warm shades
    // so the shell blends with the wooden room instead of reading as a
    // flat brown slab.
    auto plankWall = [&](Vec3f a, Vec3f b, Rgb base) {
        const int bands = 9;
        for (int i = 0; i < bands; i++) {
            float y0 = floorY + (ceilY - floorY) * i / bands;
            float y1 = floorY + (ceilY - floorY) * (i + 1) / bands;
            float shade = (i % 2 == 0) ? 1.0f : 0.78f;
            // Slight vertical gradient: darker near the floor.
            shade *= 0.72f + 0.28f * (static_cast<float>(i) / bands);
            Rgb c{ base.r * shade, base.g * shade, base.b * shade };
            PushQuad({ a.x, y0, a.z }, { b.x, y0, b.z }, { b.x, y1, b.z }, { a.x, y1, a.z }, c);
        }
        // Vertical plank seams + grain strips: procedural wood texture.
        Rgb seam = LerpRgb(base, { 0, 0, 0 }, 0.55f);
        for (int i = 1; i < 7; i++) {
            float t = static_cast<float>(i) / 7.0f;
            float x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
            float dx = std::clamp((b.x - a.x) * 0.004f, -1.5f, 1.5f), dz = std::clamp((b.z - a.z) * 0.004f, -1.5f, 1.5f);
            PushQuad({ x - dx, floorY, z - dz }, { x + dx, floorY, z + dz }, { x + dx, ceilY, z + dz },
                     { x - dx, ceilY, z - dz }, seam);
        }
    };
    plankWall({ mn.x, 0, mn.z }, { mx.x, 0, mn.z }, wallDark);
    plankWall({ mx.x, 0, mx.z }, { mn.x, 0, mx.z }, wallDark);
    plankWall({ mn.x, 0, mx.z }, { mn.x, 0, mn.z }, wall);
    plankWall({ mx.x, 0, mn.z }, { mx.x, 0, mx.z }, wall);
    PushQuad({ mn.x, ceilY, mn.z }, { mx.x, ceilY, mn.z }, { mx.x, ceilY, mx.z }, { mn.x, ceilY, mx.z }, wallDark);
}

// Warm light spilling from door actors seen from outside (Market,
// Kokiri Forest, Kakariko): the doorway reads as a lit interior
// instead of a black hole. Brighter at night.
void DrawDoorGlow(PlayState* play, float f) {
    float nightBoost = IsNight(f) ? 1.0f : 0.45f;
    Rgb glow{ 255 * nightBoost, 196 * nightBoost, 120 * nightBoost };
    for (int cat = 0; cat < ACTORCAT_MAX; cat++) {
        for (Actor* actor = play->actorCtx.actorLists[cat].head; actor != nullptr; actor = actor->next) {
            if (actor->id != ACTOR_EN_DOOR) {
                continue;
            }
            float yaw = actor->shape.rot.y * (3.14159265f / 32768.0f);
            Panel p{ { actor->world.pos.x, actor->world.pos.y + 55.0f, actor->world.pos.z }, yaw, 62.0f, 110.0f };
            p.Quad(-31, 31, -55, 55, glow, -4.0f);
            p.Quad(-31, 31, -55, -18, LerpRgb(glow, { 120, 70, 30 }, 0.5f), -3.5f);
        }
    }
}

bool PortalActive(PlayState* play) {
    return CVAR_PORTAL_VALUE != 0 && !NoJPEG_SceneExcluded(play->sceneNum);
}

} // namespace

bool TransitionRunning(PlayState* play) {
    // Never draw shell/panel while a scene transition or fade runs, and
    // give the new scene a few frames to settle: v4 drew with the old
    // scene's anchor/bounds during the fade, flashing huge polygons.
    return play->transitionMode != TRANS_MODE_OFF || play->transitionTrigger != TRANS_TRIGGER_OFF;
}

void PushRenderMode(bool depthTest) {
    uint32_t mode = (depthTest ? (Z_CMP | Z_UPD) : 0) | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA |
                    GBL_c1(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA);
    uint32_t mode2 = (depthTest ? (Z_CMP | Z_UPD) : 0) | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA |
                     GBL_c2(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA);
    sDl.push_back(gsDPSetRenderMode(mode, mode2));
}

void DrawPortal(PlayState* play) {
    if (!PortalActive(play) || TransitionRunning(play)) {
        return;
    }
    // Capture the entrance anchor on the very first frame, before the
    // player can move or turn: capturing after the settle delay put
    // the panel wherever Link happened to be standing by then.
    if (FindPortalScene(play->sceneNum) != nullptr) {
        CaptureAnchor(play);
    }
    sSceneFrames++;
    if (sSceneFrames < 12) {
        return;
    }
    // Opening cutscene in Link's house keeps vanilla framing.
    if (play->sceneNum == SCENE_LINKS_HOUSE && gSaveContext.cutsceneIndex == 0xFFF1) {
        return;
    }
    const PortalScene* scene = FindPortalScene(play->sceneNum);
    float f = DayFraction();
    sBrightness = std::clamp(CVarGetFloat(CVAR_PORTAL_BRIGHTNESS_NAME, 1.0f), 0.5f, 1.5f);
    sPanelAlpha = 1.0f;
    sFrames = play->gameplayFrames;

    sDl.clear();
    sVtx.clear();
    sDl.reserve(1024);
    sVtx.reserve(2048);
    sDl.push_back(gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF));
    sDl.push_back(gsDPSetCycleType(G_CYC_1CYCLE));
    sDl.push_back(
        gsDPSetRenderMode(Z_CMP | Z_UPD | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA | GBL_c1(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA),
                          Z_CMP | Z_UPD | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA | GBL_c2(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA)));
    sDl.push_back(gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE));
    sDl.push_back(gsSPLoadGeometryMode(G_ZBUFFER));
    sDl.push_back(gsDPSetEnvColor(0xFF, 0xFF, 0xFF, 0xFF));
    sDl.push_back(gsSPMatrix(&gMtxClear, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH));

    if (scene != nullptr) {
        DrawShell(play, *scene);
        // Panels are drawn without depth testing, so suppress them
        // while dialogue, aiming, first person, pause or a cutscene
        // owns the camera; the shell stays so the room never holes.
        const bool panelsSuppressed = play->pauseCtx.state != 0 || play->msgCtx.msgMode != MSGMODE_NONE ||
                                      play->csCtx.state != CS_STATE_IDLE ||
                                      play->mainCamera.mode == CAM_MODE_TALK ||
                                      play->mainCamera.mode == CAM_MODE_FIRST_PERSON ||
                                      play->mainCamera.mode == CAM_MODE_AIM_ADULT ||
                                      play->mainCamera.mode == CAM_MODE_AIM_CHILD ||
                                      play->mainCamera.mode == CAM_MODE_Z_AIM;
        if (sAnchorValid && !panelsSuppressed) {
            // Door portal just inside the entrance, facing into the
            // room. v6 placed it 58 units behind the spawn, inside
            // the door wall/curtain geometry, where depth testing
            // hid it completely (black doorway in the v6 test video).
            // The panel is a backdrop picture of the outside, so it
            // is drawn without depth testing against the room: it
            // must read as the view through the opening, not as
            // geometry competing with the wall around it.
            float fx = sinf(sAnchorYaw), fz = cosf(sAnchorYaw);
            float sizeScale = std::clamp(CVarGetFloat(CVAR_PORTAL_SIZE_NAME, 1.0f), 0.6f, 1.4f) * (scene->windowPanel ? 1.0f : 0.88f);
            // Interior light spill on the floor from the doorway,
            // following the time of day (bright day, warm night).
            {
                Rgb spill = IsNight(f) ? Rgb{ 120, 84, 44 } : LerpRgb(SkyHorizonColor(f), { 255, 240, 200 }, 0.4f);
                Vec3f base{ sAnchorPos.x - fx * 30.0f, sAnchorPos.y + 2.0f, sAnchorPos.z - fz * 30.0f };
                float rx0 = cosf(sAnchorYaw), rz0 = -sinf(sAnchorYaw);
                PushQuad({ base.x - rx0 * 34, base.y, base.z - rz0 * 34 },
                         { base.x + rx0 * 34, base.y, base.z + rz0 * 34 },
                         { base.x + rx0 * 52 + fx * 90, base.y, base.z + rz0 * 52 + fz * 90 },
                         { base.x - rx0 * 52 + fx * 90, base.y, base.z - rz0 * 52 + fz * 90 }, spill, 90);
            }
            PushRenderMode(false);
            // Door panel sized like the opening itself (~60% of the
            // oversized v7 panel), seated against the entrance wall.
            Panel door{ { sAnchorPos.x - fx * 36.0f, sAnchorPos.y + 56.0f * sizeScale,
                          sAnchorPos.z - fz * 36.0f },
                        sAnchorYaw + 3.14159265f, 74.0f * sizeScale, 112.0f * sizeScale };
            auto panelFadeParallax = [&](const Panel& panel, float& fade, float& parallax) {
                float dx = play->view.eye.x - panel.center.x;
                float dz = play->view.eye.z - panel.center.z;
                float dist = sqrtf(dx * dx + dz * dz);
                fade = std::clamp((dist - 35.0f) / 60.0f, 0.18f, 1.0f);
                float rx1 = cosf(panel.yaw), rz1 = -sinf(panel.yaw);
                float maxParallax = std::min(7.0f, panel.width * 0.06f);
                parallax = std::clamp(-(dx * rx1 + dz * rz1) * 0.045f, -maxParallax, maxParallax);
            };
            float fade = 1.0f, parallax = 0.0f;
            panelFadeParallax(door, fade, parallax);
            sPanelAlpha = fade;
            DrawPortalPanel(door, *scene, f, parallax);
            if (scene->windowPanel) {
                float rx = cosf(sAnchorYaw), rz = -sinf(sAnchorYaw);
                Panel window{ { sAnchorPos.x - rx * 118.0f + fx * 60.0f, sAnchorPos.y + 62.0f + 30.0f * sizeScale,
                                sAnchorPos.z - rz * 118.0f + fz * 60.0f },
                              sAnchorYaw + 3.14159265f / 2.0f, 52.0f * sizeScale, 60.0f * sizeScale };
                panelFadeParallax(window, fade, parallax);
                sPanelAlpha = fade;
                DrawPortalPanel(window, *scene, f, parallax);
            }
            sPanelAlpha = 1.0f;
            PushRenderMode(true);
        }
    } else {
        DrawDoorGlow(play, f);
    }

    if (sVtx.empty()) {
        return;
    }
    sDl.push_back(gsSPEndDisplayList());
    // Copy into per-frame graphics memory. The static vectors are
    // cleared next frame, and frame interpolation replays recorded
    // display lists, so handing it pointers into reusable vectors
    // corrupted later frames (the blue full-screen glitch).
    Gfx* dl = static_cast<Gfx*>(Graph_Alloc(play->state.gfxCtx, sDl.size() * sizeof(Gfx)));
    Vtx* vtx = static_cast<Vtx*>(Graph_Alloc(play->state.gfxCtx, sVtx.size() * sizeof(Vtx)));
    if (dl == nullptr || vtx == nullptr) {
        return;
    }
    memcpy(vtx, sVtx.data(), sVtx.size() * sizeof(Vtx));
    memcpy(dl, sDl.data(), sDl.size() * sizeof(Gfx));
    // Vertex commands were recorded with vector addresses; rebase them.
    for (size_t i = 0; i < sDl.size(); i++) {
        if ((dl[i].words.w0 >> 24) == G_VTX) {
            dl[i].words.w1 = reinterpret_cast<uintptr_t>(vtx + dl[i].words.w1);
        }
    }
    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, dl);
    CLOSE_DISPS(play->state.gfxCtx);
}

void RegisterNoJPEGPortal() {
    const bool enabled = CVAR_PORTAL_VALUE != 0;
    COND_HOOK(OnPlayDrawBegin, enabled, []() {
        PlayState* play = gPlayState;
        if (!PortalActive(play) || TransitionRunning(play) || FindPortalScene(play->sceneNum) == nullptr) {
            return;
        }
        if (play->sceneNum == SCENE_LINKS_HOUSE && gSaveContext.cutsceneIndex == 0xFFF1) {
            return;
        }
        // Interior: no outdoor sky, no sun/moon disc. The portal panel
        // is the only view outside.
        play->envCtx.skyboxDisabled = true;
        play->envCtx.sunMoonDisabled = true;
    });
    COND_HOOK(OnPlayDrawAfterSkyboxFilters, enabled, []() {
        PlayState* play = gPlayState;
        if (!PortalActive(play) || TransitionRunning(play) || sSceneFrames < 12 ||
            FindPortalScene(play->sceneNum) == nullptr) {
            return;
        }
        if (play->sceneNum == SCENE_LINKS_HOUSE && gSaveContext.cutsceneIndex == 0xFFF1) {
            return;
        }
        // Dark neutral interior backdrop behind the room geometry.
        Environment_FillScreen(play->state.gfxCtx, 16, 14, 18, 255, FILL_SCREEN_OPA);
    });
    COND_HOOK(OnPlayDrawEnd, enabled, []() { DrawPortal(gPlayState); });
    COND_HOOK(OnSceneInit, enabled, [](int16_t sceneNum) {
        sSceneFrames = 0;
        (void)sceneNum;
        sAnchorValid = false;
    });
}

static RegisterShipInitFunc initFunc(RegisterNoJPEGPortal,
                                     { CVAR_PORTAL_NAME, CVAR_NOJPEG_NAME, CVAR_NOJPEG_EXCLUDED_NAME });
