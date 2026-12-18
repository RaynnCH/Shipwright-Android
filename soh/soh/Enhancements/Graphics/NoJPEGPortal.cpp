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
    sDl.push_back(gsDPSetPrimColor(0, 0, static_cast<uint8_t>(std::clamp(color.r, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.g, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.b, 0.0f, 255.0f)), alpha));
    const Vec3f pts[4] = { a, b, c, d };
    for (const auto& p : pts) {
        sVtx.push_back(MakeVtx(p));
    }
    sDl.push_back(gsSPVertex((uintptr_t)&sVtx[sVtx.size() - 4], 4, 0));
    sDl.push_back(gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0));
}

void PushTriangle(Vec3f a, Vec3f b, Vec3f c, Rgb color) {
    sDl.push_back(gsDPSetPrimColor(0, 0, static_cast<uint8_t>(std::clamp(color.r, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.g, 0.0f, 255.0f)),
                                   static_cast<uint8_t>(std::clamp(color.b, 0.0f, 255.0f)), 255));
    const Vec3f pts[3] = { a, b, c };
    for (const auto& p : pts) {
        sVtx.push_back(MakeVtx(p));
    }
    sDl.push_back(gsSPVertex((uintptr_t)&sVtx[sVtx.size() - 3], 3, 0));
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

void DrawPortalPanel(const Panel& p, const PortalScene& scene, float f) {
    const float hw = p.width / 2.0f, hh = p.height / 2.0f;
    // Depth grows away from the viewer: sky at the back, silhouette in
    // front of it, frame border strips closest. (v4 drew a solid frame
    // quad in front of the sky, which hid the whole view.)
    Rgb frame{ 52, 38, 26 };
    // Sky gradient bands, horizon at the bottom
    const int bands = 8;
    Rgb top = SkyTopColor(f), horizon = SkyHorizonColor(f);
    for (int i = 0; i < bands; i++) {
        float t0 = static_cast<float>(i) / bands;
        float t1 = static_cast<float>(i + 1) / bands;
        float v0 = -hh + p.height * t0;
        float v1 = -hh + p.height * t1;
        p.Quad(-hw, hw, v0, v1, LerpRgb(horizon, top, (t0 + t1) / 2.0f), 3.0f);
    }
    if (IsNight(f)) {
        // Deterministic stars
        for (int i = 0; i < 26; i++) {
            float u = -hw + p.width * ((i * 37 % 97) / 97.0f);
            float v = hh * 0.15f + hh * 0.8f * ((i * 53 % 89) / 89.0f);
            p.Quad(u, u + 1.4f, v, v + 1.4f, { 235, 240, 255 }, 2.6f);
        }
        // Moon
        p.Quad(hw * 0.45f, hw * 0.45f + 11, hh * 0.45f, hh * 0.45f + 11, { 238, 240, 226 }, 2.6f);
    } else {
        // Sun travels across the panel through the day
        float dayT = std::clamp((f - 0.25f) / 0.55f, 0.0f, 1.0f);
        float u = -hw * 0.8f + p.width * 0.8f * dayT;
        float v = hh * 0.1f + hh * 0.65f * sinf(dayT * 3.14159265f);
        p.Quad(u - 7, u + 7, v - 7, v + 7, { 255, 238, 170 }, 2.6f);
    }
    // Silhouette of the outside: hills, trees, rooftops. Darker at night.
    float shade = IsNight(f) ? 0.35f : 1.0f;
    Rgb hill{ 52 * shade, 92 * shade, 52 * shade };
    Rgb dark{ 34 * shade, 62 * shade, 38 * shade };
    Rgb roof{ 96 * shade, 62 * shade, 44 * shade };
    float ground = -hh + p.height * 0.30f;
    p.Quad(-hw, hw, -hh, ground, hill, 2.2f);
    p.Tri(-hw, ground, -hw * 0.1f, ground + p.height * 0.22f, hw * 0.5f, ground, dark, 2.2f);
    p.Tri(hw * 0.1f, ground, hw * 0.75f, ground + p.height * 0.16f, hw, ground, dark, 2.2f);
    // Tree / rooftop blocks
    p.Quad(-hw * 0.82f, -hw * 0.62f, ground, ground + p.height * 0.20f, dark, 2.0f);
    p.Tri(-hw * 0.88f, ground + p.height * 0.20f, -hw * 0.72f, ground + p.height * 0.34f, -hw * 0.56f,
          ground + p.height * 0.20f, roof, 2.0f);
    p.Quad(hw * 0.55f, hw * 0.78f, ground, ground + p.height * 0.16f, { 120 * shade, 96 * shade, 70 * shade }, 2.0f);
    p.Tri(hw * 0.50f, ground + p.height * 0.16f, hw * 0.66f, ground + p.height * 0.28f, hw * 0.84f,
          ground + p.height * 0.16f, roof, 2.0f);
    // Frame border strips, closest to the viewer.
    const float bw = 7.0f;
    p.Quad(-hw - bw, hw + bw, hh, hh + bw, frame, 0.0f);
    p.Quad(-hw - bw, hw + bw, -hh - bw, -hh, frame, 0.0f);
    p.Quad(-hw - bw, -hw, -hh, hh, frame, 0.0f);
    p.Quad(hw, hw + bw, -hh, hh, frame, 0.0f);
    // Window cross bars read as a real opening from a distance.
    p.Quad(-2.0f, 2.0f, -hh, hh, frame, 0.0f);
    (void)scene;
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
                    GBL_c1(G_BL_CLR_IN, G_BL_0, G_BL_CLR_IN, G_BL_1);
    uint32_t mode2 = (depthTest ? (Z_CMP | Z_UPD) : 0) | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA |
                     GBL_c2(G_BL_CLR_IN, G_BL_0, G_BL_CLR_IN, G_BL_1);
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

    sDl.clear();
    sVtx.clear();
    sDl.reserve(256);
    sVtx.reserve(512);
    sDl.push_back(gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF));
    sDl.push_back(gsDPSetCycleType(G_CYC_1CYCLE));
    sDl.push_back(
        gsDPSetRenderMode(Z_CMP | Z_UPD | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA | GBL_c1(G_BL_CLR_IN, G_BL_0, G_BL_CLR_IN, G_BL_1),
                          Z_CMP | Z_UPD | CVG_DST_CLAMP | FORCE_BL | ZMODE_OPA | GBL_c2(G_BL_CLR_IN, G_BL_0, G_BL_CLR_IN, G_BL_1)));
    sDl.push_back(gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE));
    sDl.push_back(gsSPLoadGeometryMode(G_ZBUFFER));
    sDl.push_back(gsDPSetEnvColor(0xFF, 0xFF, 0xFF, 0xFF));
    sDl.push_back(gsSPMatrix(&gMtxClear, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH));

    if (scene != nullptr) {
        DrawShell(play, *scene);
        if (sAnchorValid) {
            // Door portal just inside the entrance, facing into the
            // room. v6 placed it 58 units behind the spawn, inside
            // the door wall/curtain geometry, where depth testing
            // hid it completely (black doorway in the v6 test video).
            // The panel is a backdrop picture of the outside, so it
            // is drawn without depth testing against the room: it
            // must read as the view through the opening, not as
            // geometry competing with the wall around it.
            float fx = sinf(sAnchorYaw), fz = cosf(sAnchorYaw);
            PushRenderMode(false);
            Panel door{ { sAnchorPos.x - fx * 24.0f, sAnchorPos.y + 90.0f, sAnchorPos.z - fz * 24.0f },
                        sAnchorYaw + 3.14159265f, 124.0f, 184.0f };
            DrawPortalPanel(door, *scene, f);
            if (scene->windowPanel) {
                // Window on the left wall relative to the entrance.
                float rx = cosf(sAnchorYaw), rz = -sinf(sAnchorYaw);
                Panel window{ { sAnchorPos.x - rx * 118.0f + fx * 60.0f, sAnchorPos.y + 108.0f,
                                sAnchorPos.z - rz * 118.0f + fz * 60.0f },
                              sAnchorYaw + 3.14159265f / 2.0f, 84.0f, 96.0f };
                DrawPortalPanel(window, *scene, f);
            }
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
    const intptr_t delta = reinterpret_cast<intptr_t>(vtx) - reinterpret_cast<intptr_t>(sVtx.data());
    for (size_t i = 0; i < sDl.size(); i++) {
        if ((dl[i].words.w0 >> 24) == G_VTX) {
            dl[i].words.w1 = static_cast<uint32_t>(dl[i].words.w1 + delta);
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
        if (sceneNum != sAnchorScene) {
            sAnchorValid = false;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterNoJPEGPortal,
                                     { CVAR_PORTAL_NAME, CVAR_NOJPEG_NAME, CVAR_NOJPEG_EXCLUDED_NAME });
