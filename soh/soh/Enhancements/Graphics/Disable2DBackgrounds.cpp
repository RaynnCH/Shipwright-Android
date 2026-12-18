#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/Enhancements/Graphics/NoJPEG.h"
#include "soh/resource/type/scenecommand/SetTimeSettings.h"

bool Scene_CommandTimeSettings(PlayState* play, SOH::ISceneCommand* cmd);

extern "C" {
#include "functions.h"
#include "variables.h"
#include "z64save.h"
extern SaveContext gSaveContext;
extern PlayState* gPlayState;
}

#define CVAR_NAME CVAR_ENHANCEMENT("3DSceneRender")
#define CVAR_VALUE (NoJPEG_2DBackgroundsDisabled() ? 1 : 0)

std::set<SceneID> fogControlList = {
    SCENE_MARKET_ENTRANCE_DAY,
    SCENE_MARKET_ENTRANCE_NIGHT,
    SCENE_BACK_ALLEY_DAY,
    SCENE_BACK_ALLEY_NIGHT,
    SCENE_MARKET_DAY,
    SCENE_MARKET_NIGHT,
    SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY,
    SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT,
};

bool InRuinedMarketScenes(SceneID sceneNum) {
    return sceneNum == SCENE_MARKET_ENTRANCE_RUINS || sceneNum == SCENE_MARKET_RUINS ||
           sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS;
}

std::set<SceneID> skyboxSceneControlList = {
    SCENE_MARKET_ENTRANCE_DAY,
    SCENE_MARKET_ENTRANCE_NIGHT,
    SCENE_MARKET_ENTRANCE_RUINS,
    SCENE_BACK_ALLEY_DAY,
    SCENE_BACK_ALLEY_NIGHT,
    SCENE_MARKET_DAY,
    SCENE_MARKET_NIGHT,
    SCENE_MARKET_RUINS,
    SCENE_CASTLE_COURTYARD_ZELDA,
    SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY,
    SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT,
    SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS,
    SCENE_FOREST_TEMPLE,
};

std::set<SkyboxId> skyboxIdControlList = {
    SKYBOX_BAZAAR,
    SKYBOX_HOUSE_LINK,
    SKYBOX_MARKET_ADULT,
    SKYBOX_MARKET_CHILD_DAY,
    SKYBOX_MARKET_CHILD_NIGHT,
    SKYBOX_HAPPY_MASK_SHOP,
    SKYBOX_HOUSE_KNOW_IT_ALL_BROTHERS,
    SKYBOX_HOUSE_OF_TWINS,
    SKYBOX_STABLES,
    SKYBOX_HOUSE_KAKARIKO,
    SKYBOX_KOKIRI_SHOP,
    SKYBOX_GORON_SHOP,
    SKYBOX_ZORA_SHOP,
    SKYBOX_POTION_SHOP_KAKARIKO,
    SKYBOX_POTION_SHOP_MARKET,
    SKYBOX_BOMBCHU_SHOP,
    SKYBOX_HOUSE_RICHARD,
    SKYBOX_HOUSE_IMPA,
    SKYBOX_TENT,
    SKYBOX_HOUSE_MIDO,
    SKYBOX_HOUSE_SARIA,
    SKYBOX_HOUSE_ALLEY,
};

static const std::set<SceneID> interiorSkyboxScenes = {
    SCENE_KNOW_IT_ALL_BROS_HOUSE, SCENE_TWINS_HOUSE,       SCENE_MIDOS_HOUSE,
    SCENE_SARIAS_HOUSE,           SCENE_BACK_ALLEY_HOUSE,  SCENE_POTION_SHOP_GRANNY,
    SCENE_SHOOTING_GALLERY,       SCENE_LINKS_HOUSE,       SCENE_DOG_LADY_HOUSE,
    SCENE_STABLE,                 SCENE_IMPAS_HOUSE,       SCENE_KAKARIKO_CENTER_GUEST_HOUSE,
    SCENE_CARPENTERS_TENT,        SCENE_GRAVEKEEPERS_HUT,  SCENE_KOKIRI_SHOP,
    SCENE_GORON_SHOP,             SCENE_ZORA_SHOP,         SCENE_POTION_SHOP_KAKARIKO,
    SCENE_POTION_SHOP_MARKET,     SCENE_BOMBCHU_SHOP,      SCENE_HAPPY_MASK_SHOP,
    SCENE_BAZAAR,
};
static const std::set<SceneID> shopScenes = {
    SCENE_KOKIRI_SHOP, SCENE_GORON_SHOP,         SCENE_ZORA_SHOP,   SCENE_POTION_SHOP_KAKARIKO,
    SCENE_POTION_SHOP_MARKET, SCENE_BOMBCHU_SHOP, SCENE_HAPPY_MASK_SHOP, SCENE_BAZAAR,
};

static void SyncSkyboxTimeToCurrentTime() {
    // Synthetic scene commands still need metadata for IResource's unload trace.
    SOH::SetTimeSettings cmd(std::make_shared<Ship::ResourceInitData>());
    cmd.settings = { 0xFF, 0xFF, static_cast<uint8_t>(gPlayState->envCtx.timeIncrement) };
    Scene_CommandTimeSettings(gPlayState, &cmd);
}

void Register3DPreRenderedScenes() {
    NoJPEG_MigrateExampleExclusion();
    // Runs after the scene commands have set play->skyboxId, but before Play_InitEnvironment builds the
    // skybox. Overriding the id here means Skybox_Setup loads a real sky; overriding it any later would
    // leave the display lists pointing at the pre-rendered skybox's texture slots.
    COND_HOOK(AfterSceneCommands, CVAR_VALUE, [](int16_t sceneNum) {
        if (NoJPEG_SceneExcluded(sceneNum)) {
            return;
        }
        if (!skyboxSceneControlList.contains(static_cast<SceneID>(sceneNum)) &&
            !skyboxIdControlList.contains(static_cast<SkyboxId>(gPlayState->skyboxId))) {
            return;
        }

        // Add a skybox on scenes from skyboxSceneControlList
        gPlayState->envCtx.skyboxDisabled = false;

        // Replace skybox with normal sky
        SyncSkyboxTimeToCurrentTime();
        gSaveContext.skyboxTime = gSaveContext.dayTime;
        gPlayState->skyboxId = SKYBOX_NORMAL_SKY;
        // Apply the always cloudy skybox as an adult for Temple of Time and the Market
        if (sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS || sceneNum == SCENE_MARKET_RUINS ||
            sceneNum == SCENE_MARKET_ENTRANCE_RUINS) {
            gWeatherMode = 3;
            gSaveContext.retainWeatherMode = 1;
        }
        if (sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY || sceneNum == SCENE_MARKET_DAY ||
            sceneNum == SCENE_MARKET_ENTRANCE_DAY || sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT ||
            sceneNum == SCENE_MARKET_NIGHT || sceneNum == SCENE_MARKET_ENTRANCE_NIGHT) {
            gWeatherMode = 0;
            gSaveContext.retainWeatherMode = 1;
        }
    });

    COND_HOOK(OnPlayDrawBegin, CVAR_VALUE, []() {
        const auto sceneNum = static_cast<SceneID>(gPlayState->sceneNum);
        if (NoJPEG_SceneExcluded(gPlayState->sceneNum)) {
            return;
        }
        // Interior scenes whose pre-rendered skybox was replaced with the
        // normal sky keep their indoor fog settings: fogNear far below 980
        // makes Environment_DrawSkyboxFilters fill the screen with the
        // (black) indoor fog color over the sky, so door/window openings
        // stay black at noon. Upstream only applies fog control to the
        // Market exteriors; extend the same control to every interior with
        // a replaced skybox so openings follow the time of day.
        if (interiorSkyboxScenes.contains(sceneNum) && gPlayState->skyboxId == SKYBOX_NORMAL_SKY &&
            !gPlayState->envCtx.skyboxDisabled) {
            gPlayState->envCtx.sunMoonDisabled = false;
            gSaveContext.skyboxTime = gSaveContext.dayTime;
            gPlayState->view.zFar = 12800;
            gPlayState->lightCtx.fogNear = 1000;
            gPlayState->lightCtx.fogFar = 12800;
            // Shop geometry from background mods is one-directional: the
            // wall behind the original fixed camera was never modelled, so
            // free camera sees raw blue sky through the missing wall. A
            // warm translucent skybox filter mutes that hole toward the
            // room's wood tones without any guessed panel geometry; door
            // openings stay readable but dimmer, like a shaded interior.
            if (shopScenes.contains(sceneNum)) {
                gPlayState->envCtx.customSkyboxFilter = true;
                gPlayState->envCtx.skyboxFilterColor[0] = 62;
                gPlayState->envCtx.skyboxFilterColor[1] = 46;
                gPlayState->envCtx.skyboxFilterColor[2] = 30;
                gPlayState->envCtx.skyboxFilterColor[3] = 165;
            } else if (gPlayState->envCtx.customSkyboxFilter &&
                       gPlayState->envCtx.skyboxFilterColor[0] == 62 &&
                       gPlayState->envCtx.skyboxFilterColor[3] == 165) {
                gPlayState->envCtx.customSkyboxFilter = false;
            }
        }
        if (InRuinedMarketScenes(sceneNum)) {
            // Only activate fog control if the scene is flagged as indoors (market scenes are in vanilla)
            if (gPlayState->envCtx.indoors) {
                gPlayState->view.zFar = 8800;
                gPlayState->lightCtx.fogColor[0] = 24;
                gPlayState->lightCtx.fogColor[1] = 9;
                gPlayState->lightCtx.fogColor[2] = 24;
                gPlayState->lightCtx.fogNear = 946;
                gPlayState->lightCtx.fogFar = 8800;
            }
        }

        if (!fogControlList.contains(sceneNum)) {
            return;
        }

        gPlayState->envCtx.sunMoonDisabled = false;
        gSaveContext.skyboxTime = gSaveContext.dayTime;

        if ((HREG(80) != 10) || (HREG(82) != 0)) {
            // Only activate fog control if the scene is flagged as indoors (market scenes are in vanilla)
            if (gPlayState->envCtx.indoors) {
                // Furthest possible fog and zFar
                gPlayState->view.zFar = 12800;
                gPlayState->lightCtx.fogNear = 1000;
                gPlayState->lightCtx.fogFar = 12800;
            }
        }
    });

    COND_HOOK(OnPlayDrawAfterSkyboxFilters, CVAR_VALUE, []() {
        if (NoJPEG_SceneExcluded(gPlayState->sceneNum) ||
            !InRuinedMarketScenes(static_cast<SceneID>(gPlayState->sceneNum)) || gPlayState->envCtx.skyboxDisabled ||
            gPlayState->skyboxId != SKYBOX_NORMAL_SKY) {
            return;
        }

        SkyboxDraw_Draw(&gPlayState->skyboxCtx, gPlayState->state.gfxCtx, gPlayState->skyboxId,
                        gPlayState->envCtx.skyboxBlend, gPlayState->view.eye.x, gPlayState->view.eye.y,
                        gPlayState->view.eye.z);
    });

    COND_VB_SHOULD(VB_DRAW_2D_BACKGROUND, CVAR_VALUE,
                   { *should = NoJPEG_SceneExcluded(gPlayState->sceneNum); });
}

static RegisterShipInitFunc initFunc(Register3DPreRenderedScenes,
                                     { CVAR_NAME, CVAR_NOJPEG_NAME, CVAR_NOJPEG_EXCLUDED_NAME });
