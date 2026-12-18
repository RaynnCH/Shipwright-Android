#pragma once
// NoJPEG mode helpers: one master toggle over the legacy 3DSceneRender +
// DisableFixedCamera enhancements, with a per-scene exclusion list so a
// single broken 3D backdrop can fall back to the vanilla 2D background and
// fixed camera without turning the whole mode off.
//
// Exclusions live in the "Enhancements.NoJPEGExcludedScenes" CVar as a
// comma-separated list of scene names (see table below, e.g. "BAZAAR") or
// numeric scene ids. The default is empty, meaning no scene is excluded.
// Matching is case-insensitive and ignores spaces. Changes apply on scene
// change.
#include <cctype>
#include <cstdlib>
#include <string>

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/cvar_prefixes.h"

extern "C" {
#include "z64scene.h"
}

#define CVAR_NOJPEG_NAME CVAR_ENHANCEMENT("NoJPEG")
#define CVAR_NOJPEG_EXCLUDED_NAME CVAR_ENHANCEMENT("NoJPEGExcludedScenes")
#define CVAR_NOJPEG_PRESET_NAME CVAR_ENHANCEMENT("NoJPEGPreset")
#define CVAR_NOJPEG_CAMERA_BOUNDS_NAME CVAR_ENHANCEMENT("NoJPEGCameraBounds")
#define CVAR_NOJPEG_EXCLUDED_EXAMPLE_MIGRATED_NAME CVAR_ENHANCEMENT("NoJPEGExcludedExampleMigrated")

inline std::string NoJPEG_NormalizeExcludedScenes(const char* raw) {
    std::string normalized;
    if (raw == nullptr) {
        return normalized;
    }
    for (char c : std::string(raw)) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            normalized += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
    }
    return normalized;
}

// Earlier builds showed this exact pair as the input example, and it could
// end up saved as a real exclusion, which kept Link's House on the black
// pre-rendered skybox. Clear that one untouched value once; afterwards the
// same text can still be entered deliberately.
inline bool NoJPEG_MigrateExampleExclusion() {
    if (CVarGetInteger(CVAR_NOJPEG_EXCLUDED_EXAMPLE_MIGRATED_NAME, 0) != 0) {
        return false;
    }
    CVarSetInteger(CVAR_NOJPEG_EXCLUDED_EXAMPLE_MIGRATED_NAME, 1);
    if (NoJPEG_NormalizeExcludedScenes(CVarGetString(CVAR_NOJPEG_EXCLUDED_NAME, "")) != "LINKS_HOUSE,BAZAAR") {
        return false;
    }
    CVarSetString(CVAR_NOJPEG_EXCLUDED_NAME, "");
    return true;
}

inline bool NoJPEG_ExcludedScenesEmpty() {
    return NoJPEG_NormalizeExcludedScenes(CVarGetString(CVAR_NOJPEG_EXCLUDED_NAME, "")).empty();
}

// Camera bounds strength: 0 = Lembut (loose), 1 = Normal (default,
// shops 105 / small houses 125 / large interiors 150), 2 = Ketat (tight).
inline float NoJPEG_CameraBoundsScale() {
    switch (CVarGetInteger(CVAR_NOJPEG_CAMERA_BOUNDS_NAME, 1)) {
        case 0:
            return 1.35f;
        case 2:
            return 0.8f;
        default:
            return 1.0f;
    }
}

inline bool NoJPEG_MasterEnabled() {
    return CVarGetInteger(CVAR_NOJPEG_NAME, 0) != 0;
}
inline bool NoJPEG_2DBackgroundsDisabled() {
    return NoJPEG_MasterEnabled() || CVarGetInteger(CVAR_ENHANCEMENT("3DSceneRender"), 0) != 0;
}
inline bool NoJPEG_FixedCameraDisabled() {
    return NoJPEG_MasterEnabled() || CVarGetInteger(CVAR_ENHANCEMENT("DisableFixedCamera"), 0) != 0;
}

// The preset label is derived from the actual toggles so manual changes can
// never leave it showing Mati while NoJPEG is on: 0 = Mati, 1 = Aman,
// 2 = Penuh, 3 = Kustom (any other combination).
inline int32_t NoJPEG_DerivedPreset() {
    const bool master = NoJPEG_MasterEnabled();
    const bool backgrounds = CVarGetInteger(CVAR_ENHANCEMENT("3DSceneRender"), 0) != 0;
    const bool fixedCamera = CVarGetInteger(CVAR_ENHANCEMENT("DisableFixedCamera"), 0) != 0;
    const bool minimap = CVarGetInteger(CVAR_ENHANCEMENT("MarketMinimap"), 0) != 0;
    if (!master && !backgrounds && !fixedCamera && !minimap) {
        return 0;
    }
    if (master && backgrounds && fixedCamera && minimap && NoJPEG_ExcludedScenesEmpty()) {
        if (CVarGetInteger(CVAR_NOJPEG_CAMERA_BOUNDS_NAME, 1) == 1) {
            return 1;
        }
        if (CVarGetInteger(CVAR_NOJPEG_CAMERA_BOUNDS_NAME, 1) == 0) {
            return 2;
        }
    }
    return 3;
}

inline bool NoJPEG_SyncPreset() {
    const int32_t derived = NoJPEG_DerivedPreset();
    if (CVarGetInteger(CVAR_NOJPEG_PRESET_NAME, 0) == derived) {
        return false;
    }
    CVarSetInteger(CVAR_NOJPEG_PRESET_NAME, derived);
    return true;
}

inline bool NoJPEG_SceneExcluded(int16_t sceneNum) {
    const char* raw = CVarGetString(CVAR_NOJPEG_EXCLUDED_NAME, "");
    if (raw == nullptr || raw[0] == '\0') {
        return false;
    }
    static const struct {
        const char* name;
        SceneID id;
    } kScenes[] = {
        { "MARKET_ENTRANCE_DAY", SCENE_MARKET_ENTRANCE_DAY },
        { "MARKET_ENTRANCE_NIGHT", SCENE_MARKET_ENTRANCE_NIGHT },
        { "MARKET_ENTRANCE_RUINS", SCENE_MARKET_ENTRANCE_RUINS },
        { "BACK_ALLEY_DAY", SCENE_BACK_ALLEY_DAY },
        { "BACK_ALLEY_NIGHT", SCENE_BACK_ALLEY_NIGHT },
        { "MARKET_DAY", SCENE_MARKET_DAY },
        { "MARKET_NIGHT", SCENE_MARKET_NIGHT },
        { "MARKET_RUINS", SCENE_MARKET_RUINS },
        { "CASTLE_COURTYARD_ZELDA", SCENE_CASTLE_COURTYARD_ZELDA },
        { "TEMPLE_OF_TIME_EXTERIOR_DAY", SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY },
        { "TEMPLE_OF_TIME_EXTERIOR_NIGHT", SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT },
        { "TEMPLE_OF_TIME_EXTERIOR_RUINS", SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS },
        { "FOREST_TEMPLE", SCENE_FOREST_TEMPLE },
        { "KNOW_IT_ALL_BROS_HOUSE", SCENE_KNOW_IT_ALL_BROS_HOUSE },
        { "TWINS_HOUSE", SCENE_TWINS_HOUSE },
        { "MIDOS_HOUSE", SCENE_MIDOS_HOUSE },
        { "SARIAS_HOUSE", SCENE_SARIAS_HOUSE },
        { "BACK_ALLEY_HOUSE", SCENE_BACK_ALLEY_HOUSE },
        { "POTION_SHOP_GRANNY", SCENE_POTION_SHOP_GRANNY },
        { "SHOOTING_GALLERY", SCENE_SHOOTING_GALLERY },
        { "LINKS_HOUSE", SCENE_LINKS_HOUSE },
        { "DOG_LADY_HOUSE", SCENE_DOG_LADY_HOUSE },
        { "STABLE", SCENE_STABLE },
        { "IMPAS_HOUSE", SCENE_IMPAS_HOUSE },
        { "KAKARIKO_CENTER_GUEST_HOUSE", SCENE_KAKARIKO_CENTER_GUEST_HOUSE },
        { "CARPENTERS_TENT", SCENE_CARPENTERS_TENT },
        { "GRAVEKEEPERS_HUT", SCENE_GRAVEKEEPERS_HUT },
        { "KOKIRI_SHOP", SCENE_KOKIRI_SHOP },
        { "GORON_SHOP", SCENE_GORON_SHOP },
        { "ZORA_SHOP", SCENE_ZORA_SHOP },
        { "POTION_SHOP_KAKARIKO", SCENE_POTION_SHOP_KAKARIKO },
        { "POTION_SHOP_MARKET", SCENE_POTION_SHOP_MARKET },
        { "BOMBCHU_SHOP", SCENE_BOMBCHU_SHOP },
        { "HAPPY_MASK_SHOP", SCENE_HAPPY_MASK_SHOP },
        { "BAZAAR", SCENE_BAZAAR },
    };
    std::string list(raw);
    size_t pos = 0;
    while (pos <= list.size()) {
        size_t comma = list.find(',', pos);
        std::string token = list.substr(pos, comma == std::string::npos ? comma : comma - pos);
        std::string clean;
        for (char c : token) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                clean += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
        }
        if (!clean.empty()) {
            if (std::isdigit(static_cast<unsigned char>(clean[0])) && std::atoi(clean.c_str()) == sceneNum) {
                return true;
            }
            for (const auto& s : kScenes) {
                if (clean == s.name && static_cast<int16_t>(s.id) == sceneNum) {
                    return true;
                }
            }
        }
        if (comma == std::string::npos) {
            break;
        }
        pos = comma + 1;
    }
    return false;
}
