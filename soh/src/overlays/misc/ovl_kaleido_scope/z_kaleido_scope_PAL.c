#include "soh/Enhancements/controls/ControllerHud.h"
#include "z_kaleido_scope.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "textures/item_name_static/item_name_static.h"
#include "textures/icon_item_static/icon_item_static.h"
#include "textures/icon_item_24_static/icon_item_24_static.h"
#include "textures/icon_item_nes_static/icon_item_nes_static.h"
#include "textures/icon_item_ger_static/icon_item_ger_static.h"
#include "textures/icon_item_fra_static/icon_item_fra_static.h"
#include "textures/icon_item_jpn_static/icon_item_jpn_static.h"
#include "textures/icon_item_gameover_static/icon_item_gameover_static.h"
#include "textures/map_name_static/map_name_static.h"
#include "textures/map_48x85_static/map_48x85_static.h"
#include "textures/parameter_static/parameter_static.h"
#include "z_kaleido_tabfont.h"
#include <math.h>
#include "vt.h"

#include <libultraship/bridge/resourcebridge.h>
#include "soh/frame_interpolation.h"
#include "soh/Enhancements/cosmetics/cosmeticsTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/OTRGlobals.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/SaveManager.h"
#include "soh/Enhancements/kaleido.h"
#include "soh/Enhancements/controls/TouchHud.h"
#include "soh/Enhancements/controls/ItemAssign.h"
#include "soh/framebuffer_effects.h"
#include <soh_assets.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "z_kaleido_map_sidebar_tex.h"

// Controller icon style (RemakeControlsOverlay.cpp)
int RemakeHud_Style(void);
int RemakeHud_Icon(int kind, int x, int y, int size, int alpha);

// Defined in RemakeControls.cpp (C linkage)
int RemakeControls_IsEnabled(void);
int RemakeControls_DpadEquipsActive(void);

// Defined in soh/soh/Enhancements/QuestLog/QuestLog.cpp (C linkage)
int QuestLog_IsOpen(void);
void QuestLog_OpenFromPause(void);
extern u8 gIndonesianText;

static void* sEquipmentFRATexs[] = {
    gPauseEquipment00FRATex, gPauseEquipment01Tex, gPauseEquipment02Tex, gPauseEquipment03Tex, gPauseEquipment04Tex,
    gPauseEquipment10FRATex, gPauseEquipment11Tex, gPauseEquipment12Tex, gPauseEquipment13Tex, gPauseEquipment14Tex,
    gPauseEquipment20FRATex, gPauseEquipment21Tex, gPauseEquipment22Tex, gPauseEquipment23Tex, gPauseEquipment24Tex,
};
static void* sSelectItemFRATexs[] = {
    gPauseSelectItem00FRATex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex,    gPauseSelectItem03Tex,
    gPauseSelectItem04Tex,    gPauseSelectItem10FRATex, gPauseSelectItem11Tex,    gPauseSelectItem12Tex,
    gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20FRATex, gPauseSelectItem21Tex,
    gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
};
static void* sMapFRATexs[] = {
    gPauseMap00Tex,    gPauseMap01Tex, gPauseMap02Tex, gPauseMap03Tex, gPauseMap04Tex,
    gPauseMap10FRATex, gPauseMap11Tex, gPauseMap12Tex, gPauseMap13Tex, gPauseMap14Tex,
    gPauseMap20Tex,    gPauseMap21Tex, gPauseMap22Tex, gPauseMap23Tex, gPauseMap24Tex,
};
static void* sQuestStatusFRATexs[] = {
    gPauseQuestStatus00Tex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex, gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex, gPauseQuestStatus10FRATex, gPauseQuestStatus11Tex, gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex, gPauseQuestStatus14Tex,    gPauseQuestStatus20Tex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex, gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};
static void* sSaveFRATexs[] = {
    gPauseSave00FRATex, gPauseSave01Tex, gPauseSave02Tex, gPauseSave03Tex, gPauseSave04Tex,
    gPauseSave10FRATex, gPauseSave11Tex, gPauseSave12Tex, gPauseSave13Tex, gPauseSave14Tex,
    gPauseSave20FRATex, gPauseSave21Tex, gPauseSave22Tex, gPauseSave23Tex, gPauseSave24Tex,
};

static void* sEquipmentGERTexs[] = {
    gPauseEquipment00GERTex, gPauseEquipment01Tex, gPauseEquipment02Tex, gPauseEquipment03Tex, gPauseEquipment04Tex,
    gPauseEquipment10GERTex, gPauseEquipment11Tex, gPauseEquipment12Tex, gPauseEquipment13Tex, gPauseEquipment14Tex,
    gPauseEquipment20GERTex, gPauseEquipment21Tex, gPauseEquipment22Tex, gPauseEquipment23Tex, gPauseEquipment24Tex,
};
static void* sSelectItemGERTexs[] = {
    gPauseSelectItem00GERTex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex,    gPauseSelectItem03Tex,
    gPauseSelectItem04Tex,    gPauseSelectItem10GERTex, gPauseSelectItem11Tex,    gPauseSelectItem12Tex,
    gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20GERTex, gPauseSelectItem21Tex,
    gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
};
static void* sMapGERTexs[] = {
    gPauseMap00Tex,    gPauseMap01Tex, gPauseMap02Tex, gPauseMap03Tex, gPauseMap04Tex,
    gPauseMap10GERTex, gPauseMap11Tex, gPauseMap12Tex, gPauseMap13Tex, gPauseMap14Tex,
    gPauseMap20Tex,    gPauseMap21Tex, gPauseMap22Tex, gPauseMap23Tex, gPauseMap24Tex,
};
static void* sQuestStatusGERTexs[] = {
    gPauseQuestStatus00Tex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex, gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex, gPauseQuestStatus10GERTex, gPauseQuestStatus11Tex, gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex, gPauseQuestStatus14Tex,    gPauseQuestStatus20Tex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex, gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};
static void* sSaveGERTexs[] = {
    gPauseSave00Tex,    gPauseSave01Tex, gPauseSave02Tex, gPauseSave03Tex, gPauseSave04Tex,
    gPauseSave10GERTex, gPauseSave11Tex, gPauseSave12Tex, gPauseSave13Tex, gPauseSave14Tex,
    gPauseSave20GERTex, gPauseSave21Tex, gPauseSave22Tex, gPauseSave23Tex, gPauseSave24Tex,
};

static void* sEquipmentENGTexs[] = {
    gPauseEquipment00Tex,    gPauseEquipment01Tex, gPauseEquipment02Tex, gPauseEquipment03Tex, gPauseEquipment04Tex,
    gPauseEquipment10ENGTex, gPauseEquipment11Tex, gPauseEquipment12Tex, gPauseEquipment13Tex, gPauseEquipment14Tex,
    gPauseEquipment20Tex,    gPauseEquipment21Tex, gPauseEquipment22Tex, gPauseEquipment23Tex, gPauseEquipment24Tex,
};
static void* sSelectItemENGTexs[] = {
    gPauseSelectItem00ENGTex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex,    gPauseSelectItem03Tex,
    gPauseSelectItem04Tex,    gPauseSelectItem10ENGTex, gPauseSelectItem11Tex,    gPauseSelectItem12Tex,
    gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20ENGTex, gPauseSelectItem21Tex,
    gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
};
static void* sMapENGTexs[] = {
    gPauseMap00Tex,    gPauseMap01Tex, gPauseMap02Tex, gPauseMap03Tex, gPauseMap04Tex,
    gPauseMap10ENGTex, gPauseMap11Tex, gPauseMap12Tex, gPauseMap13Tex, gPauseMap14Tex,
    gPauseMap20Tex,    gPauseMap21Tex, gPauseMap22Tex, gPauseMap23Tex, gPauseMap24Tex,
};
static void* sQuestStatusENGTexs[] = {
    gPauseQuestStatus00ENGTex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex,    gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex,    gPauseQuestStatus10ENGTex, gPauseQuestStatus11Tex,    gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex,    gPauseQuestStatus14Tex,    gPauseQuestStatus20ENGTex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex,    gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};
static void* sSaveENGTexs[] = {
    gPauseSave00Tex,    gPauseSave01Tex, gPauseSave02Tex, gPauseSave03Tex, gPauseSave04Tex,
    gPauseSave10ENGTex, gPauseSave11Tex, gPauseSave12Tex, gPauseSave13Tex, gPauseSave14Tex,
    gPauseSave20Tex,    gPauseSave21Tex, gPauseSave22Tex, gPauseSave23Tex, gPauseSave24Tex,
};

static void* sEquipmentJPNTexs[] = {
    gPauseEquipment00Tex,    gPauseEquipment01Tex, gPauseEquipment02Tex, gPauseEquipment03Tex, gPauseEquipment04Tex,
    gPauseEquipment10JPNTex, gPauseEquipment11Tex, gPauseEquipment12Tex, gPauseEquipment13Tex, gPauseEquipment14Tex,
    gPauseEquipment20Tex,    gPauseEquipment21Tex, gPauseEquipment22Tex, gPauseEquipment23Tex, gPauseEquipment24Tex,
};
static void* sSelectItemJPNTexs[] = {
    gPauseSelectItem00JPNTex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex,    gPauseSelectItem03Tex,
    gPauseSelectItem04Tex,    gPauseSelectItem10JPNTex, gPauseSelectItem11Tex,    gPauseSelectItem12Tex,
    gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20JPNTex, gPauseSelectItem21Tex,
    gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
};
static void* sMapJPNTexs[] = {
    gPauseMap00Tex,    gPauseMap01Tex, gPauseMap02Tex, gPauseMap03Tex, gPauseMap04Tex,
    gPauseMap10JPNTex, gPauseMap11Tex, gPauseMap12Tex, gPauseMap13Tex, gPauseMap14Tex,
    gPauseMap20Tex,    gPauseMap21Tex, gPauseMap22Tex, gPauseMap23Tex, gPauseMap24Tex,
};
static void* sQuestStatusJPNTexs[] = {
    gPauseQuestStatus00JPNTex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex,    gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex,    gPauseQuestStatus10JPNTex, gPauseQuestStatus11Tex,    gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex,    gPauseQuestStatus14Tex,    gPauseQuestStatus20JPNTex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex,    gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};
static void* sSaveJPNTexs[] = {
    gPauseSave00Tex,    gPauseSave01Tex, gPauseSave02Tex, gPauseSave03Tex, gPauseSave04Tex,
    gPauseSave10JPNTex, gPauseSave11Tex, gPauseSave12Tex, gPauseSave13Tex, gPauseSave14Tex,
    gPauseSave20Tex,    gPauseSave21Tex, gPauseSave22Tex, gPauseSave23Tex, gPauseSave24Tex,
};

static void* sGameOverTexs[] = {
    gPauseSave00Tex,     gPauseSave01Tex, gPauseSave02Tex, gPauseSave03Tex, gPauseSave04Tex,
    gPauseGameOver10Tex, gPauseSave11Tex, gPauseSave12Tex, gPauseSave13Tex, gPauseSave14Tex,
    gPauseSave20Tex,     gPauseSave21Tex, gPauseSave22Tex, gPauseSave23Tex, gPauseSave24Tex,
};

static void* sDungeonMapTexs[] = {
    gDekuTreePauseScreenMapFloor3LeftTex,
    gDekuTreePauseScreenMapFloor3RightTex,
    gDekuTreePauseScreenMapFloor2LeftTex,
    gDekuTreePauseScreenMapFloor2RightTex,
    gDekuTreePauseScreenMapFloor1LeftTex,
    gDekuTreePauseScreenMapFloor1RightTex,
    gDekuTreePauseScreenMapBasement1LeftTex,
    gDekuTreePauseScreenMapBasement1RightTex,
    gDekuTreePauseScreenMapBasement2LeftTex,
    gDekuTreePauseScreenMapBasement2RightTex,
    gDodongosCavernPauseScreenMapFloor2LeftTex,
    gDodongosCavernPauseScreenMapFloor2RightTex,
    gDodongosCavernPauseScreenMapFloor1LeftTex,
    gDodongosCavernPauseScreenMapFloor1RightTex,
    gJabuPauseScreenMapFloor1LeftTex,
    gJabuPauseScreenMapFloor1RightTex,
    gJabuPauseScreenMapBasement1LeftTex,
    gJabuPauseScreenMapBasement1RightTex,
    gForestTemplePauseScreenMapFloor2LeftTex,
    gForestTemplePauseScreenMapFloor2RightTex,
    gForestTemplePauseScreenMapFloor1LeftTex,
    gForestTemplePauseScreenMapFloor1RightTex,
    gForestTemplePauseScreenMapBasement1LeftTex,
    gForestTemplePauseScreenMapBasement1RightTex,
    gForestTemplePauseScreenMapBasement2LeftTex,
    gForestTemplePauseScreenMapBasement2RightTex,
    gFireTemplePauseScreenMapFloor5LeftTex,
    gFireTemplePauseScreenMapFloor5RightTex,
    gFireTemplePauseScreenMapFloor4LeftTex,
    gFireTemplePauseScreenMapFloor4RightTex,
    gFireTemplePauseScreenMapFloor3LeftTex,
    gFireTemplePauseScreenMapFloor3RightTex,
    gFireTemplePauseScreenMapFloor2LeftTex,
    gFireTemplePauseScreenMapFloor2RightTex,
    gFireTemplePauseScreenMapFloor1LeftTex,
    gFireTemplePauseScreenMapFloor1RightTex,
    gWaterTemplePauseScreenMapFloor3LeftTex,
    gWaterTemplePauseScreenMapFloor3RightTex,
    gWaterTemplePauseScreenMapFloor2LeftTex,
    gWaterTemplePauseScreenMapFloor2RightTex,
    gWaterTemplePauseScreenMapFloor1LeftTex,
    gWaterTemplePauseScreenMapFloor1RightTex,
    gWaterTemplePauseScreenMapBasement1LeftTex,
    gWaterTemplePauseScreenMapBasement1RightTex,
    gSpiritTemplePauseScreenMapFloor4LeftTex,
    gSpiritTemplePauseScreenMapFloor4RightTex,
    gSpiritTemplePauseScreenMapFloor3LeftTex,
    gSpiritTemplePauseScreenMapFloor3RightTex,
    gSpiritTemplePauseScreenMapFloor2LeftTex,
    gSpiritTemplePauseScreenMapFloor2RightTex,
    gSpiritTemplePauseScreenMapFloor1LeftTex,
    gSpiritTemplePauseScreenMapFloor1RightTex,
    gShadowTemplePauseScreenMapBasement1LeftTex,
    gShadowTemplePauseScreenMapBasement1RightTex,
    gShadowTemplePauseScreenMapBasement2LeftTex,
    gShadowTemplePauseScreenMapBasement2RightTex,
    gShadowTemplePauseScreenMapBasement3LeftTex,
    gShadowTemplePauseScreenMapBasement3RightTex,
    gShadowTemplePauseScreenMapBasement4LeftTex,
    gShadowTemplePauseScreenMapBasement4RightTex,
    gBottomOfTheWellPauseScreenMapBasement1LeftTex,
    gBottomOfTheWellPauseScreenMapBasement1RightTex,
    gBottomOfTheWellPauseScreenMapBasement2LeftTex,
    gBottomOfTheWellPauseScreenMapBasement2RightTex,
    gBottomOfTheWellPauseScreenMapBasement3LeftTex,
    gBottomOfTheWellPauseScreenMapBasement3RightTex,
    gIceCavernPauseScreenMapFloor1LeftTex,
    gIceCavernPauseScreenMapFloor1RightTex,
};

static void* sEquipmentTexs[] = {
    sEquipmentENGTexs,
    sEquipmentGERTexs,
    sEquipmentFRATexs,
    sEquipmentJPNTexs,
};

static void* sSelectItemTexs[] = {
    sSelectItemENGTexs,
    sSelectItemGERTexs,
    sSelectItemFRATexs,
    sSelectItemJPNTexs,
};

static void* sMapTexs[] = {
    sMapENGTexs,
    sMapGERTexs,
    sMapFRATexs,
    sMapJPNTexs,
};

static void* sQuestStatusTexs[] = {
    sQuestStatusENGTexs,
    sQuestStatusGERTexs,
    sQuestStatusFRATexs,
    sQuestStatusJPNTexs,
};

static void* sSaveTexs[] = {
    sSaveENGTexs,
    sSaveGERTexs,
    sSaveFRATexs,
    sSaveJPNTexs,
};

static void* iconNameTextures[] = {
    // LANGUAGE_ENG
    gDekuStickItemNameENGTex,
    gDekuNutItemNameENGTex,
    gBombItemNameENGTex,
    gFairyBowItemNameENGTex,
    gFireArrowItemNameENGTex,
    gDinsFireItemNameENGTex,
    gFairySlingshotItemNameENGTex,
    gFairyOcarinaItemNameENGTex,
    gOcarinaOfTimeItemNameENGTex,
    gBombchuItemNameENGTex,
    gHookshotItemNameENGTex,
    gLongshotItemNameENGTex,
    gIceArrowItemNameENGTex,
    gFaroresWindItemNameENGTex,
    gBoomerangItemNameENGTex,
    gLensItemNameENGTex,
    gMagicBeansItemNameENGTex,
    gMegatonHammerItemNameENGTex,
    gLightArrowItemNameENGTex,
    gNayrusLoveItemNameENGTex,
    gEmptyBottleItemNameENGTex,
    gRedPotionItemNameENGTex,
    gGreenPotionItemNameENGTex,
    gBluePotionItemNameENGTex,
    gBottledFairyItemNameENGTex,
    gFishItemNameENGTex,
    gFullMilkItemNameENGTex,
    gRutosLetterItemNameENGTex,
    gBlueFireItemNameENGTex,
    gBugItemNameENGTex,
    gBigPoeItemNameENGTex,
    gHalfMilkItemNameENGTex,
    gPoeItemNameENGTex,
    gWeirdEggItemNameENGTex,
    gCuccoItemNameENGTex,
    gZeldasLetterItemNameENGTex,
    gKeatonMaskItemNameENGTex,
    gSkullMaskItemNameENGTex,
    gSpookyMaskItemNameENGTex,
    gBunnyHoodItemNameENGTex,
    gGoronMaskItemNameENGTex,
    gZoraMaskItemNameENGTex,
    gGerudoMaskItemNameENGTex,
    gMaskofTruthItemNameENGTex,
    gSOLDOUTItemNameENGTex,
    gPocketEggItemNameENGTex,
    gPocketCuccoItemNameENGTex,
    gCojiroItemNameENGTex,
    gOddMushroomItemNameENGTex,
    gOddPotionItemNameENGTex,
    gPoachersSawItemNameENGTex,
    gBrokenGoronsSwordItemNameENGTex,
    gPrescriptionItemNameENGTex,
    gEyeBallFrogItemNameENGTex,
    gEyeDropsItemNameENGTex,
    gClaimCheckItemNameENGTex,
    gUnusedWindMedallionItemName1JPNTex,
    gUnusedFireMedallionItemName1JPNTex,
    gUnusedIceMedallionItemName1JPNTex,
    gKokiriSwordItemNameENGTex,
    gMasterSwordItemNameENGTex,
    gGiantsKnifeItemNameENGTex,
    gDekuShieldItemNameENGTex,
    gHylianShieldItemNameENGTex,
    gMirrorShieldItemNameENGTex,
    gKokiriTunicItemNameENGTex,
    gGoronTunicItemNameENGTex,
    gZoraTunicItemNameENGTex,
    gKokiriBootsItemNameENGTex,
    gIronBootsItemNameENGTex,
    gHoverBootsItemNameENGTex,
    gBulletBag30ItemNameENGTex,
    gBulletBag40ItemNameENGTex,
    gBulletBag50ItemNameENGTex,
    gQuiver30ItemNameENGTex,
    gQuiver40ItemNameENGTex,
    gQuiver50ItemNameENGTex,
    gBombBag20ItemNameENGTex,
    gBombBag30ItemNameENGTex,
    gBombBag40ItemNameENGTex,
    gGoronsBraceletItemNameENGTex,
    gSilverGauntletsItemNameENGTex,
    gGoldenGauntletsItemNameENGTex,
    gSilverScaleItemNameENGTex,
    gGoldenScaleItemNameENGTex,
    gBrokenGiantsKnifeItemNameENGTex,
    gUnusedBossKeyItemName1JPNTex,
    gUnusedBossKeyItemName2JPNTex,
    gUnusedBossKeyItemName3JPNTex,
    gUnusedBossKeyItemName4JPNTex,
    gMinuetOfForestItemNameENGTex,
    gBoleroOfFireItemNameENGTex,
    gSerenadeOfWaterItemNameENGTex,
    gRequiemOfSpiritItemNameENGTex,
    gNocturneOfShadowItemNameENGTex,
    gPreludeOfLightItemNameENGTex,
    gZeldasLullabyItemNameENGTex,
    gEponasSongItemNameENGTex,
    gSariasSongItemNameENGTex,
    gSunsSongItemNameENGTex,
    gSongOfTimeItemNameENGTex,
    gSongOfStormsItemNameENGTex,
    gForestMedallionItemNameENGTex,
    gFireMedallionItemNameENGTex,
    gWaterMedallionItemNameENGTex,
    gSpiritMedallionItemNameENGTex,
    gShadowMedallionItemNameENGTex,
    gLightMedallionItemNameENGTex,
    gKokiriEmeraldItemNameENGTex,
    gGoronsRubyItemNameENGTex,
    gZorasSapphireItemNameENGTex,
    gStoneofAgonyItemNameENGTex,
    gGerudosCardItemNameENGTex,
    gGoldSkulltulaItemNameENGTex,
    gPieceOfHeartItemNameENGTex,
    gUnusedPieceOfHeartItemName1JPNTex,
    gUnusedBigKeyItemNameENGTex,
    gCompassItemNameENGTex,
    gDungeonMapItemNameENGTex,
    gUnusedBossKeyItemName5JPNTex,
    gUnusedBossKeyItemName6JPNTex,
    gUnusedBossKeyItemName7JPNTex,
    gBiggoronsSwordItemNameENGTex,
    // LANGUAGE_GER
    gDekuStickItemNameGERTex,
    gDekuNutItemNameGERTex,
    gBombItemNameItemNameGERTex,
    gFairyBowItemNameGERTex,
    gFireArrowItemNameUnk2GERTex,
    gDinsFireItemNameGERTex,
    gFairySlingshotItemNameGERTex,
    gFairyOcarinaItemNameGERTex,
    gOcarinaOfTimeItemNameGERTex,
    gBombchuItemNameGERTex,
    gHookshotItemNameGERTex,
    gLongshotItemNameGERTex,
    gIceArrowItemNameGERTex,
    gFaroresWindItemNameGERTex,
    gBoomerangItemNameGERTex,
    gLensItemNameGERTex,
    gMagicBeansItemNameGERTex,
    gMegatonHammerItemNameGERTex,
    gLightArrowItemNameGERTex,
    gNayrusLoveItemNameGERTex,
    gEmptyBottleItemNameGERTex,
    gRedPotionItemNameGERTex,
    gGreenPotionItemNameGERTex,
    gBluePotionItemNameGERTex,
    gBottledFairyItemNameGERTex,
    gFishItemNameGERTex,
    gFullMilkItemNameGERTex,
    gRutosLetterItemNameGERTex,
    gBlueFireItemNameGERTex,
    gBugItemNameGERTex,
    gBigPoeItemNameGERTex,
    gHalfMilkItemNameGERTex,
    gPoeItemNameGERTex,
    gWeirdEggItemNameGERTex,
    gCuccoItemNameGERTex,
    gZeldasLetterItemNameGERTex,
    gKeatonMaskItemNameGERTex,
    gSkullMaskItemNameGERTex,
    gSpookyMaskItemNameGERTex,
    gBunnyHoodItemNameGERTex,
    gGoronMaskItemNameGERTex,
    gZoraMaskItemNameGERTex,
    gGerudoMaskItemNameGERTex,
    gMaskofTruthItemNameGERTex,
    gSOLDOUTItemNameGERTex,
    gPocketEggItemNameGERTex,
    gPocketCuccoItemNameGERTex,
    gCojiroItemNameGERTex,
    gOddMushroomItemNameGERTex,
    gOddPotionItemNameGERTex,
    gPoachersSawItemNameGERTex,
    gBrokenGoronsSwordItemNameGERTex,
    gPrescriptionItemNameGERTex,
    gEyeBallFrogItemNameGERTex,
    gEyeDropsItemNameGERTex,
    gClaimCheckItemNameGERTex,
    gUnusedWindMedallionItemName2JPNTex,
    gUnusedFireMedallionItemName2JPNTex,
    gUnusedIceMedallionItemName2JPNTex,
    gKokiriSwordItemNameGERTex,
    gMasterSwordItemNameGERTex,
    gGiantsKnifeItemNameGERTex,
    gDekuShieldItemNameGERTex,
    gHylianShieldItemNameGERTex,
    gMirrorShieldItemNameGERTex,
    gKokiriTunicItemNameGERTex,
    gGoronTunicItemNameGERTex,
    gZoraTunicItemNameGERTex,
    gKokiriBootsItemNameGERTex,
    gIronBootsItemNameGERTex,
    gHoverBootsItemNameGERTex,
    gBulletBag30ItemNameGERTex,
    gBulletBag40ItemNameGERTex,
    gBulletBag50ItemNameGERTex,
    gQuiver30ItemNameGERTex,
    gQuiver40ItemNameGERTex,
    gQuiver50ItemNameGERTex,
    gBombBag20ItemNameGERTex,
    gBombBag30ItemNameGERTex,
    gBombBag40ItemNameGERTex,
    gGoronsBraceletItemNameGERTex,
    gSilverGauntletsItemNameGERTex,
    gGoldenGauntletsItemNameGERTex,
    gSilverScaleItemNameGERTex,
    gGoldenScaleItemNameGERTex,
    gBrokenGiantsKnifeItemNameGERTex,
    gUnusedBossKeyItemName8JPNTex,
    gUnusedBossKeyItemName9JPNTex,
    gUnusedBossKeyItemName10JPNTex,
    gUnusedBossKeyItemName11JPNTex,
    gMinuetOfForestItemNameGERTex,
    gBoleroOfFireItemNameGERTex,
    gSerenadeOfWaterItemNameGERTex,
    gRequiemOfSpiritItemNameGERTex,
    gNocturneOfShadowItemNameGERTex,
    gPreludeOfLightItemNameGERTex,
    gZeldasLullabyItemNameGERTex,
    gEponasSongItemNameGERTex,
    gSariasSongItemNameGERTex,
    gSunsSongItemNameGERTex,
    gSongOfTimeItemNameGERTex,
    gSongOfStormsItemNameGERTex,
    gForestMedallionItemNameGERTex,
    gFireMedallionItemNameGERTex,
    gWaterMedallionItemNameGERTex,
    gSpiritMedallionItemNameGERTex,
    gShadowMedallionItemNameGERTex,
    gLightMedallionItemNameGERTex,
    gKokiriEmeraldItemNameGERTex,
    gGoronsRubyItemNameGERTex,
    gZorasSapphireItemNameGERTex,
    gStoneofAgonyItemNameGERTex,
    gGerudosCardItemNameGERTex,
    gGoldSkulltulaItemNameGERTex,
    gHeartContainerItemNameGERTex,
    gUnusedPieceOfHeartItemName2JPNTex,
    gBigKeyItemNameGERTex,
    gCompassItemNameGERTex,
    gDungeonMapItemNameGERTex,
    gUnusedBossKeyItemName12JPNTex,
    gUnusedBossKeyItemName13JPNTex,
    gUnusedBossKeyItemName14JPNTex,
    gBiggoronsSwordItemNameGERTex,
    // LANGUAGE_FRA
    gDekuStickItemNameFRATex,
    gDekuNutItemNameFRATex,
    gBombItemNameFRATex,
    gFairyBowItemNameFRATex,
    gFireArrowItemNameFRATex,
    gDinsFireItemNameFRATex,
    gFairySlingshotItemNameFRATex,
    gFairyOcarinaItemNameFRATex,
    gOcarinaOfTimeItemNameFRATex,
    gBombchuItemNameFRATex,
    gHookshotItemNameFRATex,
    gLongshotItemNameFRATex,
    gIceArrowItemNameFRATex,
    gFaroresWindItemNameFRATex,
    gBoomerangItemNameFRATex,
    gLensItemNameFRATex,
    gMagicBeansItemNameFRATex,
    gMegatonHammerItemNameFRATex,
    gLightArrowItemNameFRATex,
    gNayrusLoveItemNameFRATex,
    gEmptyBottleItemNameFRATex,
    gRedPotionItemNameFRATex,
    gGreenPotionItemNameFRATex,
    gBluePotionItemNameFRATex,
    gBottledFairyItemNameFRATex,
    gFishItemNameFRATex,
    gFullMilkItemNameFRATex,
    gRutosLetterItemNameFRATex,
    gBlueFireItemNameFRATex,
    gBugItemNameFRATex,
    gBigPoeItemNameFRATex,
    gHalfMilkItemNameFRATex,
    gPoeItemNameFRATex,
    gWeirdEggItemNameFRATex,
    gCuccoItemNameFRATex,
    gZeldasLetterItemNameFRATex,
    gKeatonMaskItemNameFRATex,
    gSkullMaskItemNameFRATex,
    gSpookyMaskItemNameFRATex,
    gBunnyHoodItemNameFRATex,
    gGoronMaskItemNameFRATex,
    gZoraMaskItemNameFRATex,
    gGerudoMaskItemNameFRATex,
    gMaskofTruthItemNameFRATex,
    gSOLDOUTItemNameFRATex,
    gPocketEggItemNameFRATex,
    gPocketCuccoItemNameFRATex,
    gCojiroItemNameFRATex,
    gOddMushroomItemNameFRATex,
    gOddPotionItemNameFRATex,
    gPoachersSawItemNameFRATex,
    gBrokenGoronsSwordItemNameFRATex,
    gPrescriptionItemNameFRATex,
    gEyeBallFrogItemNameFRATex,
    gEyeDropsItemNameFRATex,
    gClaimCheckItemNameFRATex,
    gUnusedWindMedallionItemName3JPNTex,
    gUnusedFireMedallionItemName3JPNTex,
    gUnusedIceMedallionItemName3JPNTex,
    gKokiriSwordItemNameFRATex,
    gMasterSwordItemNameFRATex,
    gGiantsKnifeItemNameFRATex,
    gDekuShieldItemNameFRATex,
    gHylianShieldItemNameFRATex,
    gMirrorShieldItemNameFRATex,
    gKokiriTunicItemNameFRATex,
    gGoronTunicItemNameFRATex,
    gZoraTunicItemNameFRATex,
    gKokiriBootsItemNameFRATex,
    gIronBootsItemNameFRATex,
    gHoverBootsItemNameFRATex,
    gBulletBag30ItemNameFRATex,
    gBulletBag40ItemNameFRATex,
    gBulletBag50ItemNameFRATex,
    gQuiver30ItemNameFRATex,
    gQuiver40ItemNameFRATex,
    gQuiver50ItemNameFRATex,
    gBombBag20ItemNameFRATex,
    gBombBag30ItemNameFRATex,
    gBombBag40ItemNameFRATex,
    gGoronsBraceletItemNameFRATex,
    gSilverGauntletsItemNameFRATex,
    gGoldenGauntletsItemNameFRATex,
    gSilverScaleItemNameFRATex,
    gGoldenScaleItemNameFRATex,
    gBrokenGiantsKnifeItemNameFRATex,
    gUnusedBossKeyItemName15JPNTex,
    gUnusedBossKeyItemName16JPNTex,
    gUnusedBossKeyItemName17JPNTex,
    gUnusedBossKeyItemName18JPNTex,
    gMinuetOfForestItemNameFRATex,
    gBoleroOfFireItemNameFRATex,
    gSerenadeOfWaterItemNameFRATex,
    gRequiemOfSpiritItemNameFRATex,
    gNocturneOfShadowItemNameFRATex,
    gPreludeOfLightItemNameFRATex,
    gZeldasLullabyItemNameFRATex,
    gEponasSongItemNameFRATex,
    gSariasSongItemNameFRATex,
    gSunsSongItemNameFRATex,
    gSongOfTimeItemNameFRATex,
    gSongOfStormsItemNameFRATex,
    gForestMedallionItemNameFRATex,
    gFireMedallionItemNameFRATex,
    gWaterMedallionItemNameFRATex,
    gSpiritMedallionItemNameFRATex,
    gShadowMedallionItemNameFRATex,
    gLightMedallionItemNameFRATex,
    gKokiriEmeraldItemNameFRATex,
    gGoronsRubyItemNameFRATex,
    gZorasSapphireItemNameFRATex,
    gStoneofAgonyItemNameFRATex,
    gGerudosCardItemNameFRATex,
    gGoldSkulltulaItemNameFRATex,
    gHeartContainerItemNameFRATex,
    gUnusedPieceOfHeartItemName3JPNTex,
    gBossKeyItemNameFRATex,
    gCompassItemNameFRATex,
    gDungeonMapItemNameFRATex,
    gUnusedBossKeyItemName19JPNTex,
    gUnusedBossKeyItemName20JPNTex,
    gUnusedBossKeyItemName21JPNTex,
    gBiggoronsSwordItemNameFRATex,
    // LANGUAGE_JPN
    gDekuStickItemNameJPNTex,
    gDekuNutItemNameJPNTex,
    gBombItemNameJPNTex,
    gFairyBowItemNameJPNTex,
    gFireArrowItemNameJPNTex,
    gDinsFireItemNameJPNTex,
    gFairySlingshotItemNameJPNTex,
    gFairyOcarinaItemNameJPNTex,
    gOcarinaOfTimeItemNameJPNTex,
    gBombchuItemNameJPNTex,
    gHookshotItemNameJPNTex,
    gLongshotItemNameJPNTex,
    gIceArrowItemNameJPNTex,
    gFaroresWindItemNameJPNTex,
    gBoomerangItemNameJPNTex,
    gLensItemNameJPNTex,
    gMagicBeansItemNameJPNTex,
    gMegatonHammerItemNameJPNTex,
    gLightArrowItemNameJPNTex,
    gNayrusLoveItemNameJPNTex,
    gEmptyBottleItemNameJPNTex,
    gRedPotionItemNameJPNTex,
    gGreenPotionItemNameJPNTex,
    gBluePotionItemNameJPNTex,
    gBottledFairyItemNameJPNTex,
    gFishItemNameJPNTex,
    gFullMilkItemNameJPNTex,
    gRutosLetterItemNameJPNTex,
    gBlueFireItemNameJPNTex,
    gBugItemNameJPNTex,
    gBigPoeItemNameJPNTex,
    gHalfMilkItemNameJPNTex,
    gPoeItemNameJPNTex,
    gWeirdEggItemNameJPNTex,
    gCuccoItemNameJPNTex,
    gZeldasLetterItemNameJPNTex,
    gKeatonMaskItemNameJPNTex,
    gSkullMaskItemNameJPNTex,
    gSpookyMaskItemNameJPNTex,
    gBunnyHoodItemNameJPNTex,
    gGoronMaskItemNameJPNTex,
    gZoraMaskItemNameJPNTex,
    gGerudoMaskItemNameJPNTex,
    gMaskofTruthItemNameJPNTex,
    gSOLDOUTItemNameJPNTex,
    gPocketEggItemNameJPNTex,
    gPocketCuccoItemNameJPNTex,
    gCojiroItemNameJPNTex,
    gOddMushroomItemNameJPNTex,
    gOddPotionItemNameJPNTex,
    gPoachersSawItemNameJPNTex,
    gBrokenGoronsSwordItemNameJPNTex,
    gPrescriptionItemNameJPNTex,
    gEyeBallFrogItemNameJPNTex,
    gEyeDropsItemNameJPNTex,
    gClaimCheckItemNameJPNTex,
    gUnusedWindMedallionItemName1JPNTex,
    gUnusedFireMedallionItemName1JPNTex,
    gUnusedIceMedallionItemName1JPNTex,
    gKokiriSwordItemNameJPNTex,
    gMasterSwordItemNameJPNTex,
    gGiantsKnifeItemNameJPNTex,
    gDekuShieldItemNameJPNTex,
    gHylianShieldItemNameJPNTex,
    gMirrorShieldItemNameJPNTex,
    gKokiriTunicItemNameJPNTex,
    gGoronTunicItemNameJPNTex,
    gZoraTunicItemNameJPNTex,
    gKokiriBootsItemNameJPNTex,
    gIronBootsItemNameJPNTex,
    gHoverBootsItemNameJPNTex,
    gBulletBag30ItemNameJPNTex,
    gBulletBag40ItemNameJPNTex,
    gBulletBag50ItemNameJPNTex,
    gQuiver30ItemNameJPNTex,
    gQuiver40ItemNameJPNTex,
    gQuiver50ItemNameJPNTex,
    gBombBag20ItemNameJPNTex,
    gBombBag30ItemNameJPNTex,
    gBombBag40ItemNameJPNTex,
    gGoronsBraceletItemNameJPNTex,
    gSilverGauntletsItemNameJPNTex,
    gGoldenGauntletsItemNameJPNTex,
    gSilverScaleItemNameJPNTex,
    gGoldenScaleItemNameJPNTex,
    gBrokenGiantsKnifeItemNameJPNTex,
    gUnusedBossKeyItemName1JPNTex,
    gUnusedBossKeyItemName2JPNTex,
    gUnusedBossKeyItemName3JPNTex,
    gUnusedBossKeyItemName4JPNTex,
    gMinuetOfForestItemNameJPNTex,
    gBoleroOfFireItemNameJPNTex,
    gSerenadeOfWaterItemNameJPNTex,
    gRequiemOfSpiritItemNameJPNTex,
    gNocturneOfShadowItemNameJPNTex,
    gPreludeOfLightItemNameJPNTex,
    gZeldasLullabyItemNameJPNTex,
    gEponasSongItemNameJPNTex,
    gSariasSongItemNameJPNTex,
    gSunsSongItemNameJPNTex,
    gSongOfTimeItemNameJPNTex,
    gSongOfStormsItemNameJPNTex,
    gForestMedallionItemNameJPNTex,
    gFireMedallionItemNameJPNTex,
    gWaterMedallionItemNameJPNTex,
    gSpiritMedallionItemNameJPNTex,
    gShadowMedallionItemNameJPNTex,
    gLightMedallionItemNameJPNTex,
    gKokiriEmeraldItemNameJPNTex,
    gGoronsRubyItemNameJPNTex,
    gZorasSapphireItemNameJPNTex,
    gStoneofAgonyItemNameJPNTex,
    gGerudosCardItemNameJPNTex,
    gGoldSkulltulaItemNameJPNTex,
    gPieceOfHeartItemNameJPNTex,
    gUnusedPieceOfHeartItemName1JPNTex,
    gUnusedBigKeyItemNameJPNTex,
    gCompassItemNameJPNTex,
    gDungeonMapItemNameJPNTex,
    gUnusedBossKeyItemName5JPNTex,
    gUnusedBossKeyItemName6JPNTex,
    gUnusedBossKeyItemName7JPNTex,
    gBiggoronsSwordItemNameJPNTex,
};

// SOH [NTSC] - Fit in JPN textures, resulting in changes to offsets when indexed
static void* mapNameTextures[] = {
    // LANGUAGE_ENG
    /*  0 */ gHauntedWastelandPointNameENGTex,
    /*  1 */ gGerudosFortressPointNameENGTex,
    /*  2 */ gGerudoValleyPointNameENGTex,
    /*  3 */ gHyliaLakesidePointNameENGTex,
    /*  4 */ gLonLonRanchPointNameENGTex,
    /*  5 */ gMarketPointNameENGTex,
    /*  6 */ gHyruleFieldPointNameENGTex,
    /*  7 */ gDeathMountainPointNameENGTex,
    /*  8 */ gKakarikoVillagePointNameENGTex,
    /*  9 */ gLostWoodsPointNameENGTex,
    /* 10 */ gKokiriForestPointNameENGTex,
    /* 11 */ gZorasDomainPointNameENGTex,
    // LANGUAGE_GER
    /*  0 */ gHauntedWastelandPointNameGERTex,
    /*  1 */ gGerudosFortressPointNameGERTex,
    /*  2 */ gGerudoValleyPointNameGERTex,
    /*  3 */ gHyliaLakesidePointNameGERTex,
    /*  4 */ gLonLonRanchPointNameGERTex,
    /*  5 */ gMarketPointNameGERTex,
    /*  6 */ gHyruleFieldPointNameGERTex,
    /*  7 */ gDeathMountainPointNameGERTex,
    /*  8 */ gKakarikoVillagePointNameGERTex,
    /*  9 */ gLostWoodsPointNameGERTex,
    /* 10 */ gKokiriForestPointNameGERTex,
    /* 11 */ gZorasDomainPointNameGERTex,
    // LANGUAGE_FRA
    /*  0 */ gHauntedWastelandPointNameFRATex,
    /*  1 */ gGerudosFortressPointNameFRATex,
    /*  2 */ gGerudoValleyPointNameFRATex,
    /*  3 */ gHyliaLakesidePointNameFRATex,
    /*  4 */ gLonLonRanchPointNameFRATex,
    /*  5 */ gMarketPointNameFRATex,
    /*  6 */ gHyruleFieldPointNameFRATex,
    /*  7 */ gDeathMountainPointNameFRATex,
    /*  8 */ gKakarikoVillagePointNameFRATex,
    /*  9 */ gLostWoodsPointNameFRATex,
    /* 10 */ gKokiriForestPointNameFRATex,
    /* 11 */ gZorasDomainPointNameFRATex,
    // LANGUAGE_JPN
    /*  0 */ gHauntedWastelandPointNameJPNTex,
    /*  1 */ gGerudosFortressPointNameJPNTex,
    /*  2 */ gGerudoValleyPointNameJPNTex,
    /*  3 */ gHyliaLakesidePointNameJPNTex,
    /*  4 */ gLonLonRanchPointNameJPNTex,
    /*  5 */ gMarketPointNameJPNTex,
    /*  6 */ gHyruleFieldPointNameJPNTex,
    /*  7 */ gDeathMountainPointNameJPNTex,
    /*  8 */ gKakarikoVillagePointNameJPNTex,
    /*  9 */ gLostWoodsPointNameJPNTex,
    /* 10 */ gKokiriForestPointNameJPNTex,
    /* 11 */ gZorasDomainPointNameJPNTex,
    // LANGUAGE_ENG
    /*  0 */ gHyruleFieldPositionNameENGTex,
    /*  1 */ gKakarikoVillagePositionNameENGTex,
    /*  2 */ gGraveyardPositionNameENGTex,
    /*  3 */ gZorasRiverPositionNameENGTex,
    /*  4 */ gKokiriForestPositionNameENGTex,
    /*  5 */ gSacredForestMeadowPositionNameENGTex,
    /*  6 */ gLakeHyliaPositionNameENGTex,
    /*  7 */ gZorasDomainPositionNameENGTex,
    /*  8 */ gZorasFountainPositionNameENGTex,
    /*  9 */ gGerudoValleyPositionNameENGTex,
    /* 10 */ gLostWoodsPositionNameENGTex,
    /* 11 */ gDesertColossusPositionNameENGTex,
    /* 12 */ gGerudosFortressPositionNameENGTex,
    /* 13 */ gHauntedWastelandPositionNameENGTex,
    /* 14 */ gMarketPositionNameENGTex,
    /* 15 */ gHyruleCastlePositionNameENGTex,
    /* 16 */ gDeathMountainTrailPositionNameENGTex,
    /* 17 */ gDeathMountainCraterPositionNameENGTex,
    /* 18 */ gGoronCityPositionNameENGTex,
    /* 19 */ gLonLonRanchPositionNameENGTex,
    /* 20 */ gQuestionMarkPositionNameENGTex,
    /* 21 */ gGanonsCastlePositionNameENGTex,
    // LANGUAGE_GER
    /*  0 */ gHyruleFieldPositionNameGERTex,
    /*  1 */ gKakarikoVillagePositionNameGERTex,
    /*  2 */ gGraveyardPositionNameGERTex,
    /*  3 */ gZorasRiverPositionNameGERTex,
    /*  4 */ gKokiriForestPositionNameGERTex,
    /*  5 */ gSacredForestMeadowPositionNameGERTex,
    /*  6 */ gLakeHyliaPositionNameGERTex,
    /*  7 */ gZorasDomainPositionNameGERTex,
    /*  8 */ gZorasFountainPositionNameGERTex,
    /*  9 */ gGerudoValleyPositionNameGERTex,
    /* 10 */ gLostWoodsPositionNameGERTex,
    /* 11 */ gDesertColossusPositionNameGERTex,
    /* 12 */ gGerudosFortressPositionNameGERTex,
    /* 13 */ gHauntedWastelandPositionNameGERTex,
    /* 14 */ gMarketPositionNameGERTex,
    /* 15 */ gHyruleCastlePositionNameGERTex,
    /* 16 */ gDeathMountainTrailPositionNameGERTex,
    /* 17 */ gDeathMountainCraterPositionNameGERTex,
    /* 18 */ gGoronCityPositionNameGERTex,
    /* 19 */ gLonLonRanchPositionNameGERTex,
    /* 20 */ gQuestionMarkPositionNameGERTex,
    /* 21 */ gGanonsCastlePositionNameGERTex,
    // LANGUAGE_FRA
    /*  0 */ gHyruleFieldPositionNameFRATex,
    /*  1 */ gKakarikoVillagePositionNameFRATex,
    /*  2 */ gGraveyardPositionNameFRATex,
    /*  3 */ gZorasRiverPositionNameFRATex,
    /*  4 */ gKokiriForestPositionNameFRATex,
    /*  5 */ gSacredForestMeadowPositionNameFRATex,
    /*  6 */ gLakeHyliaPositionNameFRATex,
    /*  7 */ gZorasDomainPositionNameFRATex,
    /*  8 */ gZorasFountainPositionNameFRATex,
    /*  9 */ gGerudoValleyPositionNameFRATex,
    /* 10 */ gLostWoodsPositionNameFRATex,
    /* 11 */ gDesertColossusPositionNameFRATex,
    /* 12 */ gGerudosFortressPositionNameFRATex,
    /* 13 */ gHauntedWastelandPositionNameFRATex,
    /* 14 */ gMarketPositionNameFRATex,
    /* 15 */ gHyruleCastlePositionNameFRATex,
    /* 16 */ gDeathMountainTrailPositionNameFRATex,
    /* 17 */ gDeathMountainCraterPositionNameFRATex,
    /* 18 */ gGoronCityPositionNameFRATex,
    /* 19 */ gLonLonRanchPositionNameFRATex,
    /* 20 */ gQuestionMarkPositionNameFRATex,
    /* 21 */ gGanonsCastlePositionNameFRATex,
    // LANGUAGE_JPN
    /*  0 */ gHyruleFieldPositionNameJPNTex,
    /*  1 */ gKakarikoVillagePositionNameJPNTex,
    /*  2 */ gGraveyardPositionNameJPNTex,
    /*  3 */ gZorasRiverPositionNameJPNTex,
    /*  4 */ gKokiriForestPositionNameJPNTex,
    /*  5 */ gSacredForestMeadowPositionNameJPNTex,
    /*  6 */ gLakeHyliaPositionNameJPNTex,
    /*  7 */ gZorasDomainPositionNameJPNTex,
    /*  8 */ gZorasFountainPositionNameJPNTex,
    /*  9 */ gGerudoValleyPositionNameJPNTex,
    /* 10 */ gLostWoodsPositionNameJPNTex,
    /* 11 */ gDesertColossusPositionNameJPNTex,
    /* 12 */ gGerudosFortressPositionNameJPNTex,
    /* 13 */ gHauntedWastelandPositionNameJPNTex,
    /* 14 */ gMarketPositionNameJPNTex,
    /* 15 */ gHyruleCastlePositionNameJPNTex,
    /* 16 */ gDeathMountainTrailPositionNameJPNTex,
    /* 17 */ gDeathMountainCraterPositionNameJPNTex,
    /* 18 */ gGoronCityPositionNameJPNTex,
    /* 19 */ gLonLonRanchPositionNameJPNTex,
    /* 20 */ gQuestionMarkPositionNameJPNTex,
    /* 21 */ gGanonsCastlePositionNameJPNTex,
};

s16 D_8082AAEC[] = {
    32, 112, 32, 48, 32, 32, 32, 48, 32, 64, 32, 48, 48, 48, 48, 64, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 80, 64,
};

s16 D_8082AB2C[] = {
    24, 72, 13, 22, 19, 20, 19, 27, 14, 26, 22, 21, 49, 32, 45, 60, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 16, 32, 8,
};

static u8 D_8082AB6C[][ARRAY_COUNT(gSaveContext.buttonStatus)] = {
    { BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED,
      BTN_DISABLED },
    { BTN_ENABLED, BTN_ENABLED, BTN_ENABLED, BTN_ENABLED, BTN_DISABLED, BTN_ENABLED, BTN_ENABLED, BTN_ENABLED,
      BTN_ENABLED },
    { BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED,
      BTN_DISABLED },
    { BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED,
      BTN_DISABLED },
    { BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED, BTN_ENABLED, BTN_DISABLED, BTN_DISABLED, BTN_DISABLED,
      BTN_DISABLED },
    { BTN_ENABLED, BTN_ENABLED, BTN_ENABLED, BTN_ENABLED, BTN_DISABLED, BTN_ENABLED, BTN_ENABLED, BTN_ENABLED,
      BTN_ENABLED },
};

static s16 D_8082AB8C = 0;
static s16 D_8082AB90 = 0;
static s16 D_8082AB94 = 0;
static s16 D_8082AB98 = 255;

static s16 D_8082AB9C = 255;
static s16 D_8082ABA0 = 0;
static s16 D_8082ABA4 = 0;

static s16 sInDungeonScene = false;

static f32 D_8082ABAC[] = {
    -4.0f, 4.0f, 4.0f, 4.0f, 4.0f, -4.0f, -4.0f, -4.0f,
};

static f32 D_8082ABCC[] = {
    -4.0f, -4.0f, -4.0f, 4.0f, 4.0f, 4.0f, 4.0f, -4.0f,
};

static u16 D_8082ABEC[] = {
    PAUSE_MAP, PAUSE_EQUIP, PAUSE_QUEST, PAUSE_ITEM, PAUSE_EQUIP, PAUSE_MAP, PAUSE_ITEM, PAUSE_QUEST,
};

u8 gSlotAgeReqs[] = {
    AGE_REQ_CHILD, // SLOT_DEKU_STICK
    AGE_REQ_NONE,  // SLOT_DEKU_NUT
    AGE_REQ_NONE,  // SLOT_BOMB
    AGE_REQ_ADULT, // SLOT_BOW
    AGE_REQ_ADULT, // SLOT_ARROW_FIRE
    AGE_REQ_NONE,  // SLOT_DINS_FIRE
    AGE_REQ_CHILD, // SLOT_SLINGSHOT
    AGE_REQ_NONE,  // SLOT_OCARINA
    AGE_REQ_NONE,  // SLOT_BOMBCHU
    AGE_REQ_ADULT, // SLOT_HOOKSHOT
    AGE_REQ_ADULT, // SLOT_ARROW_ICE
    AGE_REQ_NONE,  // SLOT_FARORES_WIND
    AGE_REQ_CHILD, // SLOT_BOOMERANG
    AGE_REQ_NONE,  // SLOT_LENS_OF_TRUTH
    AGE_REQ_CHILD, // SLOT_MAGIC_BEAN
    AGE_REQ_ADULT, // SLOT_HAMMER
    AGE_REQ_ADULT, // SLOT_ARROW_LIGHT
    AGE_REQ_NONE,  // SLOT_NAYRUS_LOVE
    AGE_REQ_NONE,  // SLOT_BOTTLE_1
    AGE_REQ_NONE,  // SLOT_BOTTLE_2
    AGE_REQ_NONE,  // SLOT_BOTTLE_3
    AGE_REQ_NONE,  // SLOT_BOTTLE_4
    AGE_REQ_ADULT, // SLOT_TRADE_ADULT
    AGE_REQ_CHILD, // SLOT_TRADE_CHILD
};

u8 gEquipAgeReqs[][4] = {
    {
        AGE_REQ_ADULT, // 0 UPG_QUIVER
        AGE_REQ_CHILD, // EQUIP_TYPE_SWORD EQUIP_VALUE_SWORD_KOKIRI
        AGE_REQ_ADULT, // EQUIP_TYPE_SWORD EQUIP_VALUE_SWORD_MASTER
        AGE_REQ_ADULT  // EQUIP_TYPE_SWORD EQUIP_VALUE_SWORD_BIGGORON
    },
    {
        AGE_REQ_NONE,  // 0 UPG_BOMB_BAG
        AGE_REQ_CHILD, // EQUIP_TYPE_SHIELD EQUIP_VALUE_SHIELD_DEKU
        AGE_REQ_NONE,  // EQUIP_TYPE_SHIELD EQUIP_VALUE_SHIELD_HYLIAN
        AGE_REQ_ADULT  // EQUIP_TYPE_SHIELD EQUIP_VALUE_SHIELD_MIRROR
    },
    {
        AGE_REQ_ADULT, // 0 UPG_STRENGTH
        AGE_REQ_NONE,  // EQUIP_TYPE_TUNIC EQUIP_VALUE_TUNIC_KOKIRI
        AGE_REQ_ADULT, // EQUIP_TYPE_TUNIC EQUIP_VALUE_TUNIC_GORON
        AGE_REQ_ADULT  // EQUIP_TYPE_TUNIC EQUIP_VALUE_TUNIC_ZORA
    },
    {
        AGE_REQ_NONE,  // 0 UPG_SCALE
        AGE_REQ_NONE,  // EQUIP_TYPE_BOOTS EQUIP_VALUE_BOOTS_KOKIRI
        AGE_REQ_ADULT, // EQUIP_TYPE_BOOTS EQUIP_VALUE_BOOTS_IRON
        AGE_REQ_ADULT  // EQUIP_TYPE_BOOTS EQUIP_VALUE_BOOTS_HOVER
    },

};

u8 gItemAgeReqs[ITEM_NONE] = {
    AGE_REQ_CHILD, // ITEM_DEKU_STICK
    AGE_REQ_NONE,  // ITEM_DEKU_NUT
    AGE_REQ_NONE,  // ITEM_BOMB
    AGE_REQ_ADULT, // ITEM_BOW
    AGE_REQ_ADULT, // ITEM_ARROW_FIRE
    AGE_REQ_NONE,  // ITEM_DINS_FIRE
    AGE_REQ_CHILD, // ITEM_SLINGSHOT
    AGE_REQ_NONE,  // ITEM_OCARINA_FAIRY
    AGE_REQ_NONE,  // ITEM_OCARINA_OF_TIME
    AGE_REQ_NONE,  // ITEM_BOMBCHU
    AGE_REQ_ADULT, // ITEM_HOOKSHOT
    AGE_REQ_ADULT, // ITEM_LONGSHOT
    AGE_REQ_ADULT, // ITEM_ARROW_ICE
    AGE_REQ_NONE,  // ITEM_FARORES_WIND
    AGE_REQ_CHILD, // ITEM_BOOMERANG
    AGE_REQ_NONE,  // ITEM_LENS_OF_TRUTH
    AGE_REQ_CHILD, // ITEM_MAGIC_BEAN
    AGE_REQ_ADULT, // ITEM_HAMMER
    AGE_REQ_ADULT, // ITEM_ARROW_LIGHT
    AGE_REQ_NONE,  // ITEM_NAYRUS_LOVE
    AGE_REQ_NONE,  // ITEM_BOTTLE_EMPTY
    AGE_REQ_NONE,  // ITEM_BOTTLE_POTION_RED
    AGE_REQ_NONE,  // ITEM_BOTTLE_POTION_GREEN
    AGE_REQ_NONE,  // ITEM_BOTTLE_POTION_BLUE
    AGE_REQ_NONE,  // ITEM_BOTTLE_FAIRY
    AGE_REQ_NONE,  // ITEM_BOTTLE_FISH
    AGE_REQ_NONE,  // ITEM_BOTTLE_MILK_FULL
    AGE_REQ_NONE,  // ITEM_BOTTLE_RUTOS_LETTER
    AGE_REQ_NONE,  // ITEM_BOTTLE_BLUE_FIRE
    AGE_REQ_NONE,  // ITEM_BOTTLE_BUG
    AGE_REQ_NONE,  // ITEM_BOTTLE_BIG_POE
    AGE_REQ_NONE,  // ITEM_BOTTLE_MILK_HALF
    AGE_REQ_NONE,  // ITEM_BOTTLE_POE
    AGE_REQ_CHILD, // ITEM_WEIRD_EGG
    AGE_REQ_CHILD, // ITEM_CHICKEN
    AGE_REQ_CHILD, // ITEM_ZELDAS_LETTER
    AGE_REQ_CHILD, // ITEM_MASK_KEATON
    AGE_REQ_CHILD, // ITEM_MASK_SKULL
    AGE_REQ_CHILD, // ITEM_MASK_SPOOKY
    AGE_REQ_CHILD, // ITEM_MASK_BUNNY_HOOD
    AGE_REQ_CHILD, // ITEM_MASK_GORON
    AGE_REQ_CHILD, // ITEM_MASK_ZORA
    AGE_REQ_CHILD, // ITEM_MASK_GERUDO
    AGE_REQ_CHILD, // ITEM_MASK_TRUTH
    AGE_REQ_CHILD, // ITEM_SOLD_OUT
    AGE_REQ_ADULT, // ITEM_POCKET_EGG
    AGE_REQ_ADULT, // ITEM_POCKET_CUCCO
    AGE_REQ_ADULT, // ITEM_COJIRO
    AGE_REQ_ADULT, // ITEM_ODD_MUSHROOM
    AGE_REQ_ADULT, // ITEM_ODD_POTION
    AGE_REQ_ADULT, // ITEM_POACHERS_SAW
    AGE_REQ_ADULT, // ITEM_BROKEN_GORONS_SWORD
    AGE_REQ_ADULT, // ITEM_PRESCRIPTION
    AGE_REQ_ADULT, // ITEM_EYEBALL_FROG
    AGE_REQ_ADULT, // ITEM_EYE_DROPS
    AGE_REQ_ADULT, // ITEM_CLAIM_CHECK
    AGE_REQ_ADULT, // ITEM_BOW_FIRE
    AGE_REQ_ADULT, // ITEM_BOW_ICE
    AGE_REQ_ADULT, // ITEM_BOW_LIGHT
    AGE_REQ_CHILD, // ITEM_SWORD_KOKIRI
    AGE_REQ_ADULT, // ITEM_SWORD_MASTER
    AGE_REQ_ADULT, // ITEM_SWORD_BIGGORON
    AGE_REQ_CHILD, // ITEM_SHIELD_DEKU
    AGE_REQ_NONE,  // ITEM_SHIELD_HYLIAN
    AGE_REQ_ADULT, // ITEM_SHIELD_MIRROR
    AGE_REQ_NONE,  // ITEM_TUNIC_KOKIRI
    AGE_REQ_ADULT, // ITEM_TUNIC_GORON
    AGE_REQ_ADULT, // ITEM_TUNIC_ZORA
    AGE_REQ_NONE,  // ITEM_BOOTS_KOKIRI
    AGE_REQ_ADULT, // ITEM_BOOTS_IRON
    AGE_REQ_ADULT, // ITEM_BOOTS_HOVER
    AGE_REQ_CHILD, // ITEM_BULLET_BAG_30
    AGE_REQ_CHILD, // ITEM_BULLET_BAG_40
    AGE_REQ_CHILD, // ITEM_BULLET_BAG_50
    AGE_REQ_ADULT, // ITEM_QUIVER_30
    AGE_REQ_ADULT, // ITEM_QUIVER_40
    AGE_REQ_ADULT, // ITEM_QUIVER_50
    AGE_REQ_NONE,  // ITEM_BOMB_BAG_20
    AGE_REQ_NONE,  // ITEM_BOMB_BAG_30
    AGE_REQ_NONE,  // ITEM_BOMB_BAG_40
    AGE_REQ_CHILD, // ITEM_STRENGTH_GORONS_BRACELET
    AGE_REQ_ADULT, // ITEM_STRENGTH_SILVER_GAUNTLETS
    AGE_REQ_ADULT, // ITEM_STRENGTH_GOLD_GAUNTLETS
    AGE_REQ_NONE,  // ITEM_SCALE_SILVER
    AGE_REQ_NONE,  // ITEM_SCALE_GOLDEN
    AGE_REQ_ADULT, // ITEM_GIANTS_KNIFE
};

u8 gAreaGsFlags[] = {
    0x0F, 0x1F, 0x0F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x07, 0x07, 0x03,
    0x0F, 0x07, 0x0F, 0x0F, 0xFF, 0xFF, 0xFF, 0x1F, 0x0F, 0x03, 0x0F,
};

static void* sCursorTexs[] = {
    gPauseMenuCursorTopLeftTex,
    gPauseMenuCursorTopRightTex,
    gPauseMenuCursorBottomLeftTex,
    gPauseMenuCursorBottomRightTex,
};

static Color_RGB8 sCursorColors[3] = {
    { 255, 255, 255 },
    { 255, 255, 0 },
    { 0, 50, 255 },
};

const Color_RGB8 Cursor_ABTN_ori = { 0, 255, 50 };
const Color_RGB8 Cursor_ABTNN64_ori = { 0, 50, 255 };
const Color_RGB8 Cursor_CBTN_ori = { 255, 255, 0 };
const Color_RGB8 Cursor_StartBTN_ori = { 255, 255, 255 };
Color_RGB8 Cursor_ABTN;
Color_RGB8 Cursor_CBTN;

static void* sSavePromptTexs[] = {
    gPauseSavePromptENGTex,
    gPauseSavePromptGERTex,
    gPauseSavePromptFRATex,
    gPauseSavePromptJPNTex,
};

static void* sSaveConfirmationTexs[] = {
    gPauseSaveConfirmationENGTex,
    gPauseSaveConfirmationGERTex,
    gPauseSaveConfirmationFRATex,
    gPauseSaveConfirmationJPNTex,
};

static void* sContinuePromptTexs[] = {
    gContinuePlayingENGTex,
    gContinuePlayingGERTex,
    gContinuePlayingFRATex,
    gContinuePlayingJPNTex,
};

static void* sPromptChoiceTexs[][2] = {
    { gPauseYesENGTex, gPauseNoENGTex },
    { gPauseYesGERTex, gPauseNoGERTex },
    { gPauseYesFRATex, gPauseNoFRATex },
    { gPauseYesJPNTex, gPauseNoJPNTex },
};

static u8 sButtonStatusSave[ARRAY_COUNT(gSaveContext.buttonStatus)];
static bool sGlassPromptOnly = false; // Glass save prompt: DrawPages draws only the prompt
static PreRender sPlayerPreRender;

// Tabbed menu: frames the opening is held (state 5) before the menu becomes interactive
#define TAB_OPEN_HOLD_FRAMES 6
static s32 sTabOpenHold = 0;

// The Map and System tabs share the PAUSE_MAP page. This flag is the only
// thing that separates them: true = System (sidebar + Control List panel,
// no map drawn), false = Map (sidebar + full map). It persists across pause
// sessions, so the pause reopens on the view the player last used. External
// open paths (e.g. an "Open Map" shortcut) can force a view through
// KaleidoScope_SetPauseMapSystemView below.
static bool sPauseMapShowSystem = true;

void KaleidoScope_SetPauseMapSystemView(bool systemView) {
    sPauseMapShowSystem = systemView;
}

static bool KaleidoScope_IsSystemView(PauseContext* pauseCtx) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && pauseCtx->pageIndex == PAUSE_MAP &&
           sPauseMapShowSystem;
}
static void* sPreRenderCvg;

// The renderer treats an odd texture address as an N64 segmented address and resolves it through the
// segment table before checking for the "__OTR__" signature. A null, low, or odd pointer handed over
// from the pause menu can therefore become a wild address inside the renderer instead of a harmless
// missing texture. Keep every pause texture/segment base on the even, plausible-pointer side of that
// convention; OTR asset strings are already declared with ALIGN_ASSET(2), and the raw label/font
// textures below are explicitly aligned for the same reason.
static u8 sPauseSegmentDummy[64] __attribute__((aligned(16)));

static s32 KaleidoScope_SafeLanguage(void) {
    return (gSaveContext.language < LANGUAGE_MAX) ? gSaveContext.language : LANGUAGE_ENG;
}

static bool KaleidoScope_TexturePointerUsable(const void* texture) {
    uintptr_t address = (uintptr_t)texture;

    return (address >= 0x10000) && ((address & 1) == 0);
}

// Frame-arena vertex pointers (Graph_Alloc in KaleidoScope_InitVertices) are only
// valid for the frame that allocated them. The standalone Glass pause skips
// InitVertices except on the Map page / save prompt, so on a fresh Glass open
// these fields still hold whatever the PauseContext was filled with (observed
// 0xabababababababab) and the vanilla state-6 update wrote through cursorVtx.
// Every Vtx dereference outside the allocating draw must pass this check, the
// pointers are nulled on pause open, and the Glass draw nulls them again after
// use so a stale arena address is never written on the next frame.
// Glass frames skip InitVertices, so pause vertex pointers may be stale.
bool KaleidoScope_PauseVtxUsable(const void* vtx) {
    return KaleidoScope_TexturePointerUsable(vtx);
}

static void KaleidoScope_ClearPauseVtxPointers(PauseContext* pauseCtx) {
    pauseCtx->itemPageVtx = NULL;
    pauseCtx->equipPageVtx = NULL;
    pauseCtx->mapPageVtx = NULL;
    pauseCtx->questPageVtx = NULL;
    pauseCtx->infoPanelVtx = NULL;
    pauseCtx->itemVtx = NULL;
    pauseCtx->equipVtx = NULL;
    pauseCtx->questVtx = NULL;
    pauseCtx->cursorVtx = NULL;
    pauseCtx->saveVtx = NULL;
}

static bool KaleidoScope_NameTextureReady(const u8* texture) {
    return KaleidoScope_TexturePointerUsable(texture) && (texture[0] != '\0');
}

static void* KaleidoScope_SegmentBaseOrDummy(void* segment) {
    return KaleidoScope_TexturePointerUsable(segment) ? segment : (void*)sPauseSegmentDummy;
}

static void KaleidoScope_CopyNameTexture(u8* destination, const char* textureName) {
    if (!KaleidoScope_TexturePointerUsable(destination)) {
        return;
    }
    if (!KaleidoScope_TexturePointerUsable(textureName) || (textureName[0] == '\0')) {
        destination[0] = '\0';
        return;
    }
    memcpy(destination, textureName, strlen(textureName) + 1);
}

void KaleidoScope_ProcessPlayerPreRender(void) {
    PreRender_Calc(&sPlayerPreRender);
    PreRender_Destroy(&sPlayerPreRender);
}

Gfx* KaleidoScope_QuadTextureIA4(Gfx* gfx, void* texture, s16 width, s16 height, u16 point) {
    if (!KaleidoScope_TexturePointerUsable(texture) || (((const u8*)texture)[0] == '\0') || (width <= 0) ||
        (height <= 0)) {
        return gfx;
    }
    gDPLoadTextureBlock_4b(gfx++, texture, G_IM_FMT_IA, width, height, 0, G_TX_NOMIRROR | G_TX_WRAP,
                           G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gSP1Quadrangle(gfx++, point, point + 2, point + 3, point + 1, 0);

    return gfx;
}

Gfx* KaleidoScope_QuadTextureIA8(Gfx* gfx, void* texture, s16 width, s16 height, u16 point) {
    u8 mirrorMode;

    if (!KaleidoScope_TexturePointerUsable(texture) || (((const u8*)texture)[0] == '\0') || (width <= 0) ||
        (height <= 0)) {
        return gfx;
    }
    mirrorMode = CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0) ? G_TX_MIRROR : G_TX_NOMIRROR;
    gDPLoadTextureBlock(gfx++, texture, G_IM_FMT_IA, G_IM_SIZ_8b, width, height, 0, mirrorMode | G_TX_WRAP,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gSP1Quadrangle(gfx++, point, point + 2, point + 3, point + 1, 0);

    return gfx;
}

void KaleidoScope_OverridePalIndexCI4(u8* texture, s32 size, s32 targetIndex, s32 newIndex) {
    s32 i;

    targetIndex &= 0xF;
    newIndex &= 0xF;

    if ((size == 0) || (targetIndex == newIndex) || (texture == NULL)) {
        return;
    }

    for (i = 0; i < size; i++) {
        s32 index1;
        s32 index2;

        index1 = index2 = texture[i];

        index1 = (index1 >> 4) & 0xF;
        index2 = index2 & 0xF;

        if (index1 == targetIndex) {
            index1 = newIndex;
        }

        if (index2 == targetIndex) {
            index2 = newIndex;
        }

        texture[i] = (index1 << 4) | index2;
    }
}

void KaleidoScope_MoveCursorToSpecialPos(PlayState* play, u16 specialPos) {
    PauseContext* pauseCtx = &play->pauseCtx;

    pauseCtx->cursorSpecialPos = specialPos;
    pauseCtx->pageSwitchTimer = 0;

    Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultReverb);
}

void KaleidoScope_DrawQuadTextureRGBA32(GraphicsContext* gfxCtx, void* texture, u16 width, u16 height, u16 point) {
    if (!KaleidoScope_TexturePointerUsable(texture) || (width == 0) || (height == 0)) {
        return;
    }

    OPEN_DISPS(gfxCtx);

    gDPLoadTextureBlock(POLY_OPA_DISP++, texture, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, height, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
    gSP1Quadrangle(POLY_OPA_DISP++, point, point + 2, point + 3, point + 1, 0);

    CLOSE_DISPS(gfxCtx);
}

void KaleidoScope_SetDefaultCursor(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s16 s;
    s16 i;
    KaleidoScope_ResetItemCycling();

    switch (pauseCtx->pageIndex) {
        case PAUSE_ITEM:
            s = pauseCtx->cursorSlot[PAUSE_ITEM];
            if (s < 0 || s >= 24) {
                s = pauseCtx->cursorSlot[PAUSE_ITEM] = 0;
            }
            if (gSaveContext.inventory.items[s] != ITEM_NONE) {
                pauseCtx->cursorItem[PAUSE_ITEM] = gSaveContext.inventory.items[s];
            } else {
                i = (s + 1) % 24;
                while (true) {
                    if (gSaveContext.inventory.items[i] != ITEM_NONE) {
                        break;
                    }
                    i++;
                    if (i >= 24) {
                        i = 0;
                    }
                    if (i == s) {
                        pauseCtx->cursorItem[PAUSE_ITEM] = pauseCtx->namedItem = PAUSE_ITEM_NONE;
                        return;
                    }
                }
                pauseCtx->cursorItem[PAUSE_ITEM] = gSaveContext.inventory.items[i];
                pauseCtx->cursorSlot[PAUSE_ITEM] = i;
            }
            break;
        case PAUSE_MAP:
        case PAUSE_QUEST:
        case PAUSE_EQUIP:
            break;
    }
}

void KaleidoScope_SwitchPage(PauseContext* pauseCtx, u8 pt) {
    pauseCtx->unk_1E4 = 1;
    pauseCtx->unk_1EA = 0;

    if (!pt) {
        pauseCtx->mode = pauseCtx->pageIndex * 2 + 1;
        Audio_PlaySfxGeneral(NA_SE_SY_WIN_SCROLL_LEFT, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_RIGHT;
    } else {
        pauseCtx->mode = pauseCtx->pageIndex * 2;
        Audio_PlaySfxGeneral(NA_SE_SY_WIN_SCROLL_RIGHT, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT;
    }

    for (int buttonIndex = 1; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
        gSaveContext.buttonStatus[buttonIndex] = D_8082AB6C[pauseCtx->pageIndex + pt][buttonIndex];
    }

    if ((CVarGetInteger(CVAR_ENHANCEMENT("AssignableTunicsAndBoots"), 0) != 0) &&
        (D_8082ABEC[pauseCtx->mode] == PAUSE_EQUIP)) {
        gSaveContext.buttonStatus[1] = BTN_ENABLED;
        gSaveContext.buttonStatus[2] = BTN_ENABLED;
        gSaveContext.buttonStatus[3] = BTN_ENABLED;
        // A-Button is already enabled
        gSaveContext.buttonStatus[5] = BTN_ENABLED;
        gSaveContext.buttonStatus[6] = BTN_ENABLED;
        gSaveContext.buttonStatus[7] = BTN_ENABLED;
        gSaveContext.buttonStatus[8] = BTN_ENABLED;
    }

    // Landing on the shared Map/System page: stepping forward (Items -> Map)
    // shows the map, stepping back (Collection -> System) shows System.
    if (D_8082ABEC[pauseCtx->mode & 7] == PAUSE_MAP &&
        CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0) {
        sPauseMapShowSystem = (pt == 0);
    }

    osSyncPrintf("kscope->kscp_pos+pt = %d\n", pauseCtx->pageIndex + pt);
    LUSLOG_INFO("Pause page switch: from=%d pt=%d mode=%d dest=%d state=%d cursorSpecial=%d",
                (int)pauseCtx->pageIndex, (int)pt, (int)pauseCtx->mode, (int)D_8082ABEC[pauseCtx->mode & 7],
                (int)pauseCtx->state, (int)pauseCtx->cursorSpecialPos);

    gSaveContext.hudVisibilityMode = 0;
    Interface_ChangeHudVisibilityMode(50);

    KaleidoScope_ResetItemCycling();
}

void KaleidoScope_HandlePageToggles(PauseContext* pauseCtx, Input* input) {
    s16 Debug_BTN = BTN_L;
    s16 PageLeft_BTN = BTN_Z;

    if (KaleidoScope_GlassEnabled()) {
        // Glass owns its sub-views: no page change under Journal/Settings/
        // panel/picker. Its tabs are flanked by drawn L/R chips, so L/R are
        // the page keys here; Z stays free (Collection songs toggle) instead
        // of also switching page on the same press.
        if (KaleidoScope_GlassBlocksPageToggle()) {
            return;
        }
        if (CHECK_BTN_ALL(input->press.button, BTN_R)) {
            KaleidoScope_SwitchPage(pauseCtx, 2);
        } else if (CHECK_BTN_ALL(input->press.button, BTN_L)) {
            KaleidoScope_SwitchPage(pauseCtx, 0);
        }
        return;
    }
    if (CVarGetInteger(CVAR_ENHANCEMENT("NGCKaleidoSwitcher"), 0) != 0) {
        Debug_BTN = BTN_Z;
        PageLeft_BTN = BTN_L;
    }

    if (CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugEnabled"), 0) && (pauseCtx->debugState == 0) &&
        CHECK_BTN_ALL(input->press.button, Debug_BTN)) {
        pauseCtx->debugState = 1;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_R)) {
        // Tab order ... Items, Map, System, Collection ...: R on the Map view
        // steps to System first instead of jumping straight to Collection.
        if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && pauseCtx->pageIndex == PAUSE_MAP &&
            !sPauseMapShowSystem) {
            sPauseMapShowSystem = true;
            pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT; // sidebar focus
            Audio_PlaySfxGeneral(NA_SE_SY_WIN_SCROLL_RIGHT, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            return;
        }
        KaleidoScope_SwitchPage(pauseCtx, 2);
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, PageLeft_BTN)) {
        if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && pauseCtx->pageIndex == PAUSE_MAP &&
            sPauseMapShowSystem) {
            sPauseMapShowSystem = false;
            pauseCtx->cursorSpecialPos = 0; // back to the map cursor
            Audio_PlaySfxGeneral(NA_SE_SY_WIN_SCROLL_LEFT, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            return;
        }
        KaleidoScope_SwitchPage(pauseCtx, 0);
        return;
    }

    bool dpad = CVarGetInteger(CVAR_SETTING("DPadOnPause"), 0);
    if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) {
        if ((pauseCtx->stickRelX < -30) || (dpad && CHECK_BTN_ALL(input->cur.button, BTN_DLEFT))) {
            pauseCtx->pageSwitchTimer++;
            if ((pauseCtx->pageSwitchTimer >= 10) || (pauseCtx->pageSwitchTimer == 0)) {
                KaleidoScope_SwitchPage(pauseCtx, 0);
            }
        } else {
            pauseCtx->pageSwitchTimer = -1;
        }
    } else if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_RIGHT) {
        if ((pauseCtx->stickRelX > 30) || (dpad && CHECK_BTN_ALL(input->cur.button, BTN_DRIGHT))) {
            pauseCtx->pageSwitchTimer++;
            if ((pauseCtx->pageSwitchTimer >= 10) || (pauseCtx->pageSwitchTimer == 0)) {
                KaleidoScope_SwitchPage(pauseCtx, 2);
            }
        } else {
            pauseCtx->pageSwitchTimer = -1;
        }
    }
}

static bool KaleidoScope_IsTabbedMapPage(PauseContext* pauseCtx);

void KaleidoScope_DrawCursor(PlayState* play, u16 pageIndex) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u16 temp;

    // Map tab in tabbed mode: with focus on the sidebar (cursor on the left "special point") the map cursor is not drawn
    if (pageIndex == PAUSE_MAP && KaleidoScope_IsTabbedMapPage(pauseCtx) &&
        pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) {
        return;
    }
    if (!KaleidoScope_PauseVtxUsable(pauseCtx->cursorVtx)) {
        return; // Glass without InitVertices this frame: no cursor vertices exist
    }

    OPEN_DISPS(play->state.gfxCtx);

    temp = pauseCtx->unk_1E4;

    if (CVarGetInteger(CVAR_COSMETIC("HUD.AButton.Changed"), 0)) {
        sCursorColors[2] = CVarGetColor24(CVAR_COSMETIC("HUD.AButton.Value"), sCursorColors[2]);
    } else if (CVarGetInteger(CVAR_COSMETIC("DefaultColorScheme"), COLORSCHEME_N64) == COLORSCHEME_GAMECUBE) {
        sCursorColors[2] = (Color_RGB8){ 0, 255, 50 };
    }

    if (CVarGetInteger(CVAR_COSMETIC("HUD.CButtons.Changed"), 0)) {
        sCursorColors[1] = CVarGetColor24(CVAR_COSMETIC("HUD.CButtons.Value"), sCursorColors[1]);
    }

    if ((((pauseCtx->unk_1E4 == 0) || (temp == 8)) && (pauseCtx->state == 6)) ||
        ((pauseCtx->pageIndex == PAUSE_QUEST) && ((temp < 3) || (temp == 5) || (temp == 8)))) {

        if (pauseCtx->pageIndex == pageIndex) {
            s16 i;
            s16 j;

            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                              PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
            {
                s32 colorIndex = pauseCtx->cursorColorSet >> 2;

                if (colorIndex < 0 || colorIndex > 2) {
                    colorIndex = 0;
                }
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sCursorColors[colorIndex].r, sCursorColors[colorIndex].g,
                                sCursorColors[colorIndex].b, 255);
            }
            gDPSetEnvColor(POLY_OPA_DISP++, D_8082AB8C, D_8082AB90, D_8082AB94, 255);
            gSPVertex(POLY_OPA_DISP++, pauseCtx->cursorVtx, 16, 0);

            for (i = j = 0; i < 4; i++, j += 4) {
                gDPLoadTextureBlock_4b(POLY_OPA_DISP++, sCursorTexs[i], G_IM_FMT_IA, 16, 16, 0,
                                       G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                       G_TX_NOLOD, G_TX_NOLOD);
                gSP1Quadrangle(POLY_OPA_DISP++, j, j + 2, j + 3, j + 1, 0);
            }
        }

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

Gfx* KaleidoScope_DrawPageSections(Gfx* gfx, Vtx* vertices, void** textures) {
    s32 i;
    s32 j;

    if (!KaleidoScope_TexturePointerUsable(vertices) || !KaleidoScope_TexturePointerUsable(textures)) {
        return gfx;
    }

    gSPVertex(gfx++, vertices, 32, 0);

    i = 0;
    j = 0;
    while (j < 32) {
        gDPPipeSync(gfx++);
        if (KaleidoScope_TexturePointerUsable(textures[i]) && (((const u8*)textures[i])[0] != '\0')) {
            gDPLoadTextureBlock(gfx++, textures[i], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(gfx++, j, j + 2, j + 3, j + 1, 0);
        }

        j += 4;
        i++;
    }

    gSPVertex(gfx++, vertices + 32, 28, 0);

    j = 0;
    while (j < 28) {
        gDPPipeSync(gfx++);
        if (KaleidoScope_TexturePointerUsable(textures[i]) && (((const u8*)textures[i])[0] != '\0')) {
            gDPLoadTextureBlock(gfx++, textures[i], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0, G_TX_NOMIRROR | G_TX_WRAP,
                                G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(gfx++, j, j + 2, j + 3, j + 1, 0);
        }

        j += 4;
        i++;
    }

    return gfx;
}

// ---------------------------------------------------------------------------------------------------------------
// Tabbed menu, item page: the grid moves to the left and the right side becomes a detail panel.
// Adjustable constants (screen units, 320x240):
//   ITEM_PAGE_SHIFT_X       grid shift to the left
//   ITEM_PAGE_SHIFT_INFO_X  the same shift in the info panel coordinates (L/R arrows), which draws
//                           at a scale of ~0.758 relative to the screen
//   ITEM_DETAIL_X           left border of the right panel
// ---------------------------------------------------------------------------------------------------------------
#define ITEM_PAGE_SHIFT_X 64.0f
#define ITEM_PAGE_SHIFT_INFO_X 84
// Page model scale applied after the shift translate in DrawPages. The shift is therefore in world
// units (not scaled by this), which the touch hit-test must account for separately.
#define ITEM_PAGE_SCALE 0.78f

// Table of item menu slot positions (defined in z_kaleido_item.c).
extern s16 gKaleidoItemSlotLayout[24][2];
extern s16 KaleidoScope_GetItemSlotIconSize(s16 slot);
extern s16 KaleidoScope_GetItemSlotFrameRight(s16 slot);
extern s16 KaleidoScope_GetItemSlotFrameBottom(s16 slot);
#define ITEM_DETAIL_X 236

// Equipment tab layout in the tabbed menu (defined in z_kaleido_equipment.c)
extern bool KaleidoScope_IsTabbedEquipPage(PauseContext* pauseCtx);
extern bool KaleidoScope_IsTabbedQuestPage(PauseContext* pauseCtx);
extern bool KaleidoScope_GetQuestSlotCenterQ(s16 slot, s32* xq, s32* yq, s16* ring);
extern bool KaleidoScope_IsQuestSlotOwned(s16 slot);
extern u16 KaleidoScope_GetQuestSlotCursorItem(s16 slot);
extern void KaleidoScope_SetQuestTabbedVertices(PauseContext* pauseCtx);
extern void KaleidoScope_GetEquipSlotCenter(s16 slot, s16* x, s16* y);
extern s16 KaleidoScope_GetEquipIconSize(void);
extern s16 KaleidoScope_GetEquipSlotIconSize(s16 slot);
extern void KaleidoScope_GetEquipOvalRect(s16* cx, s16* cy, s16* hw, s16* hh);
extern void KaleidoScope_GetEquipLinkImagePos(s16* x, s16* top);
extern s16 KaleidoScope_GetEquipArrowShiftInfo(bool right);

// 1 = hides the "L"/"R" icons of the page arrows on the Equipment tab (as already done on the Items tab), because the
// tab bar already shows the keys.
#define EQUIP_HIDE_PAGE_ARROWS 1

static f32 KaleidoScope_GetItemPageShiftX(PauseContext* pauseCtx) {
    if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) == 0 || pauseCtx->pageIndex != PAUSE_ITEM) {
        return 0.0f;
    }
    return -ITEM_PAGE_SHIFT_X;
}

static s16 KaleidoScope_GetItemPageShiftInfoX(PauseContext* pauseCtx) {
    if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) == 0 || pauseCtx->pageIndex != PAUSE_ITEM) {
        return 0;
    }
    return -ITEM_PAGE_SHIFT_INFO_X;
}

// Item page in the tabbed menu: the item name already appears in the right panel, so the original footer
// (blue strip with the name) is no longer drawn.
static bool KaleidoScope_IsTabbedItemPage(PauseContext* pauseCtx) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && pauseCtx->pageIndex == PAUSE_ITEM;
}

// ---- Map tab in tabbed mode: map shifted to the right, sidebar (Save/Load/Config.) on the left ----
// If the map moves the wrong way, invert the sign; if it moves toward/away from the camera, the axis is wrong.
#define MAP_PAGE_SHIFT_X (64.0f)

static bool KaleidoScope_IsTabbedMapPage(PauseContext* pauseCtx) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && pauseCtx->pageIndex == PAUSE_MAP;
}

// Tabbed menu during the save prompt (state 7): keeps the tab layout (no neighboring pages, map in place).
// Draw only: changes nothing in the SoH prompt logic.
static bool KaleidoScope_SaveLayoutActive(PauseContext* pauseCtx) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
           CVarGetInteger(CVAR_ENHANCEMENT("BetterSaveMenu"), 1) != 0 && !pauseCtx->randoQuestMode &&
           pauseCtx->state == 7;
}

static f32 KaleidoScope_GetMapPageShiftX(PauseContext* pauseCtx) {
    // In the save prompt (state 7) the sidebar is not drawn, so the map returns to center
    return (KaleidoScope_IsTabbedMapPage(pauseCtx) && (pauseCtx->state != 7 || KaleidoScope_SaveLayoutActive(pauseCtx)))
               ? MAP_PAGE_SHIFT_X
               : 0.0f;
}

// Blue strip with the name (and the original footer's "A to Equip"): hidden on the Items and Equipment tabs, which draw the name
// on its own (details panel / inside the oval).
static bool KaleidoScope_HideNamePanel(PauseContext* pauseCtx) {
    return KaleidoScope_IsTabbedItemPage(pauseCtx) || KaleidoScope_IsTabbedEquipPage(pauseCtx) ||
           KaleidoScope_IsTabbedQuestPage(pauseCtx) || KaleidoScope_IsTabbedMapPage(pauseCtx);
}

// L/R page arrow icons: hidden on the Items tab and (optionally) the Equipment tab
static bool KaleidoScope_HidePageArrowIcons(PauseContext* pauseCtx) {
    return KaleidoScope_IsTabbedItemPage(pauseCtx) ||
           (EQUIP_HIDE_PAGE_ARROWS && KaleidoScope_IsTabbedEquipPage(pauseCtx)) ||
           KaleidoScope_IsTabbedQuestPage(pauseCtx) || KaleidoScope_IsTabbedMapPage(pauseCtx);
}

void KaleidoScope_DrawPages(PlayState* play, GraphicsContext* gfxCtx) {
    static Color_RGB8 D_8082ACF4[12] = {
        { 0, 0, 0 }, { 0, 0, 0 },     { 0, 0, 0 },    { 0, 0, 0 }, { 255, 255, 0 }, { 0, 0, 0 },
        { 0, 0, 0 }, { 255, 255, 0 }, { 0, 50, 255 }, { 0, 0, 0 }, { 0, 0, 0 },     { 0, 50, 255 },
    };
    Color_RGB8 aButtonColor = { 100, 100, 255 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.AButton.Changed"), 0)) {
        aButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.AButton.Value"), aButtonColor);
        D_8082ACF4[8] = CVarGetColor24(CVAR_COSMETIC("HUD.AButton.Value"), D_8082ACF4[8]);
        D_8082ACF4[11] = CVarGetColor24(CVAR_COSMETIC("HUD.AButton.Value"), D_8082ACF4[11]);
    } else if (CVarGetInteger(CVAR_COSMETIC("DefaultColorScheme"), COLORSCHEME_N64) == COLORSCHEME_GAMECUBE) {
        aButtonColor = (Color_RGB8){ 100, 255, 100 };
        D_8082ACF4[8] = (Color_RGB8){ 0, 255, 50 };
        D_8082ACF4[11] = (Color_RGB8){ 0, 255, 50 };
    }

    if (CVarGetInteger(CVAR_COSMETIC("HUD.CButtons.Changed"), 0)) {
        D_8082ACF4[4] = CVarGetColor24(CVAR_COSMETIC("HUD.CButtons.Value"), D_8082ACF4[4]);
        D_8082ACF4[7] = CVarGetColor24(CVAR_COSMETIC("HUD.CButtons.Value"), D_8082ACF4[7]);
    }

    static s16 D_8082AD3C = 20;
    static s16 D_8082AD40 = 0;
    static s16 D_8082AD44 = 0;
    static s16 D_8082AD48 = 0;
    static s16 D_8082AD4C = 0;
    static s16 D_8082AD50 = 0;
    PauseContext* pauseCtx = &play->pauseCtx;
    Input* input = &play->state.input[0];
    s16 stepR;
    s16 stepG;
    s16 stepB;

    if (pauseCtx->cursorColorSet != 0 && pauseCtx->cursorColorSet != 4 && pauseCtx->cursorColorSet != 8) {
        pauseCtx->cursorColorSet = 0; // only 0/4/8 index the 12-entry colour table below safely
    }

    FrameInterpolation_RecordOpenChild(NULL, pauseCtx->state + pauseCtx->pageIndex * 100);
    OPEN_DISPS(gfxCtx);

    // With the tabbed menu, opening/closing does not rotate the pages like a notebook cover.
    // Zeroes the rotation and swaps the vertical offset for a short slide; the fade comes from pauseCtx->alpha.
    // The original values are restored at the end of the function, so the Update logic does not change.
    bool tabbedOpenClose = CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
                           (pauseCtx->state == 4 || pauseCtx->state == 5 || pauseCtx->state == 0x12);
    f32 savedRot1F4 = pauseCtx->unk_1F4;
    f32 savedRot1F8 = pauseCtx->unk_1F8;
    f32 savedRot1FC = pauseCtx->unk_1FC;
    f32 savedRot200 = pauseCtx->unk_200;
    s32 savedWreg2 = WREG(2);

    if (tabbedOpenClose) {
        f32 slide = pauseCtx->unk_1F4 / 160.0f; // 1.0 = menu escondido, 0.0 = totalmente aberto
        if (slide < 0.0f) {
            slide = 0.0f;
        } else if (slide > 1.0f) {
            slide = 1.0f;
        }
        pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 = 0.0f;
        WREG(2) = (s32)(400.0f * slide); // slide of up to 4 units (WREG(2) / 100): starts below and rises
    }

    if (!sGlassPromptOnly && ((pauseCtx->state < 8) || (pauseCtx->state > 0x11))) {
        if (pauseCtx->state != 7) {
            stepR = ABS(D_8082AB8C - D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].r) / D_8082AD3C;
            stepG = ABS(D_8082AB90 - D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].g) / D_8082AD3C;
            stepB = ABS(D_8082AB94 - D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].b) / D_8082AD3C;
            if (D_8082AB8C >= D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].r) {
                D_8082AB8C -= stepR;
            } else {
                D_8082AB8C += stepR;
            }
            if (D_8082AB90 >= D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].g) {
                D_8082AB90 -= stepG;
            } else {
                D_8082AB90 += stepG;
            }
            if (D_8082AB94 >= D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].b) {
                D_8082AB94 -= stepB;
            } else {
                D_8082AB94 += stepB;
            }

            D_8082AD3C--;
            if (D_8082AD3C == 0) {
                D_8082AB8C = D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].r;
                D_8082AB90 = D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].g;
                D_8082AB94 = D_8082ACF4[pauseCtx->cursorColorSet + D_8082AD40].b;
                D_8082AD3C = ZREG(28 + D_8082AD40);
                D_8082AD40++;
                if (D_8082AD40 >= 4) {
                    D_8082AD40 = 0;
                }
            }

            if (CVarGetInteger(CVAR_SETTING("DpadHoldChange"), 1) && CVarGetInteger(CVAR_SETTING("DPadOnPause"), 0)) {
                if (CHECK_BTN_ALL(input->cur.button, BTN_DLEFT)) {
                    if (CHECK_BTN_ALL(input->press.button, BTN_DLEFT)) {
                        D_8082AD44 = XREG(8);
                        D_8082AD4C = -1;
                    } else if (--D_8082AD44 < 0) {
                        D_8082AD44 = XREG(6);
                        input->press.button |= BTN_DLEFT;
                    }
                } else if (CHECK_BTN_ALL(input->rel.button, BTN_DLEFT)) {
                    D_8082AD4C = 0;
                } else if (CHECK_BTN_ALL(input->cur.button, BTN_DRIGHT)) {
                    if (CHECK_BTN_ALL(input->press.button, BTN_DRIGHT)) {
                        D_8082AD44 = XREG(8);
                        D_8082AD4C = 1;
                    } else if (--D_8082AD44 < 0) {
                        D_8082AD44 = XREG(6);
                        input->press.button |= BTN_DRIGHT;
                    }
                } else if (CHECK_BTN_ALL(input->rel.button, BTN_DRIGHT)) {
                    D_8082AD4C = 0;
                }

                if (CHECK_BTN_ALL(input->cur.button, BTN_DDOWN)) {
                    if (CHECK_BTN_ALL(input->press.button, BTN_DDOWN)) {
                        D_8082AD48 = XREG(8);
                        D_8082AD50 = -1;
                    } else if (--D_8082AD48 < 0) {
                        D_8082AD48 = XREG(6);
                        input->press.button |= BTN_DDOWN;
                    }
                } else if (CHECK_BTN_ALL(input->rel.button, BTN_DDOWN)) {
                    D_8082AD50 = 0;
                } else if (CHECK_BTN_ALL(input->cur.button, BTN_DUP)) {
                    if (CHECK_BTN_ALL(input->press.button, BTN_DUP)) {
                        D_8082AD48 = XREG(8);
                        D_8082AD50 = 1;
                    } else if (--D_8082AD48 < 0) {
                        D_8082AD48 = XREG(6);
                        input->press.button |= BTN_DUP;
                    }
                } else if (CHECK_BTN_ALL(input->rel.button, BTN_DUP)) {
                    D_8082AD50 = 0;
                }
            }

            if (pauseCtx->stickRelX < -30) {
                if (D_8082AD4C == -1) {
                    if (--D_8082AD44 < 0) {
                        D_8082AD44 = XREG(6);
                    } else {
                        pauseCtx->stickRelX = 0;
                    }
                } else {
                    D_8082AD44 = XREG(8);
                    D_8082AD4C = -1;
                }
            } else if (pauseCtx->stickRelX > 30) {
                if (D_8082AD4C == 1) {
                    if (--D_8082AD44 < 0) {
                        D_8082AD44 = XREG(6);
                    } else {
                        pauseCtx->stickRelX = 0;
                    }
                } else {
                    D_8082AD44 = XREG(8);
                    D_8082AD4C = 1;
                }
            } else {
                D_8082AD4C = 0;
            }

            if (pauseCtx->stickRelY < -30) {
                if (D_8082AD50 == -1) {
                    if (--D_8082AD48 < 0) {
                        D_8082AD48 = XREG(6);
                    } else {
                        pauseCtx->stickRelY = 0;
                    }
                } else {
                    D_8082AD48 = XREG(8);
                    D_8082AD50 = -1;
                }
            } else if (pauseCtx->stickRelY > 30) {
                if (D_8082AD50 == 1) {
                    if (--D_8082AD48 < 0) {
                        D_8082AD48 = XREG(6);
                    } else {
                        pauseCtx->stickRelY = 0;
                    }
                } else {
                    D_8082AD48 = XREG(8);
                    D_8082AD50 = 1;
                }
            } else {
                D_8082AD50 = 0;
            }
        }

        // With the tabbed menu, does not draw the cube's neighboring faces when the menu is fully open
        bool hideInactivePages = CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
                                 (pauseCtx->state == 6 || tabbedOpenClose || KaleidoScope_SaveLayoutActive(pauseCtx));

        if (pauseCtx->pageIndex && !hideInactivePages) { // pageIndex != PAUSE_ITEM
            gDPPipeSync(OVERLAY_DISP++);
            gDPSetCombineMode(OVERLAY_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

            Matrix_Translate(0.0f, (f32)WREG(2) / 100.0f, -(f32)WREG(3) / 100.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateX(-pauseCtx->unk_1F4 / 100.0f, MTXMODE_APPLY);

            gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

            POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->itemPageVtx,
                                                          sSelectItemTexs[KaleidoScope_SafeLanguage()]);

            KaleidoScope_DrawItemSelect(play);
        }

        if (pauseCtx->pageIndex != PAUSE_EQUIP && !hideInactivePages) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

            Matrix_Translate(-(f32)WREG(3) / 100.0f, (f32)WREG(2) / 100.0f, 0.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateZ(pauseCtx->unk_1F8 / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(1.57f, MTXMODE_APPLY);

            gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

            if (!KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
                POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->equipPageVtx,
                                                              sEquipmentTexs[KaleidoScope_SafeLanguage()]);
            }

            KaleidoScope_DrawEquipment(play);
        }

        if (pauseCtx->pageIndex != PAUSE_QUEST && !hideInactivePages) {
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

            Matrix_Translate(0.0f, (f32)WREG(2) / 100.0f, (f32)WREG(3) / 100.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateX(pauseCtx->unk_200 / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(3.14f, MTXMODE_APPLY);

            gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

            if (pauseCtx->randoQuestMode) {
                POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->saveVtx, sGameOverTexs);
                RandoKaleido_DrawMiscCollectibles(play);
            } else {
                POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->questPageVtx,
                                                              sQuestStatusTexs[KaleidoScope_SafeLanguage()]);
                KaleidoScope_DrawQuestStatus(play, gfxCtx);
            }
        }

        if (pauseCtx->pageIndex != PAUSE_MAP && !hideInactivePages) {
            gDPPipeSync(POLY_OPA_DISP++);

            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

            Matrix_Translate((f32)WREG(3) / 100.0f, (f32)WREG(2) / 100.0f, 0.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateZ(-pauseCtx->unk_1FC / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(-1.57f, MTXMODE_APPLY);

            gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

            POLY_OPA_DISP =
                KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->mapPageVtx,
                                              sMapTexs[KaleidoScope_SafeLanguage()]);

            if (sInDungeonScene) {
                KaleidoScope_DrawDungeonMap(play, gfxCtx);
                Gfx_SetupDL_42Opa(gfxCtx);

                gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

                if (CHECK_DUNGEON_ITEM(DUNGEON_COMPASS, gSaveContext.mapIndex)) {
                    PauseMapMark_Draw(play);
                }
            } else {
                KaleidoScope_DrawWorldMap(play, gfxCtx);
            }
        }

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

        switch (pauseCtx->pageIndex) {
            case PAUSE_ITEM:
                Matrix_Translate(KaleidoScope_GetItemPageShiftX(pauseCtx), (f32)WREG(2) / 100.0f,
                                 -(f32)WREG(3) / 100.0f, MTXMODE_NEW);
                Matrix_Scale(ITEM_PAGE_SCALE, ITEM_PAGE_SCALE, ITEM_PAGE_SCALE, MTXMODE_APPLY);
                Matrix_RotateX(-pauseCtx->unk_1F4 / 100.0f, MTXMODE_APPLY);

                gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

                // Tabbed menu: the blue frame and the "SELECT ITEM" title are removed; the background is drawn by code
                // (KaleidoScope_DrawItemPageBackground).
                if (!KaleidoScope_IsTabbedItemPage(pauseCtx)) {
                    POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->itemPageVtx,
                                                                  sSelectItemTexs[KaleidoScope_SafeLanguage()]);
                }

                KaleidoScope_DrawItemSelect(play);
                break;

            case PAUSE_MAP: {
                if (KaleidoScope_IsSystemView(pauseCtx)) {
                    // System tab: the right side is the Control List panel
                    // (drawn screen-space in KaleidoScope_Draw), never the map.
                    break;
                }
                // MapView zoom/pan only on the settled interactive page;
                // opening/closing and the save prompt keep the vanilla
                // framing so the page never jumps mid-animation.
                f32 mapScale = 0.78f;
                f32 mapTransY = 0.0f;
                f32 mapTransZ = 0.0f;

                if (pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0) {
                    KaleidoScope_MapViewSetDungeon(sInDungeonScene);
                    KaleidoScope_MapViewTransform(&mapScale, &mapTransY, &mapTransZ);
                }
                Matrix_Translate((f32)WREG(3) / 100.0f, (f32)WREG(2) / 100.0f + mapTransY,
                                 KaleidoScope_GetMapPageShiftX(pauseCtx) + mapTransZ, MTXMODE_NEW);
                Matrix_Scale(mapScale, mapScale, mapScale, MTXMODE_APPLY);
                Matrix_RotateZ(-pauseCtx->unk_1FC / 100.0f, MTXMODE_APPLY);
                Matrix_RotateY(-1.57f, MTXMODE_APPLY);

                gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

                POLY_OPA_DISP =
                    KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->mapPageVtx,
                                              sMapTexs[KaleidoScope_SafeLanguage()]);

                if (sInDungeonScene) {
                    KaleidoScope_DrawDungeonMap(play, gfxCtx);
                    Gfx_SetupDL_42Opa(gfxCtx);

                    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

                    if (pauseCtx->cursorSpecialPos == 0) {
                        KaleidoScope_DrawCursor(play, PAUSE_MAP);
                    }

                    if (CHECK_DUNGEON_ITEM(DUNGEON_COMPASS, gSaveContext.mapIndex)) {
                        PauseMapMark_Draw(play);
                    }
                } else {
                    KaleidoScope_DrawWorldMap(play, gfxCtx);
                }
                break;
            }

            case PAUSE_QUEST:
                gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);

                Matrix_Translate(0.0f, (f32)WREG(2) / 100.0f, (f32)WREG(3) / 100.0f, MTXMODE_NEW);
                Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
                Matrix_RotateX(pauseCtx->unk_200 / 100.0f, MTXMODE_APPLY);
                Matrix_RotateY(3.14f, MTXMODE_APPLY);

                gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

                if (pauseCtx->randoQuestMode) {
                    POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->saveVtx, sGameOverTexs);
                    RandoKaleido_DrawMiscCollectibles(play);
                } else {
                    // Tabbed menu: the stone background is removed; the background and frames are drawn by code
                    // (KaleidoScope_DrawQuestFrames) and the gold frame acts as the cursor
                    if (!KaleidoScope_IsTabbedQuestPage(pauseCtx)) {
                        POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->questPageVtx,
                                                                      sQuestStatusTexs[KaleidoScope_SafeLanguage()]);
                    }
                    KaleidoScope_DrawQuestStatus(play, gfxCtx);
                }

                if ((pauseCtx->cursorSpecialPos == 0) && !KaleidoScope_IsTabbedQuestPage(pauseCtx)) {
                    KaleidoScope_DrawCursor(play, PAUSE_QUEST);
                }
                break;

            case PAUSE_EQUIP:
                Matrix_Translate(-(f32)WREG(3) / 100.0f, (f32)WREG(2) / 100.0f, 0.0f, MTXMODE_NEW);
                Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
                Matrix_RotateZ(pauseCtx->unk_1F8 / 100.0f, MTXMODE_APPLY);
                Matrix_RotateY(1.57f, MTXMODE_APPLY);

                gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

                // Tabbed menu: the background and frames are drawn by code (KaleidoScope_DrawEquipment) and the
                // gold frame acts as the yellow-corner cursor
                if (!KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
                    POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->equipPageVtx,
                                                                  sEquipmentTexs[KaleidoScope_SafeLanguage()]);
                }

                KaleidoScope_DrawEquipment(play);

                if ((pauseCtx->cursorSpecialPos == 0) && !KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
                    KaleidoScope_DrawCursor(play, PAUSE_EQUIP);
                }
                break;
        }
    }

    Gfx_SetupDL_42Opa(gfxCtx);

    if (((GameInteractor_Should(VB_DRAW_SAVE_MENU, pauseCtx->state == 7, pauseCtx)) &&
         !KaleidoScope_TabbedSavePanelActive(play)) ||
        ((pauseCtx->state >= 8) && (pauseCtx->state < 0x12))) {
        KaleidoScope_UpdatePrompt(play);

        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);

        if (!pauseCtx->pageIndex) { // pageIndex == PAUSE_ITEM
            pauseCtx->unk_1F4 = pauseCtx->unk_204 + 314.0f;

            Matrix_Translate(0.0f, (f32)WREG(2) / 100.0f, -pauseCtx->unk_1F0 / 10.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateX(-pauseCtx->unk_204 / 100.0f, MTXMODE_APPLY);
        } else if (pauseCtx->pageIndex == PAUSE_MAP) {
            pauseCtx->unk_1FC = pauseCtx->unk_204 + 314.0f;

            Matrix_Translate(pauseCtx->unk_1F0 / 10.0f, (f32)WREG(2) / 100.0f, 0.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateZ(-pauseCtx->unk_204 / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(-1.57f, MTXMODE_APPLY);
        } else if (pauseCtx->pageIndex == PAUSE_QUEST) {
            pauseCtx->unk_200 = pauseCtx->unk_204 + 314.0f;

            Matrix_Translate(0.0f, (f32)WREG(2) / 100.0f, pauseCtx->unk_1F0 / 10.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateX(pauseCtx->unk_204 / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(3.14f, MTXMODE_APPLY);
        } else {
            pauseCtx->unk_1F8 = pauseCtx->unk_204 + 314.0f;

            Matrix_Translate(-pauseCtx->unk_1F0 / 10.0f, (f32)WREG(2) / 100.0f, 0.0f, MTXMODE_NEW);
            Matrix_Scale(0.78f, 0.78f, 0.78f, MTXMODE_APPLY);
            Matrix_RotateZ(pauseCtx->unk_204 / 100.0f, MTXMODE_APPLY);
            Matrix_RotateY(1.57f, MTXMODE_APPLY);
        }

        gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        if ((pauseCtx->state >= 8) && (pauseCtx->state <= 0x11)) {
            POLY_OPA_DISP = KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->saveVtx, sGameOverTexs);
        } else {
            POLY_OPA_DISP =
                KaleidoScope_DrawPageSections(POLY_OPA_DISP, pauseCtx->saveVtx, sSaveTexs[KaleidoScope_SafeLanguage()]);
        }

        gSPVertex(POLY_OPA_DISP++, &pauseCtx->saveVtx[60], 32, 0);

        if (((pauseCtx->state == 7) && (pauseCtx->unk_1EC < 4)) || (pauseCtx->state == 0xE)) {
            POLY_OPA_DISP =
                KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sSavePromptTexs[KaleidoScope_SafeLanguage()], 152, 16, 0);

            gDPSetCombineLERP(POLY_OPA_DISP++, 1, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, 1, 0, PRIMITIVE, 0, TEXEL0,
                              0, PRIMITIVE, 0);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, aButtonColor.r, aButtonColor.g, aButtonColor.b,
                            VREG(61)); // Save prompt cursor colour

            if (pauseCtx->promptChoice == 0) {
                gSPDisplayList(POLY_OPA_DISP++, gPromptCursorLeftDL);
            } else {
                gSPDisplayList(POLY_OPA_DISP++, gPromptCursorRightDL);
            }

            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, pauseCtx->alpha);

            POLY_OPA_DISP =
                KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sPromptChoiceTexs[KaleidoScope_SafeLanguage()][0], 48,
                                            16, 12);

            POLY_OPA_DISP =
                KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sPromptChoiceTexs[KaleidoScope_SafeLanguage()][1], 48,
                                            16, 16);
        } else if (((pauseCtx->state == 7 && pauseCtx->unk_1EC >= 4) || pauseCtx->state == 0xF) &&
                   !CVarGetInteger(CVAR_ENHANCEMENT("SkipSaveConfirmation"), 0)) {
            POLY_OPA_DISP =
                KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sSaveConfirmationTexs[KaleidoScope_SafeLanguage()], 152,
                                            16, 0);
        } else if ((pauseCtx->state != 7) || (pauseCtx->unk_1EC < 4)) {
            if ((pauseCtx->state != 0xF) && ((pauseCtx->state == 0x10) || (pauseCtx->state == 0x11))) {
                POLY_OPA_DISP =
                    KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sContinuePromptTexs[KaleidoScope_SafeLanguage()],
                                                152, 16, 0);

                gDPSetCombineLERP(POLY_OPA_DISP++, 1, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, 1, 0, PRIMITIVE, 0,
                                  TEXEL0, 0, PRIMITIVE, 0);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, aButtonColor.r, aButtonColor.g, aButtonColor.b,
                                VREG(61)); // Continue prompt cursor colour

                if (pauseCtx->promptChoice == 0) {
                    gSPDisplayList(POLY_OPA_DISP++, gPromptCursorLeftDL);
                } else {
                    gSPDisplayList(POLY_OPA_DISP++, gPromptCursorRightDL);
                }

                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA, G_CC_MODULATEIA);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, pauseCtx->alpha);

                if (GameInteractor_Should(VB_RENDER_YES_ON_CONTINUE_PROMPT, true, &POLY_OPA_DISP)) {
                    POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(
                        POLY_OPA_DISP, sPromptChoiceTexs[KaleidoScope_SafeLanguage()][0], 48, 16, 12);
                }

                POLY_OPA_DISP =
                    KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sPromptChoiceTexs[KaleidoScope_SafeLanguage()][1], 48,
                                            16, 16);
            }
        }

        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);

        if ((pauseCtx->state != 0x10) && (pauseCtx->state != 0x11)) {
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, pauseCtx->alpha);
            gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
        }
    }

    if (tabbedOpenClose) {
        pauseCtx->unk_1F4 = savedRot1F4;
        pauseCtx->unk_1F8 = savedRot1F8;
        pauseCtx->unk_1FC = savedRot1FC;
        pauseCtx->unk_200 = savedRot200;
        WREG(2) = savedWreg2;
    }

    CLOSE_DISPS(gfxCtx);
    FrameInterpolation_RecordCloseChild();
}

void KaleidoScope_DrawInfoPanel(PlayState* play) {
    Color_RGB8 aButtonColor = { 0, 100, 255 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.AButton.Changed"), 0)) {
        aButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.AButton.Value"), aButtonColor);
    } else if (CVarGetInteger(CVAR_COSMETIC("DefaultColorScheme"), COLORSCHEME_N64) == COLORSCHEME_GAMECUBE) {
        aButtonColor = (Color_RGB8){ 0, 255, 100 };
    }

    Color_RGB8 cButtonsColor = { 255, 160, 0 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CButtons.Changed"), 0)) {
        cButtonsColor = CVarGetColor24(CVAR_COSMETIC("HUD.CButtons.Value"), cButtonsColor);
    }
    Color_RGB8 cUpButtonColor = cButtonsColor;
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CUpButton.Changed"), 0)) {
        cUpButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.CUpButton.Value"), cUpButtonColor);
    }
    Color_RGB8 cDownButtonColor = cButtonsColor;
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CDownButton.Changed"), 0)) {
        cDownButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.CDownButton.Value"), cDownButtonColor);
    }
    Color_RGB8 cLeftButtonColor = cButtonsColor;
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CLeftButton.Changed"), 0)) {
        cLeftButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.CLeftButton.Value"), cLeftButtonColor);
    }
    Color_RGB8 cRightButtonColor = cButtonsColor;
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CRightButton.Changed"), 0)) {
        cRightButtonColor = CVarGetColor24(CVAR_COSMETIC("HUD.CRightButton.Value"), cRightButtonColor);
    }

    static const void* sToEquipTextures[4] = {
        gPauseToEquipENGTex,
        gPauseToEquipGERTex,
        gPauseToEquipFRATex,
        gPauseToEquipJPNTex,
    };
    static const void* sToDecideTextures[4] = {
        gPauseToDecideENGTex,
        gPauseToDecideGERTex,
        gPauseToDecideFRATex,
        gPauseToDecideJPNTex,
    };
    static const void* sPlayMelodyTextures[4] = {
        gPauseToPlayMelodyENGTex,
        gPauseToPlayMelodyGERTex,
        gPauseToPlayMelodyFRATex,
        gPauseToPlayMelodyJPNTex,
    };
    static const void* D_8082AD78[][4] = {
        { gPauseToEquipmentENGTex, gPauseToEquipmentGERTex, gPauseToEquipmentFRATex, gPauseToEquipmentJPNTex },
        { gPauseToSelectItemENGTex, gPauseToSelectItemGERTex, gPauseToSelectItemFRATex, gPauseToSelectItemJPNTex },
        { gPauseToMapENGTex, gPauseToMapGERTex, gPauseToMapFRATex, gPauseToMapJPNTex },
        { gPauseToQuestStatusENGTex, gPauseToQuestStatusGERTex, gPauseToQuestStatusFRATex, gPauseToQuestStatusJPNTex },
    };
    static void* D_8082ADA8[][4] = {
        { gPauseToMapENGTex, gPauseToMapGERTex, gPauseToMapFRATex, gPauseToMapJPNTex },
        { gPauseToQuestStatusENGTex, gPauseToQuestStatusGERTex, gPauseToQuestStatusFRATex, gPauseToQuestStatusJPNTex },
        { gPauseToEquipmentENGTex, gPauseToEquipmentGERTex, gPauseToEquipmentFRATex, gPauseToEquipmentJPNTex },
        { gPauseToSelectItemENGTex, gPauseToSelectItemGERTex, gPauseToSelectItemFRATex, gPauseToSelectItemJPNTex },
    };
    static u16 D_8082ADD8[4] = { 56, 88, 80, 56 };
    static u16 D_8082ADE0[4] = { 64, 88, 72, 48 };
    static u16 D_8082ADE8[4] = { 80, 104, 112, 80 };
    static s16 D_8082ADF0[][4] = {
        { 180, 210, 255, 220 },
        { 100, 100, 150, 220 },
    };
    static s16 D_8082AE00 = 20;
    static s16 D_8082AE04 = 0;
    static s16 D_8082AE08[] = {
        10, 16, 16, 17, 12, 13, 18, 17, 17, 19, 13, 21, 20, 21, 14, 15, 15, 15, 11, 14,
    };
    static s16 D_8082AE30[] = {
        21, 20, 19, 18, 11, 14, 10, 15, 16, 13, 12, 17,
    };
    static s16 D_808321A0;
    static s16 D_808321A2;
    static s16 D_808321A4;
    static s16 D_808321A6;
    PauseContext* pauseCtx = &play->pauseCtx;
    s16 stepR;
    s16 stepG;
    s16 stepB;
    s16 stepA;
    s16 temp;
    s16 i;
    s16 j;

    // #region SOH [NTSC] - register access assumes 3 languages, make jpn use same as eng
    s32 languageOffset = KaleidoScope_SafeLanguage();
    if (languageOffset == LANGUAGE_JPN) {
        languageOffset = LANGUAGE_ENG;
    }
    // #endregion

    if (!KaleidoScope_PauseVtxUsable(pauseCtx->infoPanelVtx)) {
        return; // no InitVertices this frame (Glass): info panel vertices do not exist
    }

    OPEN_DISPS(play->state.gfxCtx);

    stepR = ABS(D_808321A0 - D_8082ADF0[D_8082AE04][0]) / D_8082AE00;
    stepG = ABS(D_808321A2 - D_8082ADF0[D_8082AE04][1]) / D_8082AE00;
    stepB = ABS(D_808321A4 - D_8082ADF0[D_8082AE04][2]) / D_8082AE00;
    stepA = ABS(D_808321A6 - D_8082ADF0[D_8082AE04][3]) / D_8082AE00;
    if (D_808321A0 >= D_8082ADF0[D_8082AE04][0]) {
        D_808321A0 -= stepR;
    } else {
        D_808321A0 += stepR;
    }
    if (D_808321A2 >= D_8082ADF0[D_8082AE04][1]) {
        D_808321A2 -= stepG;
    } else {
        D_808321A2 += stepG;
    }
    if (D_808321A4 >= D_8082ADF0[D_8082AE04][2]) {
        D_808321A4 -= stepB;
    } else {
        D_808321A4 += stepB;
    }
    if (D_808321A6 >= D_8082ADF0[D_8082AE04][3]) {
        D_808321A6 -= stepA;
    } else {
        D_808321A6 += stepA;
    }

    D_8082AE00--;
    if (D_8082AE00 == 0) {
        D_808321A0 = D_8082ADF0[D_8082AE04][0];
        D_808321A2 = D_8082ADF0[D_8082AE04][1];
        D_808321A4 = D_8082ADF0[D_8082AE04][2];
        D_808321A6 = D_8082ADF0[D_8082AE04][3];
        D_8082AE00 = ZREG(28);
        D_8082AE04 ^= 1;
    }

    temp = pauseCtx->infoPanelOffsetY - 76;
    for (j = 0, i = 0; i < 7; i++, j += 4) {
        pauseCtx->infoPanelVtx[j + 0].v.ob[0] = pauseCtx->infoPanelVtx[j + 2].v.ob[0] = -72;

        pauseCtx->infoPanelVtx[j + 1].v.ob[0] = pauseCtx->infoPanelVtx[j + 3].v.ob[0] = 0;

        pauseCtx->infoPanelVtx[j + 0].v.ob[1] = pauseCtx->infoPanelVtx[j + 1].v.ob[1] = temp;

        pauseCtx->infoPanelVtx[j + 2].v.ob[1] = pauseCtx->infoPanelVtx[j + 3].v.ob[1] = temp - 24;

        pauseCtx->infoPanelVtx[j + 0].v.ob[2] = pauseCtx->infoPanelVtx[j + 1].v.ob[2] =
            pauseCtx->infoPanelVtx[j + 2].v.ob[2] = pauseCtx->infoPanelVtx[j + 3].v.ob[2] = 0;

        pauseCtx->infoPanelVtx[j + 0].v.flag = pauseCtx->infoPanelVtx[j + 1].v.flag =
            pauseCtx->infoPanelVtx[j + 2].v.flag = pauseCtx->infoPanelVtx[j + 3].v.flag = 0;

        pauseCtx->infoPanelVtx[j + 0].v.tc[0] = pauseCtx->infoPanelVtx[j + 0].v.tc[1] =
            pauseCtx->infoPanelVtx[j + 1].v.tc[1] = pauseCtx->infoPanelVtx[j + 2].v.tc[0] = 0;

        pauseCtx->infoPanelVtx[j + 1].v.tc[0] = pauseCtx->infoPanelVtx[j + 3].v.tc[0] = 0x900;

        pauseCtx->infoPanelVtx[j + 2].v.tc[1] = pauseCtx->infoPanelVtx[j + 3].v.tc[1] = 0x300;

        pauseCtx->infoPanelVtx[j + 0].v.cn[0] = pauseCtx->infoPanelVtx[j + 2].v.cn[0] =
            pauseCtx->infoPanelVtx[j + 0].v.cn[1] = pauseCtx->infoPanelVtx[j + 2].v.cn[1] =
                pauseCtx->infoPanelVtx[j + 0].v.cn[2] = pauseCtx->infoPanelVtx[j + 2].v.cn[2] =
                    pauseCtx->infoPanelVtx[j + 1].v.cn[0] = pauseCtx->infoPanelVtx[j + 3].v.cn[0] =
                        pauseCtx->infoPanelVtx[j + 1].v.cn[1] = pauseCtx->infoPanelVtx[j + 3].v.cn[1] =
                            pauseCtx->infoPanelVtx[j + 1].v.cn[2] = pauseCtx->infoPanelVtx[j + 3].v.cn[2] = 200;

        pauseCtx->infoPanelVtx[j + 0].v.cn[3] = pauseCtx->infoPanelVtx[j + 2].v.cn[3] =
            pauseCtx->infoPanelVtx[j + 1].v.cn[3] = pauseCtx->infoPanelVtx[j + 3].v.cn[3] = pauseCtx->alpha;
    }

    pauseCtx->infoPanelVtx[4].v.ob[0] = pauseCtx->infoPanelVtx[6].v.ob[0] = pauseCtx->infoPanelVtx[0].v.ob[0] + 72;

    pauseCtx->infoPanelVtx[5].v.ob[0] = pauseCtx->infoPanelVtx[7].v.ob[0] = pauseCtx->infoPanelVtx[4].v.ob[0] + 72;

    s16 pageArrowShiftL = KaleidoScope_GetItemPageShiftInfoX(pauseCtx);
    s16 pageArrowShiftR = pageArrowShiftL;

    // Equipment tab: arrows go outside the grid (left to the left, right to the right)
    if (KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
        pageArrowShiftL = KaleidoScope_GetEquipArrowShiftInfo(false);
        pageArrowShiftR = KaleidoScope_GetEquipArrowShiftInfo(true);
    }

    if ((pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) && (pauseCtx->unk_1E4 == 0)) {
        pauseCtx->infoPanelVtx[8].v.ob[0] = pauseCtx->infoPanelVtx[10].v.ob[0] = (WREG(16) + pageArrowShiftL);

        pauseCtx->infoPanelVtx[9].v.ob[0] = pauseCtx->infoPanelVtx[11].v.ob[0] = pauseCtx->infoPanelVtx[8].v.ob[0] + 24;

        pauseCtx->infoPanelVtx[8].v.ob[1] = pauseCtx->infoPanelVtx[9].v.ob[1] = WREG(18);

        pauseCtx->infoPanelVtx[10].v.ob[1] = pauseCtx->infoPanelVtx[11].v.ob[1] =
            pauseCtx->infoPanelVtx[8].v.ob[1] - 32;
    } else {
        pauseCtx->infoPanelVtx[8].v.ob[0] = pauseCtx->infoPanelVtx[10].v.ob[0] = (WREG(16) + pageArrowShiftL) + 3;

        pauseCtx->infoPanelVtx[9].v.ob[0] = pauseCtx->infoPanelVtx[11].v.ob[0] = pauseCtx->infoPanelVtx[8].v.ob[0] + 18;

        pauseCtx->infoPanelVtx[8].v.ob[1] = pauseCtx->infoPanelVtx[9].v.ob[1] = WREG(18) - 3;

        pauseCtx->infoPanelVtx[10].v.ob[1] = pauseCtx->infoPanelVtx[11].v.ob[1] =
            pauseCtx->infoPanelVtx[8].v.ob[1] - 26;
    }

    if ((pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_RIGHT) && (pauseCtx->unk_1E4 == 0)) {
        pauseCtx->infoPanelVtx[12].v.ob[0] = pauseCtx->infoPanelVtx[14].v.ob[0] = (WREG(17) + pageArrowShiftR);

        pauseCtx->infoPanelVtx[13].v.ob[0] = pauseCtx->infoPanelVtx[15].v.ob[0] =
            pauseCtx->infoPanelVtx[12].v.ob[0] + 24;

        pauseCtx->infoPanelVtx[12].v.ob[1] = pauseCtx->infoPanelVtx[13].v.ob[1] = WREG(18);

        pauseCtx->infoPanelVtx[14].v.ob[1] = pauseCtx->infoPanelVtx[15].v.ob[1] =
            pauseCtx->infoPanelVtx[12].v.ob[1] - 32;
    } else {
        pauseCtx->infoPanelVtx[12].v.ob[0] = pauseCtx->infoPanelVtx[14].v.ob[0] = (WREG(17) + pageArrowShiftR) + 3;

        pauseCtx->infoPanelVtx[13].v.ob[0] = pauseCtx->infoPanelVtx[15].v.ob[0] =
            pauseCtx->infoPanelVtx[12].v.ob[0] + 18;

        pauseCtx->infoPanelVtx[12].v.ob[1] = pauseCtx->infoPanelVtx[13].v.ob[1] = WREG(18) - 3;

        pauseCtx->infoPanelVtx[14].v.ob[1] = pauseCtx->infoPanelVtx[15].v.ob[1] =
            pauseCtx->infoPanelVtx[12].v.ob[1] - 26;
    }

    pauseCtx->infoPanelVtx[9].v.tc[0] = pauseCtx->infoPanelVtx[11].v.tc[0] = pauseCtx->infoPanelVtx[13].v.tc[0] =
        pauseCtx->infoPanelVtx[15].v.tc[0] = 0x300;

    pauseCtx->infoPanelVtx[10].v.tc[1] = pauseCtx->infoPanelVtx[11].v.tc[1] = pauseCtx->infoPanelVtx[14].v.tc[1] =
        pauseCtx->infoPanelVtx[15].v.tc[1] = 0x400;

    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

    Matrix_Translate(0.0f, 0.0f, -144.0f, MTXMODE_NEW);
    Matrix_Scale(1.0f, 1.0f, 1.0f, MTXMODE_APPLY);

    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

    const Color_RGBA8 namePanelColor =
        CVarGetColor(CVAR_COSMETIC("Kaleido.NamePanel.Value"), (Color_RGBA8){ 90, 100, 130, 255 });

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, namePanelColor.r, namePanelColor.g, namePanelColor.b, namePanelColor.a);
    gSPVertex(POLY_OPA_DISP++, &pauseCtx->infoPanelVtx[0], 16, 0);

    if (!KaleidoScope_HideNamePanel(pauseCtx)) {
        gSPDisplayList(POLY_OPA_DISP++, gItemNamePanelDL);
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("FixMenuLR"), 0) == 0) { // Restore the misplace gDPSetPrimColor
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 90, 100, 130, 255);
    }

    if ((pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) && (pauseCtx->unk_1E4 == 0)) {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, D_808321A0, D_808321A2, D_808321A4, D_808321A6);
    } else {
        if (CVarGetInteger(CVAR_ENHANCEMENT("FixMenuLR"), 0) != 0) {
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 180, 210, 255, 255);
        }
    }

    if (!KaleidoScope_HidePageArrowIcons(pauseCtx)) {
        gSPDisplayList(POLY_OPA_DISP++, gLButtonIconDL);
        // Controller icon style: the Z key on the left page arrow (vertices 8..11, centre in pause units)
        if (RemakeHud_Style() != 0) {
            RemakeHud_Icon(0x100 + 5, 160 + (pauseCtx->infoPanelVtx[8].v.ob[0] + pauseCtx->infoPanelVtx[9].v.ob[0]) / 2 - 7,
                           120 - (pauseCtx->infoPanelVtx[8].v.ob[1] + pauseCtx->infoPanelVtx[10].v.ob[1]) / 2 - 7, 14,
                           pauseCtx->alpha);
        }
    }

    if (CVarGetInteger(CVAR_ENHANCEMENT("FixMenuLR"), 0) == 0) { // Restore the misplace gDPSetPrimColor
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 180, 210, 255, 255);
    }

    if ((pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_RIGHT) && (pauseCtx->unk_1E4 == 0)) {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, D_808321A0, D_808321A2, D_808321A4, D_808321A6);
    } else {
        if (CVarGetInteger(CVAR_ENHANCEMENT("FixMenuLR"), 0) != 0) {
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 180, 210, 255, 255);
        }
    }

    if (!KaleidoScope_HidePageArrowIcons(pauseCtx)) {
        gSPDisplayList(POLY_OPA_DISP++, gRButtonIconDL);
        // Controller icon style: the R key on the right page arrow (vertices 12..15)
        if (RemakeHud_Style() != 0) {
            RemakeHud_Icon(0x100 + 4, 160 + (pauseCtx->infoPanelVtx[12].v.ob[0] + pauseCtx->infoPanelVtx[13].v.ob[0]) / 2 - 7,
                           120 - (pauseCtx->infoPanelVtx[12].v.ob[1] + pauseCtx->infoPanelVtx[14].v.ob[1]) / 2 - 7, 14,
                           pauseCtx->alpha);
        }
    }

    if (pauseCtx->cursorSpecialPos != 0) {
        j = (pauseCtx->cursorSpecialPos * 4) - 32;
        pauseCtx->cursorVtx[0].v.ob[0] = pauseCtx->infoPanelVtx[j].v.ob[0];
        pauseCtx->cursorVtx[0].v.ob[1] = pauseCtx->infoPanelVtx[j].v.ob[1];
        KaleidoScope_UpdateCursorSize(pauseCtx);
        KaleidoScope_DrawCursor(play, pauseCtx->pageIndex);
    }

    temp = pauseCtx->infoPanelOffsetY - 80;
    pauseCtx->infoPanelVtx[16].v.ob[1] = pauseCtx->infoPanelVtx[17].v.ob[1] = temp;

    pauseCtx->infoPanelVtx[18].v.ob[1] = pauseCtx->infoPanelVtx[19].v.ob[1] = pauseCtx->infoPanelVtx[16].v.ob[1] - 16;

    pauseCtx->infoPanelVtx[18].v.tc[1] = pauseCtx->infoPanelVtx[19].v.tc[1] = 0x200;

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetEnvColor(POLY_OPA_DISP++, 20, 30, 40, 0);

    if ((pauseCtx->state == 6) && (pauseCtx->namedItem != PAUSE_ITEM_NONE) && (pauseCtx->nameDisplayTimer < WREG(89)) &&
        (!pauseCtx->unk_1E4 || (pauseCtx->unk_1E4 == 2) || ((pauseCtx->unk_1E4 >= 4) && (pauseCtx->unk_1E4 <= 7)) ||
         (pauseCtx->unk_1E4 == 8)) &&
        (pauseCtx->cursorSpecialPos == 0)) {
        if ((!pauseCtx->unk_1E4 || (pauseCtx->unk_1E4 == 2) || ((pauseCtx->unk_1E4 >= 4) && (pauseCtx->unk_1E4 <= 7)) ||
             (pauseCtx->unk_1E4 == 8)) &&
            !KaleidoScope_HideNamePanel(pauseCtx)) {
            pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = -63;

            pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                pauseCtx->infoPanelVtx[16].v.ob[0] + 128;

            pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x1000;

            gSPVertex(POLY_OPA_DISP++, &pauseCtx->infoPanelVtx[16], 4, 0);

            if (pauseCtx->nameColorSet == 1) {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 70, 70, 70, 255);
            } else {
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
            }

            POLY_OPA_DISP = KaleidoScope_QuadTextureIA4(POLY_OPA_DISP, pauseCtx->nameSegment, 128, 16, 0);
        }

        if (pauseCtx->pageIndex == PAUSE_MAP && CVarGetInteger(CVAR_DEVELOPER_TOOLS("SkulltulaDebugEnabled"), 0) != 0) {
            if (YREG(7) != 0) {
                osSyncPrintf(VT_FGCOL(YELLOW));
                osSyncPrintf("キンスタ数(%d) Get_KIN_STA=%x (%x)  (%x)\n", YREG(6), GET_GS_FLAGS(YREG(6)),
                             gAreaGsFlags[YREG(6)], gSaveContext.gsFlags[YREG(6) >> 2]);
                osSyncPrintf(VT_RST);

                YREG(7) = 0;
                SET_GS_FLAGS(D_8082AE30[pauseCtx->cursorPoint[PAUSE_WORLD_MAP]],
                             gAreaGsFlags[D_8082AE30[pauseCtx->cursorPoint[PAUSE_WORLD_MAP]]]);
            }
        }

        if ((pauseCtx->pageIndex == PAUSE_MAP) && !sInDungeonScene) {
            if (GET_GS_FLAGS(D_8082AE30[pauseCtx->cursorPoint[PAUSE_WORLD_MAP]]) ==
                gAreaGsFlags[D_8082AE30[pauseCtx->cursorPoint[PAUSE_WORLD_MAP]]]) {

                pauseCtx->infoPanelVtx[24].v.ob[0] = pauseCtx->infoPanelVtx[26].v.ob[0] = -74;

                pauseCtx->infoPanelVtx[25].v.ob[0] = pauseCtx->infoPanelVtx[27].v.ob[0] =
                    pauseCtx->infoPanelVtx[24].v.ob[0] + 19;

                pauseCtx->infoPanelVtx[24].v.ob[1] = pauseCtx->infoPanelVtx[25].v.ob[1] =
                    pauseCtx->infoPanelVtx[24].v.ob[1] - 2;

                pauseCtx->infoPanelVtx[26].v.ob[1] = pauseCtx->infoPanelVtx[27].v.ob[1] =
                    pauseCtx->infoPanelVtx[24].v.ob[1] - 19;

                pauseCtx->infoPanelVtx[25].v.tc[0] = pauseCtx->infoPanelVtx[27].v.tc[0] = 0x300;

                gDPPipeSync(POLY_OPA_DISP++);
                gSPVertex(POLY_OPA_DISP++, &pauseCtx->infoPanelVtx[24], 4, 0);

                gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                                  PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, pauseCtx->alpha);
                gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

                KaleidoScope_DrawQuadTextureRGBA32(play->state.gfxCtx, gQuestIconGoldSkulltulaTex, 24, 24, 0);
            }
        }
    } else if ((pauseCtx->unk_1E4 < 3) || (pauseCtx->unk_1E4 == 7) || (pauseCtx->unk_1E4 == 8)) {
        pauseCtx->infoPanelVtx[20].v.ob[1] = pauseCtx->infoPanelVtx[21].v.ob[1] = temp;

        pauseCtx->infoPanelVtx[22].v.ob[1] = pauseCtx->infoPanelVtx[23].v.ob[1] =
            pauseCtx->infoPanelVtx[20].v.ob[1] - 16;

        pauseCtx->infoPanelVtx[22].v.tc[1] = pauseCtx->infoPanelVtx[23].v.tc[1] = 0x200;

        gSPVertex(POLY_OPA_DISP++, &pauseCtx->infoPanelVtx[16], 8, 0);

        if (pauseCtx->state == 7) {
            pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = WREG(61 + languageOffset);

            pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                pauseCtx->infoPanelVtx[16].v.ob[0] + 24;

            pauseCtx->infoPanelVtx[20].v.ob[0] = pauseCtx->infoPanelVtx[22].v.ob[0] =
                pauseCtx->infoPanelVtx[16].v.ob[0] + WREG(52 + languageOffset);

            pauseCtx->infoPanelVtx[21].v.ob[0] = pauseCtx->infoPanelVtx[23].v.ob[0] =
                pauseCtx->infoPanelVtx[20].v.ob[0] + D_8082ADE0[KaleidoScope_SafeLanguage()];

            pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x300;

            pauseCtx->infoPanelVtx[21].v.tc[0] = pauseCtx->infoPanelVtx[23].v.tc[0] =
                D_8082ADE0[KaleidoScope_SafeLanguage()] << 5;
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, aButtonColor.r, aButtonColor.g, aButtonColor.b, 255);
            // gSPDisplayList(POLY_OPA_DISP++, gAButtonIconDL);//This is changed to load the texture only so we can prim
            // color it.
            gDPLoadTextureBlock(POLY_OPA_DISP++, gABtnSymbolTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 16, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 4, 4, G_TX_NOLOD, G_TX_NOLOD);
            gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);

            POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(POLY_OPA_DISP, sToDecideTextures[KaleidoScope_SafeLanguage()],
                                                        D_8082ADE0[KaleidoScope_SafeLanguage()], 16, 4);
        } else if (pauseCtx->cursorSpecialPos != 0) {
            // On the Map tab in tabbed mode the left special point is the sidebar focus: without the "To Select Item" text
            if ((pauseCtx->state == 6) && (pauseCtx->unk_1E4 == 0) && !KaleidoScope_IsTabbedMapPage(pauseCtx)) {
                pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = -63;

                pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                    pauseCtx->infoPanelVtx[16].v.ob[0] + 128;

                pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x1000;

                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 200, 0, 255);

                if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) {
                    POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(
                        POLY_OPA_DISP, D_8082AD78[pauseCtx->pageIndex][KaleidoScope_SafeLanguage()], 128, 16, 0);
                } else {
                    POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(
                        POLY_OPA_DISP, D_8082ADA8[pauseCtx->pageIndex][KaleidoScope_SafeLanguage()], 128, 16, 0);
                }
            }
        } else {
            bool pauseAnyCursor =
                (CVarGetInteger(CVAR_ENHANCEMENT("PauseAnyCursor"), 0) == PAUSE_ANY_CURSOR_RANDO_ONLY && IS_RANDO) ||
                (CVarGetInteger(CVAR_ENHANCEMENT("PauseAnyCursor"), 0) == PAUSE_ANY_CURSOR_ALWAYS_ON);
            if (!pauseCtx->pageIndex && !TouchMenu_PauseActive() &&
                (!pauseAnyCursor || (gSaveContext.inventory.items[pauseCtx->cursorPoint[PAUSE_ITEM]] !=
                                     ITEM_NONE))) { // pageIndex == PAUSE_ITEM; native touch uses equip chips, not "to Equip"
                pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = WREG(49 + languageOffset);

                pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                    pauseCtx->infoPanelVtx[16].v.ob[0] + 48;

                pauseCtx->infoPanelVtx[20].v.ob[0] = pauseCtx->infoPanelVtx[22].v.ob[0] =
                    pauseCtx->infoPanelVtx[16].v.ob[0] + WREG(58 + languageOffset);

                pauseCtx->infoPanelVtx[21].v.ob[0] = pauseCtx->infoPanelVtx[23].v.ob[0] =
                    pauseCtx->infoPanelVtx[20].v.ob[0] + D_8082ADD8[KaleidoScope_SafeLanguage()];

                pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x600;

                pauseCtx->infoPanelVtx[21].v.tc[0] = pauseCtx->infoPanelVtx[23].v.tc[0] =
                    D_8082ADD8[KaleidoScope_SafeLanguage()] << 5;

                s16 PosX; // General Pos of C button icon
                if (gSaveContext.language == LANGUAGE_ENG || gSaveContext.language == LANGUAGE_JPN) {
                    PosX = 112;
                } else if (gSaveContext.language == LANGUAGE_GER) {
                    PosX = 175;
                } else { // French
                    PosX = 98;
                }
                s16 PosY = 200 - pauseCtx->infoPanelOffsetY; // General Pos of C button icon
                s16 icon_w = 46;                             // Original texture size
                s16 icon_h = 16;
                s32 icon_x_offset;
                s16 icon_w_crop = 17.0f;             // Left
                int height = icon_h * 1.0f;          // Adjust Height with scale
                int width = icon_w * 1.0f;           // Adjust Width with scale
                int width_crop = icon_w_crop * 1.0f; // Adjust Width with scale
                int height_factor = (1 << 10) * icon_h / height;
                int width_factor = (1 << 10) * icon_w / width;
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cButtonsColor.r, cButtonsColor.g, cButtonsColor.b, 255);
                for (s16 i = 0; i < 3; i++) {
                    if (i == 0) {
                        icon_x_offset = width_crop * 3 - 3;
                        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cRightButtonColor.r, cRightButtonColor.g,
                                        cRightButtonColor.b, 255);
                    } else if (i == 1) {
                        icon_x_offset = width_crop * 2 - 3;
                        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cDownButtonColor.r, cDownButtonColor.g,
                                        cDownButtonColor.b, 255);
                    } else if (i == 2) {
                        icon_x_offset = width_crop;
                        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cLeftButtonColor.r, cLeftButtonColor.g,
                                        cLeftButtonColor.b, 255);
                    }
                    gDPLoadTextureBlock(POLY_OPA_DISP++, gCBtnSymbolsTex, G_IM_FMT_IA, G_IM_SIZ_8b, icon_w, icon_h, 0,
                                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                        G_TX_NOLOD, G_TX_NOLOD);
                    // gSPScisTextureRectangle(POLY_OPA_DISP++,PosX << 2, PosY << 2, (PosX + icon_x_offset) << 2, (PosY
                    // + height) << 2, G_TX_RENDERTILE, 0, 0, width_factor, height_factor);
                    gSPWideTextureRectangle(POLY_OPA_DISP++, PosX << 2, PosY << 2, (PosX + icon_x_offset) << 2,
                                            (PosY + height) << 2, G_TX_WRAP, 0, 0, width_factor, height_factor);
                }
                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
                POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(
                POLY_OPA_DISP, sToEquipTextures[KaleidoScope_SafeLanguage()],
                                                            D_8082ADD8[KaleidoScope_SafeLanguage()], 16, 4);
            } else if ((pauseCtx->pageIndex == PAUSE_MAP) && sInDungeonScene) {

            } else if ((pauseCtx->pageIndex == PAUSE_QUEST) && (pauseCtx->cursorSlot[PAUSE_QUEST] >= 6) &&
                       (pauseCtx->cursorSlot[PAUSE_QUEST] <= 0x11)) {
                if (pauseCtx->namedItem != PAUSE_ITEM_NONE) {
                    pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = WREG(55 + languageOffset);

                    pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                        pauseCtx->infoPanelVtx[16].v.ob[0] + 24;

                    pauseCtx->infoPanelVtx[20].v.ob[0] = pauseCtx->infoPanelVtx[22].v.ob[0] =
                        pauseCtx->infoPanelVtx[16].v.ob[0] + WREG(52 + languageOffset);

                    if (gSaveContext.language == LANGUAGE_GER) {
                        pauseCtx->infoPanelVtx[20].v.ob[0] = pauseCtx->infoPanelVtx[22].v.ob[0] =
                            pauseCtx->infoPanelVtx[16].v.ob[0] - 99;
                    }

                    pauseCtx->infoPanelVtx[21].v.ob[0] = pauseCtx->infoPanelVtx[23].v.ob[0] =
                        pauseCtx->infoPanelVtx[20].v.ob[0] + D_8082ADE8[KaleidoScope_SafeLanguage()];

                    pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x300;

                    pauseCtx->infoPanelVtx[21].v.tc[0] = pauseCtx->infoPanelVtx[23].v.tc[0] =
                        D_8082ADE8[KaleidoScope_SafeLanguage()] << 5;

                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, aButtonColor.r, aButtonColor.g, aButtonColor.b, 255);
                    // gSPDisplayList(POLY_OPA_DISP++, gAButtonIconDL);
                    gDPLoadTextureBlock(POLY_OPA_DISP++, gABtnSymbolTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 16, 0,
                                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 4, 4, G_TX_NOLOD,
                                        G_TX_NOLOD);
                    gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

                    gDPPipeSync(POLY_OPA_DISP++);
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);

                    POLY_OPA_DISP =
                        KaleidoScope_QuadTextureIA8(
                            POLY_OPA_DISP, sPlayMelodyTextures[KaleidoScope_SafeLanguage()],
                                                    D_8082ADE8[KaleidoScope_SafeLanguage()], 16, 4);
                }
            } else if ((pauseCtx->pageIndex == PAUSE_EQUIP) && !KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
                pauseCtx->infoPanelVtx[16].v.ob[0] = pauseCtx->infoPanelVtx[18].v.ob[0] = WREG(64 + languageOffset);

                pauseCtx->infoPanelVtx[17].v.ob[0] = pauseCtx->infoPanelVtx[19].v.ob[0] =
                    pauseCtx->infoPanelVtx[16].v.ob[0] + 24;

                pauseCtx->infoPanelVtx[20].v.ob[0] = pauseCtx->infoPanelVtx[22].v.ob[0] =
                    pauseCtx->infoPanelVtx[16].v.ob[0] + WREG(52 + languageOffset);

                pauseCtx->infoPanelVtx[21].v.ob[0] = pauseCtx->infoPanelVtx[23].v.ob[0] =
                    pauseCtx->infoPanelVtx[20].v.ob[0] + D_8082ADD8[KaleidoScope_SafeLanguage()];

                pauseCtx->infoPanelVtx[17].v.tc[0] = pauseCtx->infoPanelVtx[19].v.tc[0] = 0x300;

                pauseCtx->infoPanelVtx[21].v.tc[0] = pauseCtx->infoPanelVtx[23].v.tc[0] =
                    D_8082ADD8[KaleidoScope_SafeLanguage()] << 5;

                if (!(CHECK_OWNED_EQUIP(pauseCtx->cursorY[PAUSE_EQUIP], pauseCtx->cursorX[PAUSE_EQUIP] - 1)) &&
                    (pauseCtx->pageIndex == PAUSE_EQUIP) && (pauseCtx->cursorX[PAUSE_EQUIP] != 0)) {
                    return;
                }

                // gSPDisplayList(POLY_OPA_DISP++, gAButtonIconDL);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, aButtonColor.r, aButtonColor.g, aButtonColor.b, 255);
                gDPLoadTextureBlock(POLY_OPA_DISP++, gABtnSymbolTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 16, 0,
                                    G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 4, 4, G_TX_NOLOD,
                                    G_TX_NOLOD);
                gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);

                POLY_OPA_DISP = KaleidoScope_QuadTextureIA8(
                POLY_OPA_DISP, sToEquipTextures[KaleidoScope_SafeLanguage()],
                                                            D_8082ADD8[KaleidoScope_SafeLanguage()], 16, 4);
            }
        }
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

void KaleidoScope_UpdateNamePanel(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 language = KaleidoScope_SafeLanguage();
    u16 sp2A;
    bool pauseAnyCursor =
        (CVarGetInteger(CVAR_ENHANCEMENT("PauseAnyCursor"), 0) == PAUSE_ANY_CURSOR_RANDO_ONLY && IS_RANDO) ||
        (CVarGetInteger(CVAR_ENHANCEMENT("PauseAnyCursor"), 0) == PAUSE_ANY_CURSOR_ALWAYS_ON);

    if (pauseCtx->pageIndex > PAUSE_EQUIP) {
        return; // cursorItem/cursorSlot are only indexed by the four pause pages
    }

    if ((pauseCtx->namedItem != pauseCtx->cursorItem[pauseCtx->pageIndex]) ||
        ((pauseCtx->pageIndex == PAUSE_MAP) && (pauseCtx->cursorSpecialPos != 0))) {

        pauseCtx->namedItem = pauseCtx->cursorItem[pauseCtx->pageIndex];
        sp2A = pauseCtx->namedItem;

        osCreateMesgQueue(&pauseCtx->loadQueue, &pauseCtx->loadMsg, 1);

        if (pauseAnyCursor &&
            ((pauseCtx->pageIndex == PAUSE_EQUIP && pauseCtx->cursorX[PAUSE_EQUIP] >= 1 &&
              pauseCtx->cursorX[PAUSE_EQUIP] <= 3 && pauseCtx->cursorY[PAUSE_EQUIP] >= 0 &&
              pauseCtx->cursorY[PAUSE_EQUIP] <= 3 &&
              !CHECK_OWNED_EQUIP(pauseCtx->cursorY[PAUSE_EQUIP], pauseCtx->cursorX[PAUSE_EQUIP] - 1)) ||
             (pauseCtx->pageIndex == PAUSE_ITEM && pauseCtx->cursorPoint[PAUSE_ITEM] >= 0 &&
              pauseCtx->cursorPoint[PAUSE_ITEM] < 24 &&
              gSaveContext.inventory.items[pauseCtx->cursorPoint[PAUSE_ITEM]] == ITEM_NONE))) {
            pauseCtx->namedItem = PAUSE_ITEM_NONE;
        }

        if (pauseCtx->namedItem != PAUSE_ITEM_NONE) {
            if ((pauseCtx->pageIndex == PAUSE_MAP) && !sInDungeonScene) {
                // #region SOH [NTSC] - There's a lot of OOB/Incorrect accesses that can occur so make sure sp2A selects
                // something valid
                sp2A %= 12;
                // #endregion
                if (language >= LANGUAGE_GER) {
                    sp2A += 12;
                }
                if (language >= LANGUAGE_FRA) {
                    sp2A += 12;
                }
                if (language >= LANGUAGE_JPN) {
                    sp2A += 12;
                }

                const char* textureName = mapNameTextures[sp2A];
                KaleidoScope_CopyNameTexture(pauseCtx->nameSegment, textureName);
            } else {
                // #region SOH [NTSC] - There's a lot of OOB/Incorrect accesses that can occur so make sure sp2A selects
                // something valid
                sp2A %= 123;
                // #endregion
                osSyncPrintf("zoom_name=%d\n", pauseCtx->namedItem);

                if (language >= LANGUAGE_GER) {
                    sp2A += 123;
                }
                if (language >= LANGUAGE_FRA) {
                    sp2A += 123;
                }
                if (language >= LANGUAGE_JPN) {
                    sp2A += 123;
                }

                osSyncPrintf("J_N=%d  point=%d\n", language, sp2A);

                const char* textureName = iconNameTextures[sp2A];

                if (!GameInteractor_Should(VB_DRAW_CUSTOM_ITEM_NAME, false, pauseCtx->namedItem)) {
                    KaleidoScope_CopyNameTexture(pauseCtx->nameSegment, textureName);
                }
            }

            pauseCtx->nameDisplayTimer = 0;
        }
    } else if (pauseCtx->nameColorSet == 0) {
        if (((pauseCtx->pageIndex == PAUSE_QUEST) && (pauseCtx->cursorSlot[PAUSE_QUEST] >= 6) &&
             (pauseCtx->cursorSlot[PAUSE_QUEST] <= 0x11) && (pauseCtx->unk_1E4 == 8)) ||
            (pauseCtx->pageIndex == PAUSE_ITEM) ||
            ((pauseCtx->pageIndex == PAUSE_EQUIP) && (pauseCtx->cursorX[PAUSE_EQUIP] != 0))) {
            if (pauseCtx->namedItem != ITEM_SOLD_OUT) {
                pauseCtx->nameDisplayTimer++;
                if (pauseCtx->nameDisplayTimer > WREG(88)) {
                    pauseCtx->nameDisplayTimer = 0;
                }
            }
        } else {
            pauseCtx->nameDisplayTimer = 0;
        }
    } else {
        pauseCtx->nameDisplayTimer = 0;
    }
}

void func_808237B4(PlayState* play, Input* input) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 cond = false;
    s32 mode;

    if (ZREG(13) && !CHECK_BTN_ALL(input->press.button, BTN_L)) {
        cond = true;
    }

    if (!cond) {
        if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0) {
            // Instant page switch: applies the full camera offset (16 frames x 4 units)
            mode = pauseCtx->mode;
            pauseCtx->eye.x += D_8082ABAC[mode] * 16;
            pauseCtx->eye.z += D_8082ABCC[mode] * 16;
            pauseCtx->unk_1EA = 0;
            pauseCtx->pageIndex = D_8082ABEC[pauseCtx->mode];
            pauseCtx->unk_1E4 = 0;
            return;
        }

        mode = pauseCtx->mode;
        pauseCtx->eye.x += D_8082ABAC[mode];
        pauseCtx->eye.z += D_8082ABCC[mode];

        if (pauseCtx->unk_1EA < 32) {
            WREG(16) -= WREG(25) / WREG(6);
            WREG(17) -= WREG(26) / WREG(6);
        } else {
            WREG(16) += WREG(25) / WREG(6);
            WREG(17) += WREG(26) / WREG(6);
        }

        pauseCtx->unk_1EA += 4;

        if (pauseCtx->unk_1EA == 64) {
            pauseCtx->unk_1EA = 0;
            pauseCtx->pageIndex = D_8082ABEC[pauseCtx->mode];
            pauseCtx->unk_1E4 = 0;
        }
    }
}

void KaleidoScope_SetView(PauseContext* pauseCtx, f32 x, f32 y, f32 z) {
    Vec3f eye;
    Vec3f lookAt;
    Vec3f up;

    eye.x = x;
    eye.y = y;
    eye.z = z;
    lookAt.x = lookAt.y = lookAt.z = 0.0f;
    up.x = up.z = 0.0f;
    up.y = 1.0f;

    func_800AA358(&pauseCtx->view, &eye, &lookAt, &up);
    func_800AAA50(&pauseCtx->view, 127);
}

static u8 sPageVtxColorR[][4] = {
    { 10, 70, 70, 10 },   { 10, 90, 90, 10 },   { 80, 140, 140, 80 },
    { 80, 120, 120, 80 }, { 80, 140, 140, 80 }, { 50, 110, 110, 50 },
};
static u8 sPageVtxColorG[][4] = {
    { 50, 100, 100, 50 }, { 50, 100, 100, 50 }, { 40, 60, 60, 40 },
    { 80, 120, 120, 80 }, { 40, 60, 60, 40 },   { 50, 110, 110, 50 },
};
static u8 sPageVtxColorB[][4] = {
    { 80, 130, 130, 80 }, { 40, 60, 60, 40 }, { 30, 60, 60, 30 },
    { 50, 70, 70, 50 },   { 30, 60, 60, 30 }, { 50, 110, 110, 50 },
};

static s16 D_8082AE90[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AE94[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AE98[] = {
    0xFFDC, 0x000C, 0xFFEE, 0x0046, 0x0046, 0x0046, 0xFFA8, 0xFFA8, 0xFFA8,
    0xFFA8, 0xFFA8, 0xFFA8, 0xFFA8, 0xFFA8, 0xFF96, 0xFFC2, 0xFFD8, 0x0000,
};
static s16 D_8082AEBC[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AEC0[] = {
    0x002F, 0xFFCF, 0xFFEF, 0xFFF1, 0xFFF7, 0x0018, 0x002B, 0x000E, 0x0009, 0x0026, 0x0052,
    0x0047, 0xFFB4, 0xFFA9, 0xFF94, 0xFFCA, 0xFFA3, 0xFFBD, 0xFFC8, 0xFFDF, 0xFFF6, 0x0001,
    0x000E, 0x0018, 0x0023, 0x003A, 0x004A, 0x0059, 0x0000, 0xFFC6, 0x0013, 0x001C,
};
static s16 D_8082AF00[] = {
    0xFFB4, 0xFFC6, 0x000A, 0xFFC6, 0x000A, 0x0000,
};
static s16 D_8082AF0C[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF10[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF14[] = {
    0x0030, 0x0030, 0x0060, 0x0018, 0x0018, 0x0018, 0x0018, 0x0018, 0x0018,
    0x0018, 0x0018, 0x0018, 0x0018, 0x0018, 0x0010, 0x0010, 0x0018, 0x0000,
};
static s16 D_8082AF38[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF3C[] = {
    0x0098, 0x0030, 0x0030, 0x0030, 0x0030, 0x0000,
};
static s16 D_8082AF48[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF4C[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF50[] = {
    0x001C, 0x001C, 0x002E, 0x001C, 0xFFFE, 0xFFE0, 0x0032, 0x0024, 0x0016,
    0x0008, 0xFFFA, 0xFFEC, 0xFFDE, 0xFFD0, 0x0012, 0x0012, 0x0032, 0x0000,
};
static s16 D_8082AF74[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AF78[] = {
    0x000F, 0x0028, 0x000B, 0x002D, 0x0034, 0x0025, 0x0024, 0x0039, 0x0036, 0x0021, 0x001F,
    0x002D, 0x0020, 0x002A, 0x0031, 0xFFF6, 0x001F, 0x001B, 0x000F, 0xFFCF, 0x0008, 0x0026,
    0x0007, 0x002F, 0x001E, 0x0001, 0xFFF7, 0x0019, 0x0000, 0x0001, 0xFFE0, 0xFFE6,
};
static s16 D_8082AFB8[] = {
    0x0024, 0x000A, 0x000A, 0xFFFA, 0xFFFA, 0x0000,
};
static s16 D_8082AFC4[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AFC8[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AFCC[] = {
    0x0055, 0x0055, 0x0010, 0x0018, 0x0018, 0x0018, 0x0010, 0x0010, 0x0010,
    0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0018, 0x0000,
};
static s16 D_8082AFF0[] = {
    0x0000,
    0x0000,
};
static s16 D_8082AFF4[] = {
    0x0010, 0x0030, 0x0030, 0x0010, 0x0010, 0x0000,
};

static s16* D_8082B000[] = {
    D_8082AE90, D_8082AE94, D_8082AE98, D_8082AEBC, D_8082AEC0, D_8082AF00,
};

static s16* D_8082B018[] = {
    D_8082AF0C, D_8082AF10, D_8082AF14, D_8082AF38, D_8082AAEC, D_8082AF3C,
};

static s16* D_8082B030[] = {
    D_8082AF48, D_8082AF4C, D_8082AF50, D_8082AF74, D_8082AF78, D_8082AFB8,
};

static s16* D_8082B048[] = {
    D_8082AFC4, D_8082AFC8, D_8082AFCC, D_8082AFF0, D_8082AB2C, D_8082AFF4,
};

static s16 D_8082B060[] = {
    0xFFC6, 0x000B, 0x001E, 0x001E, 0x000F, 0x0026, 0xFFC2, 0x003C, 0x003D, 0xFFB2, 0xFED4,
    0xFFAA, 0xFFBF, 0xFED4, 0xFED4, 0xFFEB, 0x000E, 0x000D, 0x0014, 0xFFDE, 0xFED4, 0x0000,
};

static s16 D_8082B08C[] = {
    0x0059, 0x0014, 0x000E, 0x0023, 0x0020, 0x0011, 0x0032, 0x0010, 0x0015, 0x0014, 0xFFFF,
    0x0020, 0x0010, 0xFFFF, 0xFFFF, 0x0013, 0x0013, 0x0015, 0x0010, 0x0014, 0xFFFF, 0x0000,
};

static s16 D_8082B0B8[] = {
    0x0001, 0x000F, 0x0014, 0x0009, 0xFFE2, 0xFFEF, 0xFFDE, 0x000F, 0x001E, 0x0001, 0xFED4,
    0x002A, 0x0007, 0xFED4, 0xFED4, 0x0018, 0x0024, 0x0035, 0x0025, 0xFFF3, 0xFED4, 0x0000,
};

static s16 D_8082B0E4[] = {
    0x0024, 0x000F, 0x0010, 0x0017, 0x0017, 0x0010, 0x0018, 0x000D, 0x0011, 0x0012, 0x0001,
    0x0019, 0x000D, 0x0001, 0x0001, 0x000D, 0x0015, 0x000F, 0x000D, 0x000C, 0x0001, 0x0000,
};

static const char* gPageVtxColorCvars[][4] = {
    {
        CVAR_COSMETIC("Kaleido.ItemSelA.Value"),
        CVAR_COSMETIC("Kaleido.ItemSelB.Value"),
        CVAR_COSMETIC("Kaleido.ItemSelC.Value"),
        CVAR_COSMETIC("Kaleido.ItemSelD.Value"),
    },
    {
        CVAR_COSMETIC("Kaleido.EquipSelA.Value"),
        CVAR_COSMETIC("Kaleido.EquipSelB.Value"),
        CVAR_COSMETIC("Kaleido.EquipSelC.Value"),
        CVAR_COSMETIC("Kaleido.EquipSelD.Value"),
    },
    {
        CVAR_COSMETIC("Kaleido.MapSelDunA.Value"),
        CVAR_COSMETIC("Kaleido.MapSelDunB.Value"),
        CVAR_COSMETIC("Kaleido.MapSelDunC.Value"),
        CVAR_COSMETIC("Kaleido.MapSelDunD.Value"),
    },
    {
        CVAR_COSMETIC("Kaleido.QuestStatusA.Value"),
        CVAR_COSMETIC("Kaleido.QuestStatusB.Value"),
        CVAR_COSMETIC("Kaleido.QuestStatusC.Value"),
        CVAR_COSMETIC("Kaleido.QuestStatusD.Value"),
    },
    {
        CVAR_COSMETIC("Kaleido.MapSelectA.Value"),
        CVAR_COSMETIC("Kaleido.MapSelectB.Value"),
        CVAR_COSMETIC("Kaleido.MapSelectC.Value"),
        CVAR_COSMETIC("Kaleido.MapSelectD.Value"),
    },
    {
        CVAR_COSMETIC("Kaleido.SaveA.Value"),
        CVAR_COSMETIC("Kaleido.SaveB.Value"),
        CVAR_COSMETIC("Kaleido.SaveC.Value"),
        CVAR_COSMETIC("Kaleido.SaveD.Value"),
    },
};

s16 func_80823A0C(PlayState* play, Vtx* vtx, s16 pageIndex, s16 arg3) {
    static s16 D_8082B110 = 0;
    static s16 D_8082B114 = 1;
    static s16 D_8082B118 = 0;
    static const Color_RGBA8 pageColors[][4] = {
        {
            { 10, 50, 80, 255 },
            { 70, 100, 130, 255 },
            { 70, 100, 130, 255 },
            { 10, 50, 80, 255 },
        },
        {
            { 10, 50, 40, 255 },
            { 90, 100, 60, 255 },
            { 90, 100, 60, 255 },
            { 10, 50, 40, 255 },
        },
        {
            { 80, 40, 30, 255 },
            { 140, 60, 60, 255 },
            { 140, 60, 60, 255 },
            { 80, 40, 30, 255 },
        },
        {
            { 80, 80, 50, 255 },
            { 120, 120, 70, 255 },
            { 120, 120, 70, 255 },
            { 80, 80, 50, 255 },
        },
        {
            { 80, 40, 30, 255 },
            { 140, 60, 60, 255 },
            { 140, 60, 60, 255 },
            { 80, 40, 30, 255 },
        },
        {
            { 50, 50, 50, 255 },
            { 110, 110, 110, 255 },
            { 110, 110, 110, 255 },
            { 50, 50, 50, 255 },
        },
    };
    PauseContext* pauseCtx = &play->pauseCtx;
    s16* ptr1;
    s16* ptr2;
    s16* ptr3;
    s16* ptr4;
    s16 phi_s2;
    s16 phi_t0;
    s16 phi_a1;
    s16 phi_a2;
    s16 colorIndex; // Also used for other things.
    s16 vtxIndex;

    phi_t0 = -200;

    for (vtxIndex = 0, colorIndex = 0; colorIndex < 3; colorIndex++) {
        phi_t0 += 80;

        for (phi_a1 = 80, phi_a2 = 0; phi_a2 < 5; phi_a2++, vtxIndex += 4, phi_a1 -= 32) {
            vtx[vtxIndex + 0].v.ob[0] = vtx[vtxIndex + 2].v.ob[0] = phi_t0;

            vtx[vtxIndex + 1].v.ob[0] = vtx[vtxIndex + 3].v.ob[0] = vtx[vtxIndex + 0].v.ob[0] + 80;

            vtx[vtxIndex + 0].v.ob[1] = vtx[vtxIndex + 1].v.ob[1] = phi_a1 + pauseCtx->offsetY;

            vtx[vtxIndex + 2].v.ob[1] = vtx[vtxIndex + 3].v.ob[1] = vtx[vtxIndex + 0].v.ob[1] - 32;

            vtx[vtxIndex + 0].v.ob[2] = vtx[vtxIndex + 1].v.ob[2] = vtx[vtxIndex + 2].v.ob[2] =
                vtx[vtxIndex + 3].v.ob[2] = 0;

            vtx[vtxIndex + 0].v.flag = 0;
            vtx[vtxIndex + 1].v.flag = 0;
            vtx[vtxIndex + 2].v.flag = 0;
            vtx[vtxIndex + 3].v.flag = 0;

            vtx[vtxIndex + 0].v.tc[0] = vtx[vtxIndex + 0].v.tc[1] = vtx[vtxIndex + 1].v.tc[1] =
                vtx[vtxIndex + 2].v.tc[0] = 0;

            vtx[vtxIndex + 1].v.tc[0] = vtx[vtxIndex + 3].v.tc[0] = 0xA00;

            vtx[vtxIndex + 2].v.tc[1] = vtx[vtxIndex + 3].v.tc[1] = 0x400;

            // Color in the pages. Pages are drawn in groups. Each group is faded to the next. There are 4 total colors,
            // 1/4 and 2/3 are the same creating a mirrored color set.
            //  TODO, go from 0,1,2,3 to 0,1,1,0 to only use two colors instead of 4.
            Color_RGBA8 color =
                CVarGetColor(gPageVtxColorCvars[pageIndex][colorIndex], pageColors[pageIndex][colorIndex]);
            Color_RGBA8 colorb =
                CVarGetColor(gPageVtxColorCvars[pageIndex][colorIndex + 1], pageColors[pageIndex][colorIndex + 1]);
            vtx[vtxIndex + 0].v.cn[0] = vtx[vtxIndex + 2].v.cn[0] =
                color.r; // sPageVtxColorR[pageIndex][colorIndex + 0];

            vtx[vtxIndex + 0].v.cn[1] = vtx[vtxIndex + 2].v.cn[1] =
                color.g; // sPageVtxColorG[pageIndex][colorIndex + 0];

            vtx[vtxIndex + 0].v.cn[2] = vtx[vtxIndex + 2].v.cn[2] =
                color.b; // sPageVtxColorB[pageIndex][colorIndex + 0];

            vtx[vtxIndex + 1].v.cn[0] = vtx[vtxIndex + 3].v.cn[0] =
                colorb.r; // sPageVtxColorR[pageIndex][colorIndex + 1];

            vtx[vtxIndex + 1].v.cn[1] = vtx[vtxIndex + 3].v.cn[1] =
                colorb.g; // sPageVtxColorG[pageIndex][colorIndex + 1];

            vtx[vtxIndex + 1].v.cn[2] = vtx[vtxIndex + 3].v.cn[2] =
                colorb.b; // sPageVtxColorB[pageIndex][colorIndex + 1];

            vtx[vtxIndex + 0].v.cn[3] = vtx[vtxIndex + 2].v.cn[3] = vtx[vtxIndex + 1].v.cn[3] =
                vtx[vtxIndex + 3].v.cn[3] = pauseCtx->alpha;
        }
    }

    phi_s2 = vtxIndex;

    if (arg3 != 0) {
        ptr1 = D_8082B000[pageIndex];
        ptr2 = D_8082B018[pageIndex];
        ptr3 = D_8082B030[pageIndex];
        ptr4 = D_8082B048[pageIndex];

        for (colorIndex = 0; colorIndex < arg3; colorIndex++, vtxIndex += 4) {
            vtx[vtxIndex + 2].v.ob[0] = vtx[vtxIndex + 0].v.ob[0] = ptr1[colorIndex];

            vtx[vtxIndex + 1].v.ob[0] = vtx[vtxIndex + 3].v.ob[0] = vtx[vtxIndex + 0].v.ob[0] + ptr2[colorIndex];

            if (!((pauseCtx->state >= 8) && (pauseCtx->state <= 0x11))) {
                vtx[vtxIndex + 0].v.ob[1] = vtx[vtxIndex + 1].v.ob[1] = ptr3[colorIndex] + pauseCtx->offsetY;
            } else {
                vtx[vtxIndex + 0].v.ob[1] = vtx[vtxIndex + 1].v.ob[1] = YREG(60 + colorIndex) + pauseCtx->offsetY;
            }

            vtx[vtxIndex + 2].v.ob[1] = vtx[vtxIndex + 3].v.ob[1] = vtx[vtxIndex + 0].v.ob[1] - ptr4[colorIndex];

            vtx[vtxIndex + 0].v.ob[2] = vtx[vtxIndex + 1].v.ob[2] = vtx[vtxIndex + 2].v.ob[2] =
                vtx[vtxIndex + 3].v.ob[2] = 0;

            vtx[vtxIndex + 0].v.flag = vtx[vtxIndex + 1].v.flag = vtx[vtxIndex + 2].v.flag = vtx[vtxIndex + 3].v.flag =
                0;

            vtx[vtxIndex + 0].v.tc[0] = vtx[vtxIndex + 0].v.tc[1] = vtx[vtxIndex + 1].v.tc[1] =
                vtx[vtxIndex + 2].v.tc[0] = 0;

            vtx[vtxIndex + 1].v.tc[0] = vtx[vtxIndex + 3].v.tc[0] = ptr2[colorIndex] << 5;

            vtx[vtxIndex + 2].v.tc[1] = vtx[vtxIndex + 3].v.tc[1] = ptr4[colorIndex] << 5;

            vtx[vtxIndex + 0].v.cn[0] = vtx[vtxIndex + 2].v.cn[0] = vtx[vtxIndex + 0].v.cn[1] =
                vtx[vtxIndex + 2].v.cn[1] = vtx[vtxIndex + 0].v.cn[2] = vtx[vtxIndex + 2].v.cn[2] =
                    vtx[vtxIndex + 1].v.cn[0] = vtx[vtxIndex + 3].v.cn[0] = vtx[vtxIndex + 1].v.cn[1] =
                        vtx[vtxIndex + 3].v.cn[1] = vtx[vtxIndex + 1].v.cn[2] = vtx[vtxIndex + 3].v.cn[2] = 255;

            vtx[vtxIndex + 0].v.cn[3] = vtx[vtxIndex + 2].v.cn[3] = vtx[vtxIndex + 1].v.cn[3] =
                vtx[vtxIndex + 3].v.cn[3] = pauseCtx->alpha;
        }

        if (pageIndex == 4) {
            vtxIndex -= 12;

            colorIndex = ((gSaveContext.worldMapArea >= 0) && (gSaveContext.worldMapArea < 22))
                             ? gSaveContext.worldMapArea
                             : 21;

            vtx[vtxIndex + 0].v.ob[0] = vtx[vtxIndex + 2].v.ob[0] = D_8082B060[colorIndex];

            if (colorIndex) {}

            vtx[vtxIndex + 1].v.ob[0] = vtx[vtxIndex + 3].v.ob[0] = vtx[vtxIndex + 0].v.ob[0] + D_8082B08C[colorIndex];

            vtx[vtxIndex + 0].v.ob[1] = vtx[vtxIndex + 1].v.ob[1] = D_8082B0B8[colorIndex] + pauseCtx->offsetY;

            vtx[vtxIndex + 2].v.ob[1] = vtx[vtxIndex + 3].v.ob[1] = vtx[vtxIndex + 0].v.ob[1] - D_8082B0E4[colorIndex];

            vtxIndex += 12;

            if (pauseCtx->tradeQuestLocation != 0xFF) {
                if (D_8082B114 == 0) {
                    D_8082B118++;
                    switch (D_8082B118) {
                        case 1:
                            D_8082B110 = 3;
                            D_8082B114 = 8;
                            break;
                        case 2:
                            D_8082B110 = 0;
                            D_8082B114 = 6;
                            D_8082B118 = 0;
                            break;
                    }
                } else {
                    D_8082B114--;
                }

                colorIndex = phi_s2 + (pauseCtx->tradeQuestLocation * 4) + 64;
                phi_a2 = phi_s2 + 116;

                vtx[phi_a2 + 0].v.ob[0] = vtx[phi_a2 + 2].v.ob[0] = vtx[colorIndex + 0].v.ob[0];

                vtx[phi_a2 + 1].v.ob[0] = vtx[phi_a2 + 3].v.ob[0] = vtx[phi_a2 + 0].v.ob[0] + 8;

                vtx[phi_a2 + 0].v.ob[1] = vtx[phi_a2 + 1].v.ob[1] = vtx[colorIndex + 0].v.ob[1] - D_8082B110 + 10;

                vtx[phi_a2 + 0].v.ob[2] = vtx[phi_a2 + 1].v.ob[2] = vtx[phi_a2 + 2].v.ob[2] = vtx[phi_a2 + 3].v.ob[2] =
                    0;

                vtx[phi_a2 + 2].v.ob[1] = vtx[phi_a2 + 3].v.ob[1] = vtx[phi_a2 + 0].v.ob[1] - 8;

                vtx[phi_a2 + 0].v.flag = vtx[phi_a2 + 1].v.flag = vtx[phi_a2 + 2].v.flag = vtx[phi_a2 + 3].v.flag = 0;

                vtx[vtxIndex].v.tc[0] = vtx[vtxIndex].v.tc[1] = vtx[phi_a2 + 1].v.tc[1] = vtx[phi_a2 + 2].v.tc[0] = 0;

                vtx[phi_a2 + 1].v.tc[0] = vtx[phi_a2 + 3].v.tc[0] = 0x100;

                vtx[phi_a2 + 2].v.tc[1] = vtx[phi_a2 + 3].v.tc[1] = 0x100;

                vtx[phi_a2 + 0].v.cn[0] = vtx[phi_a2 + 2].v.cn[0] = vtx[phi_a2 + 0].v.cn[1] = vtx[phi_a2 + 2].v.cn[1] =
                    vtx[phi_a2 + 0].v.cn[2] = vtx[phi_a2 + 2].v.cn[2] = vtx[phi_a2 + 1].v.cn[0] =
                        vtx[phi_a2 + 3].v.cn[0] = vtx[phi_a2 + 1].v.cn[1] = vtx[phi_a2 + 3].v.cn[1] =
                            vtx[phi_a2 + 1].v.cn[2] = vtx[phi_a2 + 3].v.cn[2] = 255;

                vtx[phi_a2 + 0].v.cn[3] = vtx[phi_a2 + 2].v.cn[3] = vtx[phi_a2 + 1].v.cn[3] = vtx[phi_a2 + 3].v.cn[3] =
                    pauseCtx->alpha;
            }
        }
    }

    return vtxIndex;
}

static s16 D_8082B11C[] = { 0, 4, 8, 12, 24, 32, 56 };

static s16 D_8082B11C_all[] = { 0,  4,  8,  12, 16, 20, 24, 28, 32, 36, 40, 44,
                                48, 52, 56, 60, 64, 68, 72, 76, 80, 84, 88, 96 };

static s16 D_8082B12C[] = { -114, 12, 44, 76 };

static u8 D_8082B134[] = { 1, 5, 9, 13 };

static s16 D_8082B138[] = {
    74,  74,  46,  18,  18,  46,   -108, -90,  -72, -54, -36, -18, -108, -90, -72, -54,
    -36, -18, 20,  46,  72,  -110, -86,  -110, -54, -98, -86, -74, -62,  -50, -38, -26,
    -14, -98, -86, -74, -62, -50,  -38,  -26,  -14, -88, -81, -72, -90,  -83, -74,
};

static s16 D_8082B198[] = {
    38, 6,   -12, 6,   38,  56,  -20, -20, -20, -20, -20, -20, 2,   2,   2,   2,   2,   2,  -46, -46, -46, 58, 58, 34,
    58, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, 34, 34,  34,  36,  36, 36,
};

static s16 D_8082B1F8[] = {
    24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
    48, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
};

void KaleidoScope_InitVertices(PlayState* play, GraphicsContext* gfxCtx) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s16 phi_t1;
    s16 phi_t2;
    s16 phi_t2_2;
    s16 phi_t3;
    s16 phi_t4;
    s16 phi_t5;

    pauseCtx->offsetY = 0;

    if ((pauseCtx->state == 4) || (pauseCtx->state >= 0x12) ||
        ((pauseCtx->state == 7) && ((pauseCtx->unk_1EC == 2) || (pauseCtx->unk_1EC == 5))) ||
        ((pauseCtx->state >= 8) && (pauseCtx->state <= 0xD))) {
        pauseCtx->offsetY = 80;
    }

    pauseCtx->itemPageVtx = Graph_Alloc(gfxCtx, 60 * sizeof(Vtx));
    func_80823A0C(play, pauseCtx->itemPageVtx, 0, 0);

    pauseCtx->equipPageVtx = Graph_Alloc(gfxCtx, 60 * sizeof(Vtx));
    func_80823A0C(play, pauseCtx->equipPageVtx, 1, 0);

    if (!sInDungeonScene) {
        pauseCtx->mapPageVtx = Graph_Alloc(gfxCtx, 248 * sizeof(Vtx));
        phi_t3 = func_80823A0C(play, pauseCtx->mapPageVtx, 4, 32);

        for (phi_t2 = 0, phi_t5 = 58; phi_t2 < 15; phi_t2++, phi_t3 += 4, phi_t5 -= 9) {
            pauseCtx->mapPageVtx[phi_t3 + 2].v.ob[0] = -108;
            pauseCtx->mapPageVtx[phi_t3 + 0].v.ob[0] = pauseCtx->mapPageVtx[phi_t3 + 2].v.ob[0];

            pauseCtx->mapPageVtx[phi_t3 + 1].v.ob[0] = pauseCtx->mapPageVtx[phi_t3 + 3].v.ob[0] =
                pauseCtx->mapPageVtx[phi_t3 + 0].v.ob[0] + 216;

            pauseCtx->mapPageVtx[phi_t3 + 0].v.ob[1] = pauseCtx->mapPageVtx[phi_t3 + 1].v.ob[1] =
                phi_t5 + pauseCtx->offsetY;

            pauseCtx->mapPageVtx[phi_t3 + 2].v.ob[1] = pauseCtx->mapPageVtx[phi_t3 + 3].v.ob[1] =
                pauseCtx->mapPageVtx[phi_t3 + 0].v.ob[1] - 9;

            pauseCtx->mapPageVtx[phi_t3 + 0].v.ob[2] = pauseCtx->mapPageVtx[phi_t3 + 1].v.ob[2] =
                pauseCtx->mapPageVtx[phi_t3 + 2].v.ob[2] = pauseCtx->mapPageVtx[phi_t3 + 3].v.ob[2] = 0;

            pauseCtx->mapPageVtx[phi_t3 + 0].v.flag = pauseCtx->mapPageVtx[phi_t3 + 1].v.flag =
                pauseCtx->mapPageVtx[phi_t3 + 2].v.flag = pauseCtx->mapPageVtx[phi_t3 + 3].v.flag = 0;

            pauseCtx->mapPageVtx[phi_t3 + 0].v.tc[0] = pauseCtx->mapPageVtx[phi_t3 + 0].v.tc[1] =
                pauseCtx->mapPageVtx[phi_t3 + 1].v.tc[1] = pauseCtx->mapPageVtx[phi_t3 + 2].v.tc[0] = 0;

            pauseCtx->mapPageVtx[phi_t3 + 1].v.tc[0] = pauseCtx->mapPageVtx[phi_t3 + 3].v.tc[0] = 0x1B00;

            pauseCtx->mapPageVtx[phi_t3 + 2].v.tc[1] = pauseCtx->mapPageVtx[phi_t3 + 3].v.tc[1] = 0x120;

            pauseCtx->mapPageVtx[phi_t3 + 0].v.cn[0] = pauseCtx->mapPageVtx[phi_t3 + 2].v.cn[0] =
                pauseCtx->mapPageVtx[phi_t3 + 0].v.cn[1] = pauseCtx->mapPageVtx[phi_t3 + 2].v.cn[1] =
                    pauseCtx->mapPageVtx[phi_t3 + 0].v.cn[2] = pauseCtx->mapPageVtx[phi_t3 + 2].v.cn[2] =
                        pauseCtx->mapPageVtx[phi_t3 + 1].v.cn[0] = pauseCtx->mapPageVtx[phi_t3 + 3].v.cn[0] =
                            pauseCtx->mapPageVtx[phi_t3 + 1].v.cn[1] = pauseCtx->mapPageVtx[phi_t3 + 3].v.cn[1] =
                                pauseCtx->mapPageVtx[phi_t3 + 1].v.cn[2] = pauseCtx->mapPageVtx[phi_t3 + 3].v.cn[2] =
                                    pauseCtx->mapPageVtx[phi_t3 + 0].v.cn[3] =
                                        pauseCtx->mapPageVtx[phi_t3 + 2].v.cn[3] =
                                            pauseCtx->mapPageVtx[phi_t3 + 1].v.cn[3] =
                                                pauseCtx->mapPageVtx[phi_t3 + 3].v.cn[3] = pauseCtx->alpha;
        }

        pauseCtx->mapPageVtx[phi_t3 - 2].v.ob[1] = pauseCtx->mapPageVtx[phi_t3 - 1].v.ob[1] =
            pauseCtx->mapPageVtx[phi_t3 - 4].v.ob[1] - 2;

        pauseCtx->mapPageVtx[phi_t3 - 2].v.tc[1] = pauseCtx->mapPageVtx[phi_t3 - 1].v.tc[1] = 0x40;
    } else {
        pauseCtx->mapPageVtx = Graph_Alloc(gfxCtx, 128 * sizeof(Vtx));
        func_80823A0C(play, pauseCtx->mapPageVtx, 2, 17);
    }

    pauseCtx->questPageVtx = Graph_Alloc(gfxCtx, 60 * sizeof(Vtx));
    func_80823A0C(play, pauseCtx->questPageVtx, 3, 0);

    pauseCtx->cursorVtx = Graph_Alloc(gfxCtx, 20 * sizeof(Vtx));

    for (phi_t2 = 0; phi_t2 < 20; phi_t2++) {
        pauseCtx->cursorVtx[phi_t2].v.ob[0] = pauseCtx->cursorVtx[phi_t2].v.ob[1] =
            pauseCtx->cursorVtx[phi_t2].v.ob[2] = 0;

        pauseCtx->cursorVtx[phi_t2].v.flag = 0;

        pauseCtx->cursorVtx[phi_t2].v.tc[0] = pauseCtx->cursorVtx[phi_t2].v.tc[1] = 0;

        pauseCtx->cursorVtx[phi_t2].v.cn[0] = pauseCtx->cursorVtx[phi_t2].v.cn[1] =
            pauseCtx->cursorVtx[phi_t2].v.cn[2] = pauseCtx->cursorVtx[phi_t2].v.cn[3] = 255;
    }

    pauseCtx->cursorVtx[1].v.tc[0] = pauseCtx->cursorVtx[2].v.tc[1] = pauseCtx->cursorVtx[3].v.tc[0] =
        pauseCtx->cursorVtx[3].v.tc[1] = pauseCtx->cursorVtx[5].v.tc[0] = pauseCtx->cursorVtx[6].v.tc[1] =
            pauseCtx->cursorVtx[7].v.tc[0] = pauseCtx->cursorVtx[7].v.tc[1] = pauseCtx->cursorVtx[9].v.tc[0] =
                pauseCtx->cursorVtx[10].v.tc[1] = pauseCtx->cursorVtx[11].v.tc[0] = pauseCtx->cursorVtx[11].v.tc[1] =
                    pauseCtx->cursorVtx[13].v.tc[0] = pauseCtx->cursorVtx[14].v.tc[1] =
                        pauseCtx->cursorVtx[15].v.tc[0] = pauseCtx->cursorVtx[15].v.tc[1] = 0x200;

    pauseCtx->cursorVtx[17].v.tc[0] = pauseCtx->cursorVtx[18].v.tc[1] = pauseCtx->cursorVtx[19].v.tc[0] =
        pauseCtx->cursorVtx[19].v.tc[1] = 0x400;

    // 24 items, 7 "item selected" backgrounds, 14 ammo digits (2 each for 7 items) -- then 4 vertices for each
    pauseCtx->itemVtx = Graph_Alloc(
        gfxCtx, (24 + 7 +
                 2 * (CVarGetInteger(CVAR_ENHANCEMENT("BetterAmmoRendering"), 0) ? ARRAY_COUNT(D_8082B11C_all)
                                                                                 : ARRAY_COUNT(D_8082B11C))) *
                    4 * sizeof(Vtx));

    for (phi_t4 = 0, phi_t2 = 0, phi_t5 = 58; phi_t4 < 4; phi_t4++, phi_t5 -= 32) {
        for (phi_t1 = -96, phi_t3 = 0; phi_t3 < 6; phi_t3++, phi_t2 += 4, phi_t1 += 32) {
            // Position from the layout table (z_kaleido_item.c): icon center -> top-left corner.
            {
                s16 slotIdx = phi_t4 * 6 + phi_t3;
                s16 iconSize = KaleidoScope_GetItemSlotIconSize(slotIdx);

                pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 2].v.ob[0] =
                    gKaleidoItemSlotLayout[slotIdx][0] - iconSize / 2;

                pauseCtx->itemVtx[phi_t2 + 1].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[0] =
                    pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] + iconSize;

                pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[1] =
                    gKaleidoItemSlotLayout[slotIdx][1] + iconSize / 2 + pauseCtx->offsetY;

                pauseCtx->itemVtx[phi_t2 + 2].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[1] =
                    pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] - iconSize;
            }

            pauseCtx->itemVtx[phi_t2 + 0].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[2] =
                pauseCtx->itemVtx[phi_t2 + 2].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[2] = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.flag = pauseCtx->itemVtx[phi_t2 + 1].v.flag =
                pauseCtx->itemVtx[phi_t2 + 2].v.flag = pauseCtx->itemVtx[phi_t2 + 3].v.flag = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 0].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 1].v.tc[1] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[0] = 0;

            pauseCtx->itemVtx[phi_t2 + 1].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 3].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 3].v.tc[1] = 0x400;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[0] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[0] =
                    pauseCtx->itemVtx[phi_t2 + 0].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[1] =
                        pauseCtx->itemVtx[phi_t2 + 2].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[1] =
                            pauseCtx->itemVtx[phi_t2 + 0].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[2] =
                                pauseCtx->itemVtx[phi_t2 + 2].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[2] = 255;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[3] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[3] = 255;
        }
    }

    for (phi_t3 = 1; phi_t3 < ARRAY_COUNT(gSaveContext.equips.buttonItems); phi_t3++, phi_t2 += 4) {
        if (gSaveContext.equips.cButtonSlots[phi_t3 - 1] < 24 &&
            ((phi_t3 < 4) || RemakeControls_DpadEquipsActive() || ControllerHud_DpadEquipsEnabled())) {
            phi_t4 = gSaveContext.equips.cButtonSlots[phi_t3 - 1] * 4;

            pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 2].v.ob[0] =
                pauseCtx->itemVtx[phi_t4].v.ob[0] - 2;

            phi_t1 = pauseCtx->itemVtx[phi_t4 + 1].v.ob[0] - pauseCtx->itemVtx[phi_t4].v.ob[0] + 4;

            pauseCtx->itemVtx[phi_t2 + 1].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[0] =
                pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] + phi_t1;

            pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[1] =
                pauseCtx->itemVtx[phi_t4].v.ob[1] + 2;

            pauseCtx->itemVtx[phi_t2 + 2].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[1] =
                pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] - phi_t1;

            pauseCtx->itemVtx[phi_t2 + 0].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[2] =
                pauseCtx->itemVtx[phi_t2 + 2].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[2] = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.flag = pauseCtx->itemVtx[phi_t2 + 1].v.flag =
                pauseCtx->itemVtx[phi_t2 + 2].v.flag = pauseCtx->itemVtx[phi_t2 + 3].v.flag = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 0].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 1].v.tc[1] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[0] = 0;

            pauseCtx->itemVtx[phi_t2 + 1].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 3].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 3].v.tc[1] = 0x400;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[0] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[0] =
                    pauseCtx->itemVtx[phi_t2 + 0].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[1] =
                        pauseCtx->itemVtx[phi_t2 + 2].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[1] =
                            pauseCtx->itemVtx[phi_t2 + 0].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[2] =
                                pauseCtx->itemVtx[phi_t2 + 2].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[2] = 255;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[3] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[3] = pauseCtx->alpha;
        } else {
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 2].v.ob[0] = -300;

            pauseCtx->itemVtx[phi_t2 + 1].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[0] =
                pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] + 32;

            pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[1] = 300;

            pauseCtx->itemVtx[phi_t2 + 2].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[1] =
                pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] - 32;
        }
    }

    u8 gBetterAmmoRendering = CVarGetInteger(CVAR_ENHANCEMENT("BetterAmmoRendering"), 0);

    for (phi_t3 = 0; phi_t3 < (gBetterAmmoRendering ? ARRAY_COUNT(D_8082B11C_all) : ARRAY_COUNT(D_8082B11C));
         phi_t3++) {
        phi_t4 = gBetterAmmoRendering ? D_8082B11C_all[phi_t3] : D_8082B11C[phi_t3];

        pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 2].v.ob[0] =
            KaleidoScope_GetItemSlotFrameRight(phi_t4 >> 2) - 16;

        pauseCtx->itemVtx[phi_t2 + 1].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[0] =
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] + 8;

        pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[1] =
            KaleidoScope_GetItemSlotFrameBottom(phi_t4 >> 2) + 10 + pauseCtx->offsetY;

        pauseCtx->itemVtx[phi_t2 + 2].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[1] =
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[1] - 8;

        pauseCtx->itemVtx[phi_t2 + 4].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 6].v.ob[0] =
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[0] + 6;

        pauseCtx->itemVtx[phi_t2 + 5].v.ob[0] = pauseCtx->itemVtx[phi_t2 + 7].v.ob[0] =
            pauseCtx->itemVtx[phi_t2 + 4].v.ob[0] + 8;

        pauseCtx->itemVtx[phi_t2 + 4].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 5].v.ob[1] =
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[1];

        pauseCtx->itemVtx[phi_t2 + 6].v.ob[1] = pauseCtx->itemVtx[phi_t2 + 7].v.ob[1] =
            pauseCtx->itemVtx[phi_t2 + 4].v.ob[1] - 8;

        for (phi_t4 = 0; phi_t4 < 2; phi_t4++, phi_t2 += 4) {
            pauseCtx->itemVtx[phi_t2 + 0].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 1].v.ob[2] =
                pauseCtx->itemVtx[phi_t2 + 2].v.ob[2] = pauseCtx->itemVtx[phi_t2 + 3].v.ob[2] = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.flag = pauseCtx->itemVtx[phi_t2 + 1].v.flag =
                pauseCtx->itemVtx[phi_t2 + 2].v.flag = pauseCtx->itemVtx[phi_t2 + 3].v.flag = 0;

            pauseCtx->itemVtx[phi_t2 + 0].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 0].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 1].v.tc[1] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[0] = 0;

            pauseCtx->itemVtx[phi_t2 + 1].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 2].v.tc[1] =
                pauseCtx->itemVtx[phi_t2 + 3].v.tc[0] = pauseCtx->itemVtx[phi_t2 + 3].v.tc[1] = 0x100;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[0] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[0] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[0] =
                    pauseCtx->itemVtx[phi_t2 + 0].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[1] =
                        pauseCtx->itemVtx[phi_t2 + 2].v.cn[1] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[1] =
                            pauseCtx->itemVtx[phi_t2 + 0].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[2] =
                                pauseCtx->itemVtx[phi_t2 + 2].v.cn[2] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[2] = 255;

            pauseCtx->itemVtx[phi_t2 + 0].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 1].v.cn[3] =
                pauseCtx->itemVtx[phi_t2 + 2].v.cn[3] = pauseCtx->itemVtx[phi_t2 + 3].v.cn[3] = pauseCtx->alpha;
        }
    }

    pauseCtx->equipVtx = Graph_Alloc(gfxCtx, 112 * sizeof(Vtx));

    for (phi_t4 = 0, phi_t2 = 0, phi_t5 = 58; phi_t2 < 4; phi_t2++, phi_t5 -= 32) {
        for (phi_t3 = 0; phi_t3 < 4; phi_t3++, phi_t4 += 4) {
            pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 2].v.ob[0] = D_8082B12C[phi_t3] + 2;

            pauseCtx->equipVtx[phi_t4 + 1].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[0] =
                pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] + 28;

            pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[1] =
                phi_t5 + pauseCtx->offsetY - 2;

            pauseCtx->equipVtx[phi_t4 + 2].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[1] =
                pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] - 28;

            pauseCtx->equipVtx[phi_t4 + 0].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[2] =
                pauseCtx->equipVtx[phi_t4 + 2].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[2] = 0;

            pauseCtx->equipVtx[phi_t4 + 0].v.flag = pauseCtx->equipVtx[phi_t4 + 1].v.flag =
                pauseCtx->equipVtx[phi_t4 + 2].v.flag = pauseCtx->equipVtx[phi_t4 + 3].v.flag = 0;

            pauseCtx->equipVtx[phi_t4 + 0].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 0].v.tc[1] =
                pauseCtx->equipVtx[phi_t4 + 1].v.tc[1] = pauseCtx->equipVtx[phi_t4 + 2].v.tc[0] = 0;

            pauseCtx->equipVtx[phi_t4 + 1].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 2].v.tc[1] =
                pauseCtx->equipVtx[phi_t4 + 3].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 3].v.tc[1] = 0x400;

            pauseCtx->equipVtx[phi_t4 + 0].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[0] =
                pauseCtx->equipVtx[phi_t4 + 2].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[0] =
                    pauseCtx->equipVtx[phi_t4 + 0].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[1] =
                        pauseCtx->equipVtx[phi_t4 + 2].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[1] =
                            pauseCtx->equipVtx[phi_t4 + 0].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[2] =
                                pauseCtx->equipVtx[phi_t4 + 2].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[2] = 255;

            pauseCtx->equipVtx[phi_t4 + 0].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[3] =
                pauseCtx->equipVtx[phi_t4 + 2].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[3] = pauseCtx->alpha;
        }
    }

    // Tabbed menu: each equipment slot comes from the layout table (z_kaleido_equipment.c)
    if (KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
        s16 slot;
        s16 slotX;
        s16 slotY;
        s16 iconHalf;

        for (slot = 0; slot < 16; slot++) {
            Vtx* v = &pauseCtx->equipVtx[slot * 4];

            // Each row has its own icon size (swords > shields > tunics)
            iconHalf = KaleidoScope_GetEquipSlotIconSize(slot) / 2;
            KaleidoScope_GetEquipSlotCenter(slot, &slotX, &slotY);

            v[0].v.ob[0] = v[2].v.ob[0] = slotX - iconHalf;
            v[1].v.ob[0] = v[3].v.ob[0] = slotX + iconHalf;
            v[0].v.ob[1] = v[1].v.ob[1] = slotY + iconHalf + pauseCtx->offsetY;
            v[2].v.ob[1] = v[3].v.ob[1] = slotY - iconHalf + pauseCtx->offsetY;
        }
    }

    for (phi_t3 = 0; phi_t3 < 4; phi_t3++, phi_t4 += 4) {
        if (CUR_EQUIP_VALUE(phi_t3) != 0) {
            phi_t2 = (CUR_EQUIP_VALUE(phi_t3) + D_8082B134[phi_t3] - 1) * 4;

            pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 2].v.ob[0] =
                pauseCtx->equipVtx[phi_t2].v.ob[0] - 2;

            pauseCtx->equipVtx[phi_t4 + 1].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[0] =
                pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] + 32;

            pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[1] =
                pauseCtx->equipVtx[phi_t2].v.ob[1] + 2;

            pauseCtx->equipVtx[phi_t4 + 2].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[1] =
                pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] - 32;

            pauseCtx->equipVtx[phi_t4 + 0].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[2] =
                pauseCtx->equipVtx[phi_t4 + 2].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[2] = 0;

            pauseCtx->equipVtx[phi_t4 + 0].v.flag = pauseCtx->equipVtx[phi_t4 + 1].v.flag =
                pauseCtx->equipVtx[phi_t4 + 2].v.flag = pauseCtx->equipVtx[phi_t4 + 3].v.flag = 0;

            pauseCtx->equipVtx[phi_t4 + 0].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 0].v.tc[1] =
                pauseCtx->equipVtx[phi_t4 + 1].v.tc[1] = pauseCtx->equipVtx[phi_t4 + 2].v.tc[0] = 0;

            pauseCtx->equipVtx[phi_t4 + 1].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 2].v.tc[1] =
                pauseCtx->equipVtx[phi_t4 + 3].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 3].v.tc[1] = 0x400;

            pauseCtx->equipVtx[phi_t4 + 0].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[0] =
                pauseCtx->equipVtx[phi_t4 + 2].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[0] =
                    pauseCtx->equipVtx[phi_t4 + 0].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[1] =
                        pauseCtx->equipVtx[phi_t4 + 2].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[1] =
                            pauseCtx->equipVtx[phi_t4 + 0].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[2] =
                                pauseCtx->equipVtx[phi_t4 + 2].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[2] = 255;

            pauseCtx->equipVtx[phi_t4 + 0].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[3] =
                pauseCtx->equipVtx[phi_t4 + 2].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[3] = pauseCtx->alpha;
        }
    }

    phi_t1 = 112;
    phi_t5 = 50;
    while (true) {
        pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 2].v.ob[0] = -64;

        pauseCtx->equipVtx[phi_t4 + 1].v.ob[0] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[0] =
            pauseCtx->equipVtx[phi_t4 + 0].v.ob[0] + 64;

        pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[1] = phi_t5 + pauseCtx->offsetY;

        pauseCtx->equipVtx[phi_t4 + 2].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[1] =
            pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] - 32;

        pauseCtx->equipVtx[phi_t4 + 0].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 1].v.ob[2] =
            pauseCtx->equipVtx[phi_t4 + 2].v.ob[2] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[2] = 0;

        pauseCtx->equipVtx[phi_t4 + 0].v.flag = pauseCtx->equipVtx[phi_t4 + 1].v.flag =
            pauseCtx->equipVtx[phi_t4 + 2].v.flag = pauseCtx->equipVtx[phi_t4 + 3].v.flag = 0;

        pauseCtx->equipVtx[phi_t4 + 0].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 0].v.tc[1] =
            pauseCtx->equipVtx[phi_t4 + 1].v.tc[1] = pauseCtx->equipVtx[phi_t4 + 2].v.tc[0] = 0;

        // Texture coordinates follow the resolution of Link's framebuffer (PAUSE_EQUIP_PLAYER_*):
        // full width and tile height loaded in DrawEquipmentImage (4096 / (width * 2) rows), in s10.5.
        pauseCtx->equipVtx[phi_t4 + 1].v.tc[0] = pauseCtx->equipVtx[phi_t4 + 3].v.tc[0] =
            PAUSE_EQUIP_PLAYER_WIDTH << 5;

        pauseCtx->equipVtx[phi_t4 + 2].v.tc[1] = pauseCtx->equipVtx[phi_t4 + 3].v.tc[1] =
            (4096 / (PAUSE_EQUIP_PLAYER_WIDTH * 2)) << 5;

        pauseCtx->equipVtx[phi_t4 + 0].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[0] =
            pauseCtx->equipVtx[phi_t4 + 2].v.cn[0] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[0] =
                pauseCtx->equipVtx[phi_t4 + 0].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[1] =
                    pauseCtx->equipVtx[phi_t4 + 2].v.cn[1] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[1] =
                        pauseCtx->equipVtx[phi_t4 + 0].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[2] =
                            pauseCtx->equipVtx[phi_t4 + 2].v.cn[2] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[2] = 255;

        pauseCtx->equipVtx[phi_t4 + 0].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 1].v.cn[3] =
            pauseCtx->equipVtx[phi_t4 + 2].v.cn[3] = pauseCtx->equipVtx[phi_t4 + 3].v.cn[3] = pauseCtx->alpha;

        phi_t1 -= 32;
        phi_t5 -= 32;
        if (phi_t1 < 0) {
            pauseCtx->equipVtx[phi_t4 + 2].v.ob[1] = pauseCtx->equipVtx[phi_t4 + 3].v.ob[1] =
                pauseCtx->equipVtx[phi_t4 + 0].v.ob[1] - 0x10;

            pauseCtx->equipVtx[phi_t4 + 2].v.tc[1] = pauseCtx->equipVtx[phi_t4 + 3].v.tc[1] = 0x200;
            break;
        }

        phi_t4 += 4;
    }

    // Tabbed menu: Link's image (quad 80..83) sits in the central panel. Its drawing extends the
    // height in 80 units (see KaleidoScope_DrawEquipmentImage), so the initial height here is 32.
    if (KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
        s16 linkX;
        s16 linkTop;

        KaleidoScope_GetEquipLinkImagePos(&linkX, &linkTop);

        pauseCtx->equipVtx[80].v.ob[0] = pauseCtx->equipVtx[82].v.ob[0] = linkX;
        pauseCtx->equipVtx[81].v.ob[0] = pauseCtx->equipVtx[83].v.ob[0] = linkX + 64;
        pauseCtx->equipVtx[80].v.ob[1] = pauseCtx->equipVtx[81].v.ob[1] = linkTop + pauseCtx->offsetY;
        pauseCtx->equipVtx[82].v.ob[1] = pauseCtx->equipVtx[83].v.ob[1] = linkTop + pauseCtx->offsetY - 32;
    } else {
        // Classic layout: the quad stays 64 x 112, but Link's framebuffer has a different ratio.
        // Uses only the central strip of the texture (same 64:112 ratio) so Link is not stretched.
        s32 cropW = (PAUSE_EQUIP_PLAYER_HEIGHT * 64) / 112;

        if (cropW < PAUSE_EQUIP_PLAYER_WIDTH) {
            s16 u0 = ((PAUSE_EQUIP_PLAYER_WIDTH - cropW) / 2) << 5;
            s16 u1 = u0 + (cropW << 5);

            pauseCtx->equipVtx[80].v.tc[0] = pauseCtx->equipVtx[82].v.tc[0] = u0;
            pauseCtx->equipVtx[81].v.tc[0] = pauseCtx->equipVtx[83].v.tc[0] = u1;
        }
    }

    pauseCtx->questVtx = Graph_Alloc(gfxCtx, 188 * sizeof(Vtx));

    for (phi_t4 = 0, phi_t3 = 0; phi_t3 < 47; phi_t3++, phi_t4 += 4) {
        phi_t2_2 = D_8082B1F8[phi_t3];

        if ((phi_t3 < 6) || (phi_t3 >= 41)) {
            pauseCtx->questVtx[phi_t4 + 0].v.ob[0] = pauseCtx->questVtx[phi_t4 + 2].v.ob[0] = D_8082B138[phi_t3];

            pauseCtx->questVtx[phi_t4 + 1].v.ob[0] = pauseCtx->questVtx[phi_t4 + 3].v.ob[0] =
                pauseCtx->questVtx[phi_t4 + 0].v.ob[0] + D_8082B1F8[phi_t3];

            pauseCtx->questVtx[phi_t4 + 0].v.ob[1] = pauseCtx->questVtx[phi_t4 + 1].v.ob[1] =
                D_8082B198[phi_t3] + pauseCtx->offsetY;

            pauseCtx->questVtx[phi_t4 + 2].v.ob[1] = pauseCtx->questVtx[phi_t4 + 3].v.ob[1] =
                pauseCtx->questVtx[phi_t4 + 0].v.ob[1] - D_8082B1F8[phi_t3];

            if (phi_t3 >= 41) {
                pauseCtx->questVtx[phi_t4 + 1].v.ob[0] = pauseCtx->questVtx[phi_t4 + 3].v.ob[0] =
                    pauseCtx->questVtx[phi_t4 + 0].v.ob[0] + 8;

                pauseCtx->questVtx[phi_t4 + 0].v.ob[1] = pauseCtx->questVtx[phi_t4 + 1].v.ob[1] =
                    D_8082B198[phi_t3] + pauseCtx->offsetY - 6;

                pauseCtx->questVtx[phi_t4 + 2].v.ob[1] = pauseCtx->questVtx[phi_t4 + 3].v.ob[1] =
                    pauseCtx->questVtx[phi_t4 + 0].v.ob[1] - 16;

                phi_t2_2 = 8;
            }
        } else {
            if ((phi_t3 >= 6) && (phi_t3 <= 17)) {
                phi_t2_2 = 16;
            }

            pauseCtx->questVtx[phi_t4 + 0].v.ob[0] = pauseCtx->questVtx[phi_t4 + 2].v.ob[0] = D_8082B138[phi_t3] + 2;

            pauseCtx->questVtx[phi_t4 + 1].v.ob[0] = pauseCtx->questVtx[phi_t4 + 3].v.ob[0] =
                pauseCtx->questVtx[phi_t4 + 0].v.ob[0] + phi_t2_2 - 4;

            pauseCtx->questVtx[phi_t4 + 0].v.ob[1] = pauseCtx->questVtx[phi_t4 + 1].v.ob[1] =
                D_8082B198[phi_t3] + pauseCtx->offsetY - 2;

            pauseCtx->questVtx[phi_t4 + 2].v.ob[1] = pauseCtx->questVtx[phi_t4 + 3].v.ob[1] =
                pauseCtx->questVtx[phi_t4 + 0].v.ob[1] - D_8082B1F8[phi_t3] + 4;
        }

        pauseCtx->questVtx[phi_t4 + 0].v.ob[2] = pauseCtx->questVtx[phi_t4 + 1].v.ob[2] =
            pauseCtx->questVtx[phi_t4 + 2].v.ob[2] = pauseCtx->questVtx[phi_t4 + 3].v.ob[2] = 0;

        pauseCtx->questVtx[phi_t4 + 0].v.flag = pauseCtx->questVtx[phi_t4 + 1].v.flag =
            pauseCtx->questVtx[phi_t4 + 2].v.flag = pauseCtx->questVtx[phi_t4 + 3].v.flag = 0;

        pauseCtx->questVtx[phi_t4 + 0].v.tc[0] = pauseCtx->questVtx[phi_t4 + 0].v.tc[1] =
            pauseCtx->questVtx[phi_t4 + 1].v.tc[1] = pauseCtx->questVtx[phi_t4 + 2].v.tc[0] = 0;

        pauseCtx->questVtx[phi_t4 + 1].v.tc[0] = pauseCtx->questVtx[phi_t4 + 3].v.tc[0] = phi_t2_2 << 5;
        pauseCtx->questVtx[phi_t4 + 2].v.tc[1] = pauseCtx->questVtx[phi_t4 + 3].v.tc[1] = D_8082B1F8[phi_t3] << 5;

        pauseCtx->questVtx[phi_t4 + 0].v.cn[0] = pauseCtx->questVtx[phi_t4 + 1].v.cn[0] =
            pauseCtx->questVtx[phi_t4 + 2].v.cn[0] = pauseCtx->questVtx[phi_t4 + 3].v.cn[0] =
                pauseCtx->questVtx[phi_t4 + 0].v.cn[1] = pauseCtx->questVtx[phi_t4 + 1].v.cn[1] =
                    pauseCtx->questVtx[phi_t4 + 2].v.cn[1] = pauseCtx->questVtx[phi_t4 + 3].v.cn[1] =
                        pauseCtx->questVtx[phi_t4 + 0].v.cn[2] = pauseCtx->questVtx[phi_t4 + 1].v.cn[2] =
                            pauseCtx->questVtx[phi_t4 + 2].v.cn[2] = pauseCtx->questVtx[phi_t4 + 3].v.cn[2] = 255;

        pauseCtx->questVtx[phi_t4 + 0].v.cn[3] = pauseCtx->questVtx[phi_t4 + 1].v.cn[3] =
            pauseCtx->questVtx[phi_t4 + 2].v.cn[3] = pauseCtx->questVtx[phi_t4 + 3].v.cn[3] = pauseCtx->alpha;
    }

    // Tabbed menu: positions the Collection tab slots (layout in z_kaleido_collect.c)
    if (KaleidoScope_IsTabbedQuestPage(pauseCtx)) {
        KaleidoScope_SetQuestTabbedVertices(pauseCtx);
    }

    pauseCtx->infoPanelVtx = Graph_Alloc(gfxCtx, 28 * sizeof(Vtx));

    pauseCtx->saveVtx = Graph_Alloc(gfxCtx, 80 * sizeof(Vtx));
    func_80823A0C(play, pauseCtx->saveVtx, 5, 5);
}

void KaleidoScope_DrawGameOver(PlayState* play) {
    GraphicsContext* gfxCtx = play->state.gfxCtx;

    OPEN_DISPS(gfxCtx);

    Gfx_SetupDL_39Opa(gfxCtx);

    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_2CYCLE);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_XLU_SURF2);
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL1, TEXEL0, PRIM_LOD_FRAC, TEXEL0, 0, 0, 0, TEXEL0, PRIMITIVE, ENVIRONMENT,
                      COMBINED, ENVIRONMENT, COMBINED, 0, PRIMITIVE, 0);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 80, D_8082AB8C, D_8082AB90, D_8082AB94, D_8082AB98);
    gDPSetEnvColor(POLY_OPA_DISP++, D_8082AB9C, D_8082ABA0, D_8082ABA4, 255);

    VREG(89) -= 2;

    gDPLoadMultiBlock(POLY_OPA_DISP++, gGameOverP1Tex, 0, 0, G_IM_FMT_IA, G_IM_SIZ_8b, 64, 32, 0,
                      G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                      G_TX_NOLOD);

    gDPLoadMultiBlock(POLY_OPA_DISP++, gGameOverMaskTex, 256, 1, G_IM_FMT_IA, G_IM_SIZ_8b, 64, 32, 0,
                      G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, 5, G_TX_NOLOD, G_TX_NOLOD);

    gDPSetTileSize(POLY_OPA_DISP++, 1, 0, VREG(89) & 0x7F, 252, (VREG(89) & 0x7F) + 0x7C);

    gSPTextureRectangle(POLY_OPA_DISP++, VREG(87) << 2, VREG(88) << 2, (VREG(87) + 64) << 2, (VREG(88) + 32) << 2,
                        G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);

    gDPLoadMultiBlock(POLY_OPA_DISP++, gGameOverP2Tex, 0, 0, G_IM_FMT_IA, G_IM_SIZ_8b, 64, 32, 0,
                      G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                      G_TX_NOLOD);

    gSPTextureRectangle(POLY_OPA_DISP++, (VREG(87) + 64) << 2, VREG(88) << 2, (VREG(87) + 128) << 2,
                        (VREG(88) + 32) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);

    gDPLoadMultiBlock(POLY_OPA_DISP++, gGameOverP3Tex, 0, 0, G_IM_FMT_IA, G_IM_SIZ_8b, 64, 32, 0,
                      G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                      G_TX_NOLOD);
    gSPTextureRectangle(POLY_OPA_DISP++, (VREG(87) + 128) << 2, VREG(88) << 2, (VREG(87) + 192) << 2,
                        (VREG(88) + 32) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);

    CLOSE_DISPS(gfxCtx);
}

// Simulates, without changing menu state, the end of the cube rotation during opening (see func_808265BC).
// Returns the final camera position and the final page, so Draw shows only the active page during opening.
static void KaleidoScope_GetOpenFinalView(PauseContext* pauseCtx, f32* outEyeX, f32* outEyeZ, u16* outPage) {
    f32 x = pauseCtx->eye.x;
    f32 z = pauseCtx->eye.z;
    u16 mode = pauseCtx->mode;
    s32 timer = pauseCtx->unk_1EA;
    u16 page = pauseCtx->pageIndex;
    s32 guard = 0;

    if (ZREG(46) <= 0 || ZREG(47) <= 0 || mode > 7) {
        return;
    }

    while (guard++ < 512 && timer <= 64 * ZREG(47)) {
        x += D_8082ABAC[mode] * ZREG(46);
        z += D_8082ABCC[mode] * ZREG(46);
        timer += 4 * ZREG(46);

        if (timer == 64 * ZREG(47)) {
            *outEyeX = x;
            *outEyeZ = z;
            *outPage = D_8082ABEC[mode];
            return;
        } else if (timer == 64) {
            page = D_8082ABEC[mode];
            mode = (u16)(page * 2) + 1;
        }
    }
}


// Tabbed menu: is the Collection tab on screen (menu opening/closing) or will it be when the opening ends? Used by
// z_parameter.c to hide the C buttons only on this tab. During opening pageIndex is not yet the final page's.
bool KaleidoScope_IsQuestTabShown(PauseContext* pauseCtx) {
    f32 eyeX = pauseCtx->eye.x;
    f32 eyeZ = pauseCtx->eye.z;
    u16 page = pauseCtx->pageIndex;

    if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) == 0 || pauseCtx->randoQuestMode) {
        return false;
    }

    if (pauseCtx->state == 4 || pauseCtx->state == 5) {
        KaleidoScope_GetOpenFinalView(pauseCtx, &eyeX, &eyeZ, &page);
    } else if (pauseCtx->state != 6 && pauseCtx->state != 0x12) {
        return false;
    }

    return page == PAUSE_QUEST;
}

// Same for the Map tab: used by z_parameter.c to hide the HUD (hearts, magic, buttons) only on this tab.
bool KaleidoScope_IsMapTabShown(PauseContext* pauseCtx) {
    f32 eyeX = pauseCtx->eye.x;
    f32 eyeZ = pauseCtx->eye.z;
    u16 page = pauseCtx->pageIndex;

    if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) == 0 || pauseCtx->randoQuestMode) {
        return false;
    }

    if (pauseCtx->state == 4 || pauseCtx->state == 5) {
        KaleidoScope_GetOpenFinalView(pauseCtx, &eyeX, &eyeZ, &page);
    } else if (pauseCtx->state != 6 && pauseCtx->state != 0x12 && !KaleidoScope_SaveLayoutActive(pauseCtx)) {
        return false;
    }

    return page == PAUSE_MAP;
}

// ---------------------------------------------------------------------------------------------------------------
// Tab bar of the tabbed menu (CVar gEnhancements.TabbedPauseMenu)
// Names are IA8 textures generated with the Lora font (SIL OFL), 4 texels per screen unit, height 40.
// ---------------------------------------------------------------------------------------------------------------
#define TAB_TEX_H 40
#define TAB_BAR_H 22
#define TAB_WIDTH 46 // five tabs: Collection, Equipment, Items, Map, System
#define TAB_FIRST_X 48

static u8 sTabTexCollection[4800] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFD, 0xF7, 0xF0, 0xF0, 0xF0, 0xF4, 0xFD, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1,
    0xF7, 0xFC, 0xFE, 0xFF, 0xFE, 0xFB, 0xF6, 0xF0, 0xFC, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xFA,
    0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFE, 0xF2, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFE, 0xF7, 0xF2, 0xF0, 0xF1, 0xF5, 0xFD, 0xFE,
    0xFE, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFD,
    0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFE, 0xF2, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2,
    0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF1, 0xFB, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF5, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF7, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFC, 0xFE, 0xFE, 0xFC, 0xF6, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF5, 0xFC, 0xFE, 0xFF, 0xFC, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3,
    0xFA, 0xFE, 0xFF, 0xFE, 0xFA, 0xF3, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xF0, 0xF3, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFC, 0xFE, 0xFE, 0xFC,
    0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFF, 0xF7, 0xF7, 0xFC, 0xFE, 0xFF, 0xFC,
    0xF3, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFC, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF,
    0xF6, 0xF1, 0xF1, 0xF7, 0xFF, 0xFC, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFD, 0xF4, 0xF0, 0xF0, 0xF8, 0xFF,
    0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xF8, 0xF1, 0xF0, 0xF2, 0xFA, 0xFF, 0xF5, 0xF0,
    0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFB, 0xFF, 0xF6, 0xF1, 0xF1, 0xF7, 0xFF, 0xFC, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xFF, 0xF9, 0xF1, 0xF0, 0xF8, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xF5, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFC, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFB, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xF7,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFD, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xF5, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF8, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE,
    0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFD, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8,
    0xFF, 0xFC, 0xF0, 0xF0, 0xF2, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFE, 0xF0,
    0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF4, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xFC,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFA,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF9, 0xFF, 0xFA, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xF3, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xFA, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFC, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7,
    0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF9, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xFD, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7,
    0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF1, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF8, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xFE, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xF9,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFB,
    0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xFC, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xFC, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF9, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7,
    0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF2,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xF3, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF6, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0,
    0xF6, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xF3, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFE, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1,
    0xFB, 0xF5, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFA, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFD, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFD, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFB,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFC, 0xF1, 0xF0, 0xF3, 0xFF, 0xFF, 0xF3, 0xF0, 0xF0, 0xF1,
    0xF3, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF4, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7,
    0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xFF, 0xF9, 0xF3, 0xF0, 0xF0, 0xF3, 0xF8, 0xFD, 0xF4, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFD, 0xFF,
    0xF8, 0xF1, 0xF0, 0xF5, 0xFE, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0,
    0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFD, 0xFF, 0xFA, 0xF2, 0xF0, 0xF2, 0xF9,
    0xFD, 0xF2, 0xF0, 0xF0, 0xF0, 0xF2, 0xFD, 0xFF, 0xFB, 0xF3, 0xF0, 0xF1, 0xF6, 0xFD, 0xF4, 0xF0,
    0xF0, 0xF0, 0xFD, 0xFF, 0xFB, 0xF0, 0xF2, 0xFC, 0xF4, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0,
    0xF0, 0xF1, 0xFD, 0xFF, 0xF8, 0xF1, 0xF0, 0xF5, 0xFE, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4,
    0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xF8, 0xFC, 0xFE, 0xFF, 0xFD, 0xFB, 0xF6, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFC, 0xFF, 0xFE, 0xFC, 0xF5, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF5, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xF5, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFD, 0xFF, 0xFF, 0xFC, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6,
    0xFC, 0xFE, 0xFF, 0xFD, 0xF8, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFB, 0xFF, 0xFF, 0xFB, 0xF2,
    0xF0, 0xF0, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFC, 0xFF, 0xFE, 0xFC,
    0xF5, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xF0, 0xF0, 0xF8, 0xFF,
    0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

static u8 sTabTexEquipment[5120] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9,
    0xFE, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFD, 0xF1, 0xF0, 0xF0, 0xF0, 0xF4, 0xFE, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9,
    0xFE, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFB, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFC, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF8,
    0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFF, 0xF7, 0xF7, 0xFC, 0xFF, 0xFE, 0xFB, 0xF3, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFA, 0xFE, 0xFF, 0xFE, 0xFB, 0xF3, 0xF4, 0xFA,
    0xFE, 0xFF, 0xFE, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFC, 0xFE, 0xFF,
    0xFC, 0xF7, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFF, 0xF7, 0xF7, 0xFC, 0xFE, 0xFF, 0xFC, 0xF3,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF6, 0xF1, 0xF0, 0xF6, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFD, 0xF5, 0xF1, 0xF0, 0xF6, 0xFF, 0xFF, 0xF5,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF7, 0xF2, 0xF0, 0xF3, 0xFE, 0xFF, 0xFF, 0xFA, 0xF3,
    0xF0, 0xF3, 0xFE, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFD, 0xF4, 0xF0, 0xF0,
    0xF8, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xF9, 0xF1, 0xF0, 0xF8, 0xFF, 0xFF,
    0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF,
    0xF1, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF5, 0xF0,
    0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFC, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF,
    0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF,
    0xF8, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xF6, 0xF0,
    0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xF4, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF8, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF,
    0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFA, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF,
    0xFD, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFD, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4,
    0xF0, 0xF0, 0xFE, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xFD, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xF0, 0xF0, 0xFC, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF,
    0xF9, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF,
    0xF0, 0xF0, 0xF8, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFD, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF,
    0xF3, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xF0, 0xF0, 0xF1, 0xFE, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF9, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF,
    0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFA,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF3, 0xFD, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF3, 0xF0, 0xF0, 0xF1, 0xF3, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF7, 0xFF, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xF7, 0xF1, 0xF1, 0xF8, 0xFE, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF2, 0xFF, 0xFF, 0xF7, 0xF0, 0xF2, 0xFB, 0xFB, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF,
    0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFE, 0xF6, 0xF0, 0xF0, 0xF7, 0xFF, 0xFB, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0,
    0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFD, 0xFF, 0xFA, 0xF2, 0xF0,
    0xF2, 0xF9, 0xFD, 0xF2, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF,
    0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFB, 0xF0, 0xF2, 0xFC, 0xF4, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFA, 0xFE, 0xFF, 0xFD, 0xF6, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xFC, 0xFF, 0xFE, 0xFA, 0xF2, 0xF4, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xFE, 0xFF,
    0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFA, 0xFA, 0xFE, 0xFF, 0xFC, 0xF6, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xF5, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFA,
    0xF0, 0xF2, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFD, 0xFF, 0xFF,
    0xFC, 0xF6, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFB, 0xF0, 0xF0, 0xF8, 0xFF, 0xFF,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF1, 0xFB, 0xFF, 0xFF, 0xFB, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

static u8 sTabTexItems[2560] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF1, 0xFB, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFC, 0xFE, 0xFF, 0xFC, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFA, 0xFE, 0xFF, 0xFE, 0xFB, 0xF3, 0xF4, 0xFA, 0xFE, 0xFF,
    0xFE, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFC, 0xFF, 0xFE, 0xFA, 0xF6, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFD, 0xF4, 0xF0, 0xF0, 0xF8, 0xFF, 0xFB, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF7, 0xF2, 0xF0, 0xF3, 0xFE, 0xFF, 0xFF, 0xFA, 0xF3, 0xF0, 0xF3,
    0xFE, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF5, 0xFF, 0xF9, 0xF1, 0xF0, 0xF8, 0xFF, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xFC, 0xFF, 0xF7, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF5, 0xF0, 0xF0, 0xF0,
    0xF6, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xFC, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFC, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0,
    0xF2, 0xFF, 0xFF, 0xF4, 0xF0, 0xF0, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xFD, 0xFF, 0xFB, 0xF1, 0xF0, 0xF0, 0xF1, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF5, 0xFF, 0xFF, 0xFF, 0xFA, 0xF3, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF4, 0xFE, 0xFF, 0xFF, 0xFF, 0xFB, 0xF2, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF5, 0xFD, 0xFF, 0xFF, 0xFF, 0xF4, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xFD, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFF, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF3,
    0xF0, 0xF0, 0xF1, 0xF3, 0xF0, 0xFD, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFD, 0xF0,
    0xF0, 0xF0, 0xF8, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFD, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFB,
    0xF0, 0xF2, 0xFC, 0xF4, 0xF0, 0xF2, 0xFD, 0xFF, 0xFA, 0xF2, 0xF0, 0xF2, 0xF9, 0xFD, 0xF2, 0xF0,
    0xF0, 0xF0, 0xFB, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0,
    0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF1, 0xF0, 0xF5, 0xFF, 0xFF, 0xF4, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFB, 0xFF,
    0xFF, 0xFB, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFD, 0xFF, 0xFF, 0xFC, 0xF6, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xFF, 0xF5, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFA, 0xF0, 0xF2,
    0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xFF, 0xF5, 0xF8, 0xFD, 0xFF, 0xFF, 0xFB, 0xF3, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

static u8 sTabTexMap[1920] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFA, 0xFF, 0xFF, 0xFF, 0xF4, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFC, 0xFF, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF2, 0xFF, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFC, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF8, 0xFD, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF6, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xFE, 0xF6, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xFF, 0xFF, 0xF4, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF5, 0xFF, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFB, 0xFE, 0xFF, 0xFE,
    0xF9, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFF, 0xF7, 0xF7, 0xFC, 0xFF, 0xFE, 0xFB, 0xF3, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xFA, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFB, 0xF9, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF6, 0xF0, 0xF1, 0xFB,
    0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFD, 0xF5, 0xF1, 0xF0, 0xF6, 0xFF, 0xFF, 0xF5,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF3, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1,
    0xFF, 0xF3, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF5, 0xFF, 0xFD, 0xF0, 0xF0, 0xF0, 0xF3,
    0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xFC, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7,
    0xFC, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF5, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF1,
    0xFF, 0xFF, 0xF5, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF6, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD,
    0xF6, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFA, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF4, 0xF0, 0xF0, 0xF3, 0xFF,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFA, 0xF0, 0xF0, 0xFA, 0xF9,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF6, 0xFB, 0xFD, 0xFE,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFF, 0xF1, 0xF0, 0xFF, 0xF2,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xF8, 0xF3, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xF7, 0xF5, 0xFC, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFE, 0xF3, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFD, 0xFB, 0xF6, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFE, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xFE, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF1,
    0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFA,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFD, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xF9, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xF5, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFD, 0xF2, 0xF0, 0xF5, 0xFC,
    0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xFE, 0xF6, 0xF0, 0xF0, 0xF7, 0xFF, 0xFB, 0xF0,
    0xF0, 0xF0, 0xF1, 0xFD, 0xFF, 0xFF, 0xFF, 0xF8, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xF2, 0xF0, 0xF0,
    0xF0, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF5, 0xF0, 0xF0, 0xF8, 0xFE, 0xFF, 0xFD, 0xF8, 0xF1,
    0xFD, 0xFF, 0xFF, 0xFF, 0xF0, 0xF0, 0xFF, 0xFF, 0xFA, 0xFA, 0xFE, 0xFF, 0xFC, 0xF6, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFF, 0xFF, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

static u8 sTabTexBtnL[960] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xF3, 0xF4, 0xF4, 0xF4, 0xF3, 0xF3, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xF7, 0xFF, 0xFF, 0xFF, 0xF9, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xFF, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFE, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF2, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xFB, 0xFF, 0xFB,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFE, 0xFF, 0xFF, 0xFF, 0xF9, 0xF9, 0xF9, 0xF9, 0xFA, 0xFE, 0xFF, 0xFF, 0xFC, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xFF, 0xFF, 0xFE, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0xFE, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF1, 0xF1, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

static u8 sTabTexBtnR[960] __attribute__((aligned(16))) = {
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xF3, 0xF4, 0xF4, 0xF4, 0xF3, 0xF4, 0xF3, 0xF2, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF4, 0xF7, 0xFF, 0xFF, 0xFF, 0xF9, 0xF3, 0xF3, 0xF6, 0xFD, 0xFF, 0xFF, 0xFC, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xFF, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF1, 0xFD, 0xFF, 0xFF, 0xFA, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF6, 0xFF, 0xFF, 0xFF,
    0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xF3, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xFD, 0xFF, 0xFF, 0xF6,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xF3, 0xF1, 0xF3, 0xF6, 0xFD, 0xFF, 0xFF, 0xF9, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFA, 0xF4, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFF, 0xF8,
    0xFA, 0xFF, 0xFF, 0xFE, 0xF2, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xFB, 0xFF, 0xFF, 0xFE, 0xF2, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF2, 0xFF, 0xFF, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFF, 0xF6, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF4, 0xFF, 0xFF, 0xFE, 0xF1,
    0xF0, 0xF0, 0xF0, 0xFD, 0xFF, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF7, 0xFF, 0xFF, 0xFE, 0xF0, 0xF0, 0xF0, 0xF0, 0xF3, 0xFF, 0xFF, 0xFF, 0xFC,
    0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF9, 0xFF, 0xFF, 0xFF, 0xFF, 0xF9, 0xF8, 0xF0, 0xF0, 0xF0, 0xF8, 0xFF, 0xFF, 0xFF, 0xFE, 0xF7, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF1, 0xFF, 0xFF, 0xFE, 0xFE, 0xFE, 0xFF, 0xFE, 0xF1, 0xF0, 0xF0, 0xF0, 0xFA, 0xFE, 0xFE, 0xFF, 0xFB, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF1, 0xF1, 0xF1, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF1, 0xF1, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
    0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0,
};

typedef struct {
    const char* label;
    u16 page;
    bool systemView; // only meaningful for the two PAUSE_MAP tabs (Map / System)
} TabBarLabel;

void KaleidoScope_FontDrawCentered(PlayState* play, const char* str, s32 cxq, s32 y, s32 sc, u8 r, u8 g, u8 b, u8 a);
s32 KaleidoScope_FontWidthQ(const char* str, s32 len, s32 sc);

// Tab order from left to right: Collection, Equipment, Items, Map, System.
// Map and System share the PAUSE_MAP page and are separated only by
// sPauseMapShowSystem: Map draws the full map, System draws the sidebar
// (Save / Load / Journal / Control List / Map / Settings / Title Screen)
// with the Control List parchment panel on the right -- never the map.
// Labels are drawn with the tab font (like the old System label): the IA8
// label textures could render invisibly (the Items tab was often missing),
// the font path is the one already proven on screen.
#define TAB_BAR_COUNT 5
static TabBarLabel sTabBarLabels[TAB_BAR_COUNT] = {
    { "Collection", PAUSE_QUEST, false }, { "Equipment", PAUSE_EQUIP, false },
    { "Items", PAUSE_ITEM, false },       { "Map", PAUSE_MAP, false },
    { "System", PAUSE_MAP, true },
};

static bool KaleidoScope_TabIsActive(s32 index, PauseContext* pauseCtx) {
    if (index < 0 || index >= TAB_BAR_COUNT || sTabBarLabels[index].page != pauseCtx->pageIndex) {
        return false;
    }
    if (pauseCtx->pageIndex == PAUSE_MAP) {
        return sTabBarLabels[index].systemView == sPauseMapShowSystem;
    }
    return true;
}

void KaleidoScope_TabBarFill(PlayState* play, s32 left, s32 top, s32 right, s32 bottom, u8 r, u8 g, u8 b,
                                    u8 a) {
    OPEN_DISPS(play->state.gfxCtx);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, a);
    gDPFillWideRectangle(POLY_OPA_DISP++, left, top, right, bottom);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Draws an IA8 texture (4 texels per unit) with color 'r,g,b' and alpha 'a'.
// Uploaded in horizontal strips: the widest labels exceed the 4 KB TMEM limit of a single load.
static void KaleidoScope_TabBarText(PlayState* play, u8* tex, s32 texW, s32 x, s32 y, u8 r, u8 g, u8 b, u8 a) {
    s32 row;

    if (!KaleidoScope_TexturePointerUsable(tex) || (texW <= 0) || (texW > 4096)) {
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);

    // Own the combiner: callers arrive with fill state (PRIMITIVE) or text state
    // depending on the panel, and the fill after the label must not stay
    // modulated by the last glyph strip.
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, a);
    for (row = 0; row < TAB_TEX_H;) {
        s32 stripH = 4096 / texW;
        if (stripH > TAB_TEX_H - row) {
            stripH = TAB_TEX_H - row;
        }
        if (stripH < 1) {
            stripH = 1;
        }
        gDPLoadTextureBlock(POLY_OPA_DISP++, tex + row * texW, G_IM_FMT_IA, G_IM_SIZ_8b, texW, stripH, 0,
                            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
        gSPWideTextureRectangle(POLY_OPA_DISP++, x << 2, (y << 2) + row, (x + texW / 4) << 2, (y << 2) + row + stripH,
                                G_TX_RENDERTILE, 0, 0, (4 << 10), (4 << 10));
        gDPPipeSync(POLY_OPA_DISP++);
        row += stripH;
    }
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}

static void KaleidoScope_DrawTabBar(PlayState* play) {
    // The IA8 tab label textures are no longer drawn (font labels instead);
    // keep the data referenced so -Wunused-variable stays quiet.
    (void)sTabTexCollection;
    (void)sTabTexEquipment;
    (void)sTabTexItems;
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 leftEdge = OTRGetRectDimensionFromLeftEdge(0);
    s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 i;

    OPEN_DISPS(play->state.gfxCtx);

    // Graphics state for filled rectangles (the same as the opaque background)
    Gfx_SetupDL_39Opa(play->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);

    // Dark-brown tab bar (reference remake menu): near-black brown bands, a
    // thin gold rule under it and a small scalloped ornament hanging below
    // the rule (code-drawn, no copied artwork).
    {
        s32 band;
        s32 sx;

        for (band = 0; band < 4; band++) {
            KaleidoScope_TabBarFill(play, leftEdge, TAB_BAR_H * band / 4, rightEdge, TAB_BAR_H * (band + 1) / 4,
                                    (u8)(52 - band * 6), (u8)(38 - band * 5), (u8)(24 - band * 3), alpha);
        }
        KaleidoScope_TabBarFill(play, leftEdge, TAB_BAR_H, rightEdge, TAB_BAR_H + 1, 168, 128, 72, alpha);
        for (sx = leftEdge + 6; sx < rightEdge - 6; sx += 18) {
            // Scallop: a small hanging diamond under the gold rule.
            KaleidoScope_TabBarFill(play, sx, TAB_BAR_H + 1, sx + 5, TAB_BAR_H + 3, 120, 90, 50, alpha);
            KaleidoScope_TabBarFill(play, sx + 1, TAB_BAR_H + 3, sx + 4, TAB_BAR_H + 5, 120, 90, 50, alpha);
            KaleidoScope_TabBarFill(play, sx + 2, TAB_BAR_H + 5, sx + 3, TAB_BAR_H + 6, 88, 64, 36, alpha);
        }
    }

    // Active tab: lighter brown raised block with a bright gold underline
    for (i = 0; i < TAB_BAR_COUNT; i++) {
        if (KaleidoScope_TabIsActive(i, pauseCtx)) {
            s32 x = TAB_FIRST_X + i * TAB_WIDTH;
            s32 band;

            for (band = 0; band < 4; band++) {
                KaleidoScope_TabBarFill(play, x, TAB_BAR_H * band / 4, x + TAB_WIDTH, TAB_BAR_H * (band + 1) / 4,
                                        (u8)(122 - band * 10), (u8)(88 - band * 8), (u8)(48 - band * 5), alpha);
            }
            KaleidoScope_TabBarFill(play, x, TAB_BAR_H - 2, x + TAB_WIDTH, TAB_BAR_H, 240, 204, 120, alpha);
        }
    }

    // Hearts at the top-left, just below the tab bar (as in the reference),
    // ten per row, up to twenty. Code-drawn heart silhouette with a dark
    // outline and a small highlight; no copied artwork.
    {
        static const u8 sHeartRows[7] = { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08, 0x00 };
        s32 maxHearts = gSaveContext.healthCapacity / 16;
        s32 h;

        if (maxHearts < 0) {
            maxHearts = 0;
        } else if (maxHearts > 20) {
            maxHearts = 20;
        }
        for (h = 0; h < maxHearts; h++) {
            s32 hx = leftEdge + 7 + (h % 10) * 9;
            s32 hy = TAB_BAR_H + 4 + (h / 10) * 9;
            bool full = gSaveContext.health >= (h + 1) * 16;
            bool partial = !full && gSaveContext.health > h * 16;
            u8 hr = full ? 232 : (partial ? 214 : 84);
            u8 hg = full ? 54 : (partial ? 116 : 58);
            u8 hb = full ? 48 : (partial ? 54 : 48);
            s32 row;

            // Dark outline pass (silhouette grown by one unit), then the fill.
            for (row = 0; row < 6; row++) {
                s32 x0 = hx;
                s32 x1 = hx + 7;

                while (x0 < hx + 7 && !(sHeartRows[row] & (0x40 >> (x0 - hx)))) {
                    x0++;
                }
                while (x1 > hx && !(sHeartRows[row] & (0x40 >> (x1 - hx - 1)))) {
                    x1--;
                }
                KaleidoScope_TabBarFill(play, x0 - 1, hy + row, x1 + 1, hy + row + 1, 24, 12, 10, alpha);
                KaleidoScope_TabBarFill(play, x0, hy + row, x1, hy + row + 1, hr, hg, hb, alpha);
            }
            if (full || partial) {
                KaleidoScope_TabBarFill(play, hx + 1, hy + 1, hx + 3, hy + 2, 255, 170, 150, alpha);
            }
        }
    }

    // L and R button boxes at the ends: dark fill, thin gold border
    KaleidoScope_TabBarFill(play, 26, 5, 40, 17, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, 27, 6, 39, 16, 58, 42, 26, alpha);
    KaleidoScope_TabBarFill(play, TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 8, 5,
                            TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 22, 17, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 9, 6,
                            TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 21, 16, 58, 42, 26, alpha);
    gDPPipeSync(POLY_OPA_DISP++);

    // Graphics state for IA8 textures colored by the primary color
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);

    // Every label uses the tab font, shrunk to fit its tab, so all five tabs
    // (Items included) are always visible in both states.
    for (i = 0; i < TAB_BAR_COUNT; i++) {
        bool active = KaleidoScope_TabIsActive(i, pauseCtx);
        s32 sc = 84;

        while (sc > 48 && KaleidoScope_FontWidthQ(sTabBarLabels[i].label, -1, sc) > (TAB_WIDTH - 4) * 4) {
            sc -= 6;
        }
        KaleidoScope_FontDrawCentered(play, sTabBarLabels[i].label,
                                      (TAB_FIRST_X + i * TAB_WIDTH + TAB_WIDTH / 2) * 4, 6, sc,
                                      active ? 255 : 216, active ? 248 : 196, active ? 228 : 158, alpha);
    }

    KaleidoScope_TabBarText(play, sTabTexBtnL, 24, 26 + (14 - 24 / 4) / 2, 5 + (12 - TAB_TEX_H / 4) / 2 + 1, 236, 226,
                            196, alpha);
    KaleidoScope_TabBarText(play, sTabTexBtnR, 24, TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 8 + (14 - 24 / 4) / 2,
                            5 + (12 - TAB_TEX_H / 4) / 2 + 1, 236, 226, 196, alpha);

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---------------------------------------------------------------------------------------------------------------
// Item detail panel (item page of the tabbed menu): large icon, name and quantity.
// The numbers use a 5x7 pixel font drawn with rectangles (no textures); final art comes later.
// ---------------------------------------------------------------------------------------------------------------
static const u8 sPixelGlyphs[12][7] = {
    { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, // 0
    { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, // 1
    { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }, // 2
    { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E }, // 3
    { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, // 4
    { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E }, // 5
    { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, // 6
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, // 7
    { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, // 8
    { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C }, // 9
    { 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 }, // /
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C }, // .
};

void KaleidoScope_SetupFillState(PlayState* play) {
    OPEN_DISPS(play->state.gfxCtx);

    Gfx_SetupDL_39Opa(play->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Draws text with digits and '/' ; returns the width in screen units
static s32 KaleidoScope_PixelTextWidth(const char* str, s32 scale) {
    s32 n = 0;
    while (str[n] != '\0') {
        n++;
    }
    return (n == 0) ? 0 : (n * 6 - 1) * scale;
}

static void KaleidoScope_DrawPixelText(PlayState* play, const char* str, s32 x, s32 y, s32 scale, u8 r, u8 g, u8 b,
                                       u8 a) {
    s32 i;
    s32 row;
    s32 col;

    OPEN_DISPS(play->state.gfxCtx);

    for (i = 0; str[i] != '\0'; i++) {
        s32 glyph;
        if (str[i] >= '0' && str[i] <= '9') {
            glyph = str[i] - '0';
        } else if (str[i] == '/') {
            glyph = 10;
        } else if (str[i] == '.') {
            glyph = 11;
        } else {
            continue;
        }
        for (row = 0; row < 7; row++) {
            for (col = 0; col < 5; col++) {
                if (sPixelGlyphs[glyph][row] & (0x10 >> col)) {
                    s32 px = x + (i * 6 + col) * scale;
                    s32 py = y + row * scale;
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, a);
                    gDPFillWideRectangle(POLY_OPA_DISP++, px + 1, py + 1, px + scale + 1, py + scale + 1);
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, a);
                    gDPFillWideRectangle(POLY_OPA_DISP++, px, py, px + scale, py + scale);
                }
            }
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Maximum ammo for the item (0 = no maximum to show)
static s32 KaleidoScope_GetItemMaxAmmo(u16 item) {
    switch (item) {
        case ITEM_STICK:
            return CUR_CAPACITY(UPG_STICKS);
        case ITEM_NUT:
            return CUR_CAPACITY(UPG_NUTS);
        case ITEM_BOMB:
            return CUR_CAPACITY(UPG_BOMB_BAG);
        case ITEM_BOW:
            return CUR_CAPACITY(UPG_QUIVER);
        case ITEM_SLINGSHOT:
            return CUR_CAPACITY(UPG_BULLET_BAG);
        default:
            return 0;
    }
}

static s32 KaleidoScope_ItemHasAmmo(u16 item) {
    return item == ITEM_STICK || item == ITEM_NUT || item == ITEM_BOMB || item == ITEM_BOW || item == ITEM_SLINGSHOT ||
           item == ITEM_BOMBCHU || item == ITEM_BEAN;
}

// ---------------------------------------------------------------------------------------------------------------
// Tabbed menu text: uses the atlas of the Lora font from z_kaleido_tabfont.h (generated by gen_font.py).
// Horizontal text positions are in quarters of a screen unit (xq); "sc" is the scale in percent
// (100 = 4 texels per unit, i.e. ~9 units of font height).
// ---------------------------------------------------------------------------------------------------------------
static u8 sTabFontTex[TABFONT_TEXEL_COUNT] __attribute__((aligned(16)));
static bool sTabFontReady = false;

static void KaleidoScope_FontInit(void) {
    s32 i;

    if (sTabFontReady) {
        return;
    }
    // The atlas stores 4 bits of alpha per texel; IA8 uses max intensity (F) and this alpha
    for (i = 0; i < TABFONT_TEXEL_COUNT / 2; i++) {
        sTabFontTex[i * 2] = 0xF0 | (sTabFontPacked[i] >> 4);
        sTabFontTex[i * 2 + 1] = 0xF0 | (sTabFontPacked[i] & 0x0F);
    }
    sTabFontReady = true;
}

static const TabFontGlyph* KaleidoScope_FontFindGlyph(u32 cp) {
    s32 lo = 0;
    s32 hi = TABFONT_GLYPH_COUNT - 1;

    while (lo <= hi) {
        s32 mid = (lo + hi) / 2;
        if (sTabFontGlyphs[mid].cp == cp) {
            return &sTabFontGlyphs[mid];
        }
        if (sTabFontGlyphs[mid].cp < cp) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return NULL;
}

// Reads the next UTF-8 character (only 1 and 2 bytes, enough for Portuguese)
static u32 KaleidoScope_FontNextCp(const char** p, const char* end) {
    const u8* s;
    u32 c;

    if ((p == NULL) || (*p == NULL) || (*p >= end)) {
        return '?';
    }
    s = (const u8*)*p;
    c = s[0];

    if (c < 0x80) {
        *p += 1;
        return c;
    }
    if (((c & 0xE0) == 0xC0) && ((*p + 1) < end) && ((s[1] & 0xC0) == 0x80)) {
        *p += 2;
        return ((c & 0x1F) << 6) | (s[1] & 0x3F);
    }
    *p += 1;
    return '?';
}

// Width in quarters of a screen unit (len < 0 = to the end of the string)
s32 KaleidoScope_FontWidthQ(const char* str, s32 len, s32 sc) {
    const char* p;
    const char* end;
    s32 w = 0;

    if ((str == NULL) || (len == 0) || (sc <= 0)) {
        return 0;
    }
    p = str;
    end = str + ((len < 0) ? (s32)strlen(str) : len);

    while (p < end) {
        u32 cp = KaleidoScope_FontNextCp(&p, end);
        const TabFontGlyph* g = KaleidoScope_FontFindGlyph(cp);
        if (g == NULL) {
            g = KaleidoScope_FontFindGlyph('?');
        }
        if (g != NULL) {
            w += (g->adv * sc + 50) / 100;
        }
    }
    return w;
}

// Draws text with the left edge at xq and the top at y (screen units)
void KaleidoScope_FontDraw(PlayState* play, const char* str, s32 len, s32 xq, s32 y, s32 sc, u8 r, u8 g, u8 b,
                                  u8 a) {
    const char* p;
    const char* end;

    if ((str == NULL) || (len == 0) || (sc <= 0)) {
        return;
    }
    p = str;
    end = str + ((len < 0) ? (s32)strlen(str) : len);

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_FontInit();

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, a);

    while (p < end) {
        u32 cp = KaleidoScope_FontNextCp(&p, end);
        const TabFontGlyph* gl = KaleidoScope_FontFindGlyph(cp);

        if (gl == NULL) {
            gl = KaleidoScope_FontFindGlyph('?');
        }
        if (gl == NULL) {
            continue;
        }
        if ((cp != ' ') && (gl->cw > 0) && (gl->off + (u32)gl->cw * TABFONT_GH <= TABFONT_TEXEL_COUNT) &&
            KaleidoScope_TexturePointerUsable(&sTabFontTex[gl->off])) {
            s32 ulx = xq - (TABFONT_PAD * sc) / 100;
            s32 uly = y * 4;
            s32 lrx = ulx + (gl->cw * sc) / 100;
            s32 lry = uly + (TABFONT_GH * sc) / 100;

            gDPLoadTextureBlock(POLY_OPA_DISP++, &sTabFontTex[gl->off], G_IM_FMT_IA, G_IM_SIZ_8b, gl->cw, TABFONT_GH, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSPWideTextureRectangle(POLY_OPA_DISP++, ulx, uly, lrx, lry, G_TX_RENDERTILE, 0, 0, (4 << 10) * 100 / sc,
                                    (4 << 10) * 100 / sc);
        }
        xq += (gl->adv * sc + 50) / 100;
    }
    // Restore the fill combiner: without this every colour fill drawn after
    // text (Glass hearts, rings, panels) is modulated by the last glyph.
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}

void KaleidoScope_FontDrawCentered(PlayState* play, const char* str, s32 cxq, s32 y, s32 sc, u8 r, u8 g, u8 b,
                                          u8 a) {
    s32 w = KaleidoScope_FontWidthQ(str, -1, sc);

    KaleidoScope_FontDraw(play, str, -1, cxq - w / 2, y, sc, r, g, b, a);
}

// Breaks text into lines of at most maxWq and draws each one centered; returns the number of lines
s32 KaleidoScope_FontDrawWrapped(PlayState* play, const char* str, s32 cxq, s32 y, s32 lineH, s32 maxWq,
                                        s32 sc, u8 r, u8 g, u8 b, u8 a) {
    const char* p = str;
    s32 lines = 0;

    while (*p != '\0' && lines < 6) {
        const char* lineStart = p;
        const char* lineEnd = p;
        const char* q = p;
        s32 w;

        while (true) {
            const char* wordEnd = q;
            while (*wordEnd != '\0' && *wordEnd != ' ') {
                wordEnd++;
            }
            w = KaleidoScope_FontWidthQ(lineStart, (s32)(wordEnd - lineStart), sc);
            if (w > maxWq && lineEnd != lineStart) {
                break;
            }
            lineEnd = wordEnd;
            if (*wordEnd == '\0') {
                break;
            }
            q = wordEnd + 1;
        }

        w = KaleidoScope_FontWidthQ(lineStart, (s32)(lineEnd - lineStart), sc);
        KaleidoScope_FontDraw(play, lineStart, (s32)(lineEnd - lineStart), cxq - w / 2, y + lines * lineH, sc, r, g, b,
                              a);
        p = lineEnd;
        if (*p == ' ') {
            p++;
        }
        lines++;
    }
    return lines;
}

static const TabItemText* KaleidoScope_FindItemText(u16 item) {
    s32 i;

    for (i = 0; i < TABITEM_TEXT_COUNT; i++) {
        if (sTabItemTexts[i].id == item) {
            return &sTabItemTexts[i];
        }
    }
    return NULL;
}

// Amount and maximum shown in the panel (magic arrows use the bow's ammo)
bool KaleidoScope_GetItemQty(u16 item, s32* qty, s32* maxQty) {
    if (KaleidoScope_ItemHasAmmo(item)) {
        *qty = (s32)AMMO(item);
        *maxQty = KaleidoScope_GetItemMaxAmmo(item);
        return true;
    }
    if (item == ITEM_ARROW_FIRE || item == ITEM_ARROW_ICE || item == ITEM_ARROW_LIGHT) {
        *qty = (s32)AMMO(ITEM_BOW);
        *maxQty = CUR_CAPACITY(UPG_QUIVER);
        return true;
    }
    return false;
}

bool KaleidoScope_GetItemText(u16 item, const char** name, const char** desc, const char** magic) {
    const TabItemText* text = KaleidoScope_FindItemText(item);

    if (text == NULL) {
        return false;
    }
    if (name != NULL) {
        *name = text->name;
    }
    if (desc != NULL) {
        *desc = text->desc;
    }
    if (magic != NULL) {
        *magic = text->magic;
    }
    return true;
}

void KaleidoScope_DrawDiamond(PlayState* play, s32 cx, s32 cy, s32 r, u8 cr, u8 cg, u8 cb, u8 a) {
    s32 i;

    for (i = -r; i <= r; i++) {
        s32 hw = r - abs(i);
        KaleidoScope_TabBarFill(play, cx - hw, cy + i, cx + hw + 1, cy + i + 1, cr, cg, cb, a);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Item detail panel, as in the remake: large item, name with quantity beside it, divider,
// description and magic cost. No box. The Portuguese texts come from sTabItemTexts (z_kaleido_tabfont.h);
// an item without text falls back to the game's original name.
// ---------------------------------------------------------------------------------------------------------------
#define DETAIL_NAME_SC 125
#define DETAIL_MAX_SC 85
#define DETAIL_DESC_SC 94
#define DETAIL_DESC_LINE_H 11

static void KaleidoScope_DrawItemDetailPanel(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 panelL = ITEM_DETAIL_X;
    s32 panelR = rightEdge - 8;
    s32 panelW = panelR - panelL;
    s32 centerX = (panelL + panelR) / 2;
    s32 availW = panelW - 12;
    u16 item = pauseCtx->cursorItem[PAUSE_ITEM];
    bool hasItem = (pauseCtx->cursorSpecialPos == 0) && (item != PAUSE_ITEM_NONE) && (item != ITEM_NONE) &&
                   (item < ARRAY_COUNT(gItemIcons));
    s32 iconSize = (panelW - 16 < 76) ? (panelW - 16) : 76;
    s32 iconX = centerX - iconSize / 2;
    s32 iconY = TAB_BAR_H + 16;
    s32 nameY = iconY + iconSize + 2;
    const TabItemText* text;
    s32 qty = 0;
    s32 maxQty = 0;
    bool hasQty;
    char qtyStr[16];
    char maxStr[16];

    if (panelW < 40) {
        return;
    }
    if (!hasItem) {
        // Empty slot: a faint code-drawn Triforce ornament in the black
        // panel instead of a blank void (three triangles of filled rows).
        s32 ty = TAB_BAR_H + 62;
        s32 row;

        KaleidoScope_SetupFillState(play);
        for (row = 0; row < 12; row++) {
            s32 hw = row / 2 + 1;

            KaleidoScope_TabBarFill(play, centerX - hw, ty + row, centerX + hw + 1, ty + row + 1, 92, 70, 40,
                                    (u8)(alpha * 160 / 255));
            KaleidoScope_TabBarFill(play, centerX - 13 - hw, ty + 12 + row, centerX - 13 + hw + 1, ty + 13 + row, 92,
                                    70, 40, (u8)(alpha * 160 / 255));
            KaleidoScope_TabBarFill(play, centerX + 13 - hw, ty + 12 + row, centerX + 13 + hw + 1, ty + 13 + row, 92,
                                    70, 40, (u8)(alpha * 160 / 255));
        }
        KaleidoScope_DrawDiamond(play, centerX, ty + 44, 2, 120, 92, 52, alpha);
        return;
    }

    text = KaleidoScope_FindItemText(item);
    hasQty = KaleidoScope_GetItemQty(item, &qty, &maxQty);

    OPEN_DISPS(play->state.gfxCtx);

    // No frame: the reference detail panel is plain black; only a soft
    // radial glow behind the large icon separates it from the void.
    KaleidoScope_SetupFillState(play);
    {
        s32 glowR = iconSize / 2 + 10;
        s32 gy;

        for (gy = -glowR; gy <= glowR; gy += 2) {
            s32 hw = (s32)(glowR * sqrtf(1.0f - (f32)(gy * gy) / (f32)(glowR * glowR)));
            u8 ga = (u8)(alpha * (glowR - abs(gy)) * 26 / (glowR * 255));

            if (hw > 0 && ga > 0) {
                KaleidoScope_TabBarFill(play, centerX - hw, iconY + iconSize / 2 + gy, centerX + hw,
                                        iconY + iconSize / 2 + gy + 2, 150, 118, 70, ga);
            }
        }
    }

    // Icone grande (RGBA32 32x32 ampliado)
    KaleidoScope_SetupFillState(play);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
    gDPLoadTextureBlock(POLY_OPA_DISP++, gItemIcons[item], G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
                        G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
    gSPWideTextureRectangle(POLY_OPA_DISP++, iconX << 2, iconY << 2, (iconX + iconSize) << 2, (iconY + iconSize) << 2,
                            G_TX_RENDERTILE, 0, 0, (1 << 10) * 32 / iconSize, (1 << 10) * 32 / iconSize);
    gDPPipeSync(POLY_OPA_DISP++);

    if (text == NULL) {
        // No text of its own: the game's original name (IA4 128x16 texture the game already loads for the cursor)
        s32 nameW = (panelW - 8 < 192) ? (panelW - 8) : 192;
        s32 nameH = nameW / 8;
        s32 nameX = centerX - nameW / 2;

        gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 244, 214, alpha);
        {
            static u32 sNameDiagLast = 0;
            static s32 sNameDiagCount = 0;
            if (sNameDiagCount < 12 && (u32)(play->state.frames - sNameDiagLast) >= 120) {
                const char* np = (const char*)pauseCtx->nameSegment;
                sNameDiagLast = play->state.frames;
                sNameDiagCount++;
                LUSLOG_INFO("NameTex diag #%d: seg=%p first=%.24s", sNameDiagCount, pauseCtx->nameSegment,
                            KaleidoScope_NameTextureReady(pauseCtx->nameSegment) ? np : "(empty)");
            }
        }
        if (KaleidoScope_NameTextureReady(pauseCtx->nameSegment)) {
            gDPLoadTextureBlock_4b(POLY_OPA_DISP++, pauseCtx->nameSegment, G_IM_FMT_IA, 128, 16, 0,
                                   G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                   G_TX_NOLOD, G_TX_NOLOD);
            gSPWideTextureRectangle(POLY_OPA_DISP++, nameX << 2, nameY << 2, (nameX + nameW) << 2, (nameY + nameH) << 2,
                                    G_TX_RENDERTILE, 0, 0, (1 << 10) * 128 / nameW, (1 << 10) * 16 / nameH);
        }
        gDPPipeSync(POLY_OPA_DISP++);

        if (hasQty) {
            if (maxQty > 0) {
                snprintf(qtyStr, sizeof(qtyStr), "%d/%d", (int)qty, (int)maxQty);
            } else {
                snprintf(qtyStr, sizeof(qtyStr), "%d", (int)qty);
            }
            KaleidoScope_FontDrawCentered(play, qtyStr, centerX * 4, nameY + nameH + 4, DETAIL_NAME_SC, 255, 244, 214,
                                          alpha);
        }
    } else {
        s32 nameSc = DETAIL_NAME_SC;
        s32 nameWq = KaleidoScope_FontWidthQ(text->name, -1, nameSc);
        s32 qtyWq = 0;
        s32 maxWq = 0;
        s32 sepWq = 13 * 4; // space + diamond + space, in quarter units
        s32 lineH = (TABFONT_GH * DETAIL_NAME_SC / 100) / 4 + 1;
        s32 maxDy = (TABFONT_ASCENT * (DETAIL_NAME_SC - DETAIL_MAX_SC) / 100 + 2) / 4;
        bool stacked = false;
        s32 dividerY;
        s32 descY;
        s32 lines = 0;

        // Name too big for the panel: reduces the scale to fit
        if (nameWq > availW * 4) {
            nameSc = nameSc * (availW * 4) / nameWq;
            if (nameSc < 70) {
                nameSc = 70;
            }
            nameWq = KaleidoScope_FontWidthQ(text->name, -1, nameSc);
        }

        if (hasQty) {
            snprintf(qtyStr, sizeof(qtyStr), "%d", (int)qty);
            snprintf(maxStr, sizeof(maxStr), "/%d", (int)maxQty);
            qtyWq = KaleidoScope_FontWidthQ(qtyStr, -1, DETAIL_NAME_SC);
            maxWq = (maxQty > 0) ? KaleidoScope_FontWidthQ(maxStr, -1, DETAIL_MAX_SC) : 0;
            stacked = (nameWq + sepWq + qtyWq + maxWq) > availW * 4;
        }

        if (!hasQty) {
            KaleidoScope_FontDraw(play, text->name, -1, centerX * 4 - nameWq / 2, nameY, nameSc, 255, 244, 214, alpha);
        } else if (!stacked) {
            s32 totalWq = nameWq + sepWq + qtyWq + maxWq;
            s32 xq = centerX * 4 - totalWq / 2;

            KaleidoScope_FontDraw(play, text->name, -1, xq, nameY, nameSc, 255, 244, 214, alpha);
            xq += nameWq;
            KaleidoScope_SetupFillState(play);
            KaleidoScope_DrawDiamond(play, (xq + sepWq / 2) / 4, nameY + lineH / 2 + 1, 2, 150, 118, 66, alpha);
            xq += sepWq;
            KaleidoScope_FontDraw(play, qtyStr, -1, xq, nameY, DETAIL_NAME_SC, 255, 244, 214, alpha);
            xq += qtyWq;
            if (maxQty > 0) {
                KaleidoScope_FontDraw(play, maxStr, -1, xq, nameY + maxDy, DETAIL_MAX_SC, 190, 176, 146, alpha);
            }
        } else {
            s32 totalWq = qtyWq + maxWq;

            KaleidoScope_FontDraw(play, text->name, -1, centerX * 4 - nameWq / 2, nameY, nameSc, 255, 244, 214, alpha);
            nameY += lineH;
            KaleidoScope_FontDraw(play, qtyStr, -1, centerX * 4 - totalWq / 2, nameY, DETAIL_NAME_SC, 255, 244, 214,
                                  alpha);
            if (maxQty > 0) {
                KaleidoScope_FontDraw(play, maxStr, -1, centerX * 4 - totalWq / 2 + qtyWq, nameY + maxDy,
                                      DETAIL_MAX_SC, 190, 176, 146, alpha);
            }
        }

        dividerY = nameY + lineH + 2;

        // Divider with a diamond in the center
        KaleidoScope_SetupFillState(play);
        KaleidoScope_TabBarFill(play, panelL + 4, dividerY, centerX - 6, dividerY + 1, 120, 92, 52, alpha);
        KaleidoScope_TabBarFill(play, centerX + 7, dividerY, panelR - 4, dividerY + 1, 120, 92, 52, alpha);
        KaleidoScope_DrawDiamond(play, centerX, dividerY, 2, 150, 118, 66, alpha);
        gDPPipeSync(POLY_OPA_DISP++);

        // Description and magic cost (only if the panel is wide enough; in 4:3 only the name remains)
        if (panelW >= 100) {
            descY = dividerY + 6;
            lines = KaleidoScope_FontDrawWrapped(play, text->desc, centerX * 4, descY, DETAIL_DESC_LINE_H, availW * 4,
                                                 DETAIL_DESC_SC, 222, 212, 186, alpha);
            if (text->magic[0] != '\0') {
                KaleidoScope_FontDrawCentered(play, text->magic, centerX * 4, descY + lines * DETAIL_DESC_LINE_H + 3,
                                              DETAIL_DESC_SC, 126, 214, 120, alpha);
            }
        }
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---------------------------------------------------------------------------------------------------------------
// Equipment tab, as in the remake: the equipment name appears inside the oval, at the bottom, over a gradient
// dark, with a diamond divider and the description (when it exists in sTabItemTexts). With no text of its own, uses the name
// original to the game (IA4 128x16 texture the game already loads for the cursor). The oval comes from
// KaleidoScope_GetEquipOvalRect (page units; 1 page unit ~ 1.03 screen units).
// ---------------------------------------------------------------------------------------------------------------
#define EQUIP_PAGE_TO_SCREEN 1.03f
#define EQUIP_NAME_SC 118
#define EQUIP_DESC_SC 90
#define EQUIP_DESC_LINE_H 10

// Half width of the ellipse (center cxs/cys, semi-axes hws/hhs) at height y
static s32 KaleidoScope_EquipOvalChord(f32 cys, f32 hws, f32 hhs, s32 y) {
    f32 t = ((f32)y + 0.5f - cys) / hhs;

    if (t >= 1.0f || t <= -1.0f) {
        return 0;
    }
    return (s32)(hws * sqrtf(1.0f - t * t));
}

static void KaleidoScope_DrawEquipDetailPanel(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s16 ocx, ocy, ohw, ohh;
    f32 cxs, cys, hws, hhs;
    u16 item = pauseCtx->cursorItem[PAUSE_EQUIP];
    bool hasItem = (pauseCtx->cursorSpecialPos == 0) && (item != PAUSE_ITEM_NONE) && (item != ITEM_NONE) &&
                   (item < ARRAY_COUNT(gItemIcons));
    const TabItemText* text = NULL;
    bool hasDesc;
    s32 centerX;
    s32 gradStart;
    s32 gradEnd;
    s32 y;
    s32 nameY;
    s32 dividerY;
    s32 halfDiv;

    KaleidoScope_GetEquipOvalRect(&ocx, &ocy, &ohw, &ohh);
    cxs = 160.0f + ocx * EQUIP_PAGE_TO_SCREEN;
    cys = 120.0f - ocy * EQUIP_PAGE_TO_SCREEN;
    hws = ohw * EQUIP_PAGE_TO_SCREEN;
    hhs = ohh * EQUIP_PAGE_TO_SCREEN;
    centerX = (s32)cxs;

    OPEN_DISPS(play->state.gfxCtx);

    // Dark gradient at the bottom of the oval (1-unit bands, sized to the ellipse chord at that height)
    gradStart = (s32)(cys + hhs * 0.05f);
    gradEnd = (s32)(cys + hhs) - 2;
    KaleidoScope_SetupFillState(play);
    for (y = gradStart; y < gradEnd; y++) {
        s32 chord = KaleidoScope_EquipOvalChord(cys, hws, hhs, y) - 1;
        f32 t = (f32)(y - gradStart) / (f32)(gradEnd - gradStart);
        u8 a = (u8)(alpha * (t * t * 0.55f + t * 0.30f) * 0.92f);

        if (chord > 0 && a > 0) {
            KaleidoScope_TabBarFill(play, centerX - chord, y, centerX + chord, y + 1, 6, 5, 4, a);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);

    if (hasItem) {
        text = KaleidoScope_FindItemText(item);
        hasDesc = (text != NULL) && (text->desc[0] != '\0');
        nameY = hasDesc ? (s32)(cys + hhs * 0.22f) : (s32)(cys + hhs * 0.56f);

        if (text != NULL) {
            s32 nameSc = EQUIP_NAME_SC;
            s32 availW = KaleidoScope_EquipOvalChord(cys, hws, hhs, nameY + 10) * 2 - 8;
            s32 nameWq = KaleidoScope_FontWidthQ(text->name, -1, nameSc);
            s32 lineH = (TABFONT_GH * EQUIP_NAME_SC / 100) / 4 + 1;

            if (nameWq > availW * 4) { // long name: reduces the scale to fit
                nameSc = nameSc * (availW * 4) / nameWq;
                if (nameSc < 70) {
                    nameSc = 70;
                }
                nameWq = KaleidoScope_FontWidthQ(text->name, -1, nameSc);
            }
            KaleidoScope_FontDraw(play, text->name, -1, centerX * 4 - nameWq / 2, nameY, nameSc, 255, 244, 214, alpha);
            dividerY = nameY + lineH + 2;
        } else {
            s32 nameW = KaleidoScope_EquipOvalChord(cys, hws, hhs, nameY + 8) * 2 - 10;
            s32 nameH;
            s32 nameX;

            if (nameW > 128) {
                nameW = 128;
            }
            nameH = nameW / 8;
            nameX = centerX - nameW / 2;
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE,
                              0, TEXEL0, 0, PRIMITIVE, 0);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 244, 214, alpha);
            if (KaleidoScope_NameTextureReady(pauseCtx->nameSegment)) {
                gDPLoadTextureBlock_4b(POLY_OPA_DISP++, pauseCtx->nameSegment, G_IM_FMT_IA, 128, 16, 0,
                                       G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                                       G_TX_NOLOD, G_TX_NOLOD);
                gSPWideTextureRectangle(POLY_OPA_DISP++, nameX << 2, nameY << 2, (nameX + nameW) << 2,
                                        (nameY + nameH) << 2, G_TX_RENDERTILE, 0, 0, (1 << 10) * 128 / nameW,
                                        (1 << 10) * 16 / nameH);
            }
            gDPPipeSync(POLY_OPA_DISP++);
            dividerY = nameY + nameH + 3;
        }

        // Divider with a diamond in the center
        halfDiv = KaleidoScope_EquipOvalChord(cys, hws, hhs, dividerY) - 8;
        if (halfDiv > 46) {
            halfDiv = 46;
        }
        KaleidoScope_SetupFillState(play);
        if (halfDiv > 8) {
            KaleidoScope_TabBarFill(play, centerX - halfDiv, dividerY, centerX - 6, dividerY + 1, 150, 118, 66, alpha);
            KaleidoScope_TabBarFill(play, centerX + 7, dividerY, centerX + halfDiv + 1, dividerY + 1, 150, 118, 66,
                                    alpha);
        }
        KaleidoScope_DrawDiamond(play, centerX, dividerY, 2, 190, 150, 84, alpha);
        gDPPipeSync(POLY_OPA_DISP++);

        if (hasDesc) {
            s32 descY = dividerY + 5;
            s32 wrapW = KaleidoScope_EquipOvalChord(cys, hws, hhs, descY + 2 * EQUIP_DESC_LINE_H) * 2 - 6;

            KaleidoScope_FontDrawWrapped(play, text->desc, centerX * 4, descY, EQUIP_DESC_LINE_H, wrapW * 4,
                                         EQUIP_DESC_SC, 222, 212, 186, alpha);
        }
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---------------------------------------------------------------------------------------------------------------
// Rupees at the top right of the tab bar, as in the remake: icon, large quantity and smaller "/max".
// Keep TAB_RUPEE_MIN_ROOM equal to TABBED_PAUSE_RUPEE_MIN_ROOM in z_parameter.c (there the original counter is
// hidden only when this one has room to appear).
// ---------------------------------------------------------------------------------------------------------------
#define TAB_RUPEE_MIN_ROOM 60
#define TAB_RUPEE_MARGIN_R 6
#define TAB_RUPEE_GAP 4
#define TAB_RUPEE_ICON_W 16
#define TAB_RUPEE_ICON_H 16

// Formats with a thousands separator (1.000), as the remake does in Portuguese
static void KaleidoScope_FormatThousands(char* out, size_t size, s32 value) {
    if (value >= 1000) {
        snprintf(out, size, "%d.%03d", (int)(value / 1000), (int)(value % 1000));
    } else {
        snprintf(out, size, "%d", (int)value);
    }
}

static void KaleidoScope_DrawTabBarRupees(PlayState* play) {
    static const u8 sWalletColors[4][3] = {
        { 200, 255, 100 }, // carteira inicial (verde)
        { 130, 130, 255 }, // carteira do adulto (azul)
        { 255, 100, 100 }, // carteira do gigante (vermelha)
        { 255, 90, 255 },  // carteira do magnata (roxa)
    };
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 tabsEnd = TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 22;
    s32 rupees = (gSaveContext.rupees < 0) ? 0 : gSaveContext.rupees;
    s32 capacity = CUR_CAPACITY(UPG_WALLET);
    s32 wallet = CUR_UPG_VALUE(UPG_WALLET);
    char num[12];
    char maxStr[14];
    s32 numW;
    s32 maxW;
    s32 endX = rightEdge - TAB_RUPEE_MARGIN_R;
    s32 numX;
    s32 maxX;
    s32 iconX;
    s32 iconY = (TAB_BAR_H - TAB_RUPEE_ICON_H) / 2;
    u8 nr = 255, ng = 244, nb = 214;
    s32 numScale = 2;
    bool showMax = true;

    if (rightEdge - tabsEnd < TAB_RUPEE_MIN_ROOM) {
        return;
    }
    if (wallet < 0 || wallet > 3) {
        wallet = 0;
    }

    KaleidoScope_FormatThousands(num, sizeof(num), rupees);
    maxStr[0] = '/';
    KaleidoScope_FormatThousands(maxStr + 1, sizeof(maxStr) - 1, capacity);

    // Tries, in order: big number + "/max", only the big number, only the small number.
    // With TAB_RUPEE_MIN_ROOM guaranteed, the last option always fits (the original counter only disappears if it fits).
    maxW = KaleidoScope_PixelTextWidth(maxStr, 1);
    numW = KaleidoScope_PixelTextWidth(num, 2);
    maxX = endX - maxW;
    numX = maxX - 3 - numW;
    iconX = numX - TAB_RUPEE_GAP - TAB_RUPEE_ICON_W;
    if (iconX < tabsEnd + 4) {
        showMax = false;
        numX = endX - numW;
        iconX = numX - TAB_RUPEE_GAP - TAB_RUPEE_ICON_W;
        if (iconX < tabsEnd + 4) {
            numScale = 1;
            numW = KaleidoScope_PixelTextWidth(num, 1);
            numX = endX - numW;
            iconX = numX - TAB_RUPEE_GAP - TAB_RUPEE_ICON_W;
            if (iconX < tabsEnd + 4) {
                return;
            }
        }
    }

    // Same colors as the original HUD: green with a full wallet, gray with zero
    if (rupees != 0 && rupees >= capacity) {
        nr = 120, ng = 255, nb = 0;
    } else if (rupees == 0) {
        nr = 150, ng = 150, nb = 150;
    }

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);

    // Icon: the original HUD rupee texture (IA8 16x16), tinted with the wallet color
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, sWalletColors[wallet][0], sWalletColors[wallet][1],
                    sWalletColors[wallet][2], alpha);
    gDPLoadTextureBlock(POLY_OPA_DISP++, gRupeeCounterIconTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 16, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                        G_TX_NOLOD, G_TX_NOLOD);
    gSPWideTextureRectangle(POLY_OPA_DISP++, iconX << 2, iconY << 2, (iconX + TAB_RUPEE_ICON_W) << 2,
                            (iconY + TAB_RUPEE_ICON_H) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
    gDPPipeSync(POLY_OPA_DISP++);

    // Returns to filled-rectangle state for the numbers
    KaleidoScope_SetupFillState(play);

    KaleidoScope_DrawPixelText(play, num, numX, (TAB_BAR_H - 7 * numScale) / 2, numScale, nr, ng, nb, alpha);
    if (showMax) {
        KaleidoScope_DrawPixelText(play, maxStr, maxX, (TAB_BAR_H - 14) / 2 + 14 - 7, 1, 170, 160, 140, alpha);
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---------------------------------------------------------------------------------------------------------------
// Footer hints (bottom-right corner), as in the remake: "Select (A)" and "Back (B)".
// ---------------------------------------------------------------------------------------------------------------
#define FOOTER_STRIP_T 221
#define FOOTER_SC 94

static void KaleidoScope_DrawFooterBadge(PlayState* play, s32 cx, s32 cy, u8 alpha) {
    static const u8 sHalf[11] = { 2, 3, 4, 4, 5, 5, 5, 4, 4, 3, 2 };
    s32 i;

    for (i = 0; i < 11; i++) {
        KaleidoScope_TabBarFill(play, cx - sHalf[i], cy - 5 + i, cx + sHalf[i] + 1, cy - 4 + i, 110, 84, 48, alpha);
    }
}

static void KaleidoScope_DrawFooterHints(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 selW = KaleidoScope_FontWidthQ(sTabHintSelect, -1, FOOTER_SC) / 4;
    s32 backW = KaleidoScope_FontWidthQ(sTabHintBack, -1, FOOTER_SC) / 4;
    s32 gap = 4;
    s32 between = 14;
    s32 margin = 10;
    s32 totalW = selW + gap + 11 + between + backW + gap + 11;
    s32 x1 = rightEdge - margin - totalW;
    s32 x2 = x1 + selW + gap + 11 + between;
    s32 cy = FOOTER_STRIP_T + 9;
    s32 textY = FOOTER_STRIP_T + 3;
    s32 badgeAx = x1 + selW + gap + 5;
    s32 badgeBx = x2 + backW + gap + 5;
    s32 hintW;

    // Translucent black strip behind the hints, thin gold rule on top
    KaleidoScope_SetupFillState(play);
    KaleidoScope_TabBarFill(play, x1 - 12, FOOTER_STRIP_T, rightEdge, SCREEN_HEIGHT, 8, 6, 5, (u8)(alpha * 8 / 10));
    KaleidoScope_TabBarFill(play, x1 - 12, FOOTER_STRIP_T, rightEdge, FOOTER_STRIP_T + 1, 140, 108, 62,
                            (u8)(alpha * 3 / 4));
    KaleidoScope_DrawFooterBadge(play, badgeAx, cy, alpha);
    KaleidoScope_DrawFooterBadge(play, badgeBx, cy, alpha);

    KaleidoScope_FontDraw(play, sTabHintSelect, -1, x1 * 4, textY, FOOTER_SC, 236, 226, 196, alpha);
    KaleidoScope_FontDraw(play, sTabHintBack, -1, x2 * 4, textY, FOOTER_SC, 236, 226, 196, alpha);

    hintW = KaleidoScope_FontWidthQ("A", -1, 70);
    KaleidoScope_FontDraw(play, "A", -1, badgeAx * 4 - hintW / 2, cy - 4, 70, 255, 244, 214, alpha);
    hintW = KaleidoScope_FontWidthQ("B", -1, 70);
    KaleidoScope_FontDraw(play, "B", -1, badgeBx * 4 - hintW / 2, cy - 4, 70, 255, 244, 214, alpha);
}

// ---------------------------------------------------------------------------------------------------------------
// Item page background: brown with subtle grain and vignette, and the right side (detail panel) in black
// with a smooth transition. Drawn behind everything, after the dark fill.
// ---------------------------------------------------------------------------------------------------------------
static void KaleidoScope_DrawItemPageBackground(PlayState* play, u8 alpha, bool withDetailPanel) {
    s32 l = OTRGetRectDimensionFromLeftEdge(0);
    s32 r = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 panelX = ITEM_DETAIL_X - 14;
    s32 y;
    s32 i;

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);

    // Dark-brown base with fine horizontal grain, as in the reference
    KaleidoScope_TabBarFill(play, l, 0, r, SCREEN_HEIGHT, 46, 33, 21, alpha);
    for (y = TAB_BAR_H + 2; y < SCREEN_HEIGHT; y += 4) {
        KaleidoScope_TabBarFill(play, l, y, r, y + 1, 0, 0, 0, (u8)(alpha * 30 / 255));
    }
    for (y = TAB_BAR_H + 10; y < SCREEN_HEIGHT; y += 16) {
        KaleidoScope_TabBarFill(play, l, y, r, y + 1, 128, 96, 58, (u8)(alpha * 16 / 255));
    }

    // Vignette at the top and bottom
    for (i = 0; i < 6; i++) {
        u8 a = (u8)(alpha * ((6 - i) * 14) / 255);
        KaleidoScope_TabBarFill(play, l, TAB_BAR_H + 1 + i * 3, r, TAB_BAR_H + 4 + i * 3, 0, 0, 0, a);
        KaleidoScope_TabBarFill(play, l, SCREEN_HEIGHT - 3 - i * 3, r, SCREEN_HEIGHT - i * 3, 0, 0, 0, a);
    }

    // Transition to the black right panel (item page only)
    if (withDetailPanel) {
        for (i = 0; i < 6; i++) {
            u8 a = (u8)(alpha * ((i + 1) * 36) / 255);
            KaleidoScope_TabBarFill(play, panelX - 18 + i * 3, 0, panelX - 15 + i * 3, SCREEN_HEIGHT, 0, 0, 0, a);
        }
        KaleidoScope_TabBarFill(play, panelX, 0, r, SCREEN_HEIGHT, 5, 5, 7, alpha);
    }
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---------------------------------------------------------------------------------------------------------------
// Collection tab, as in the remake: black left panel with the highlighted item (name, divider and description) and, on the right,
// a bronze hexagon with the medallions at the vertices and the spiritual stones in the center. Slot positions come from
// z_kaleido_collect.c (sQuestSlotLayout); here only what sits behind the icons (background and frames) and the panel is drawn.
// ---------------------------------------------------------------------------------------------------------------
#define QUEST_PANEL_EDGE 128
#define QUEST_PANEL_CX 66
#define QUEST_PREVIEW_SIZE 64
#define QUEST_PREVIEW_Y 62
#define QUEST_NAME_SC 118
#define QUEST_DESC_SC 90
#define QUEST_DESC_LINE_H 10

typedef struct {
    const char* name;
    const char* desc;
} QuestSlotText;

// Index = slot of the Collection tab.
static const QuestSlotText sQuestSlotTexts[25] = {
    { "Forest Medallion", "Sacred medallion of Saria, Sage of the Forest." },
    { "Fire Medallion", "Sacred medallion of Darunia, Sage of Fire." },
    { "Water Medallion", "Sacred medallion of Ruto, Sage of Water." },
    { "Spirit Medallion", "Sacred medallion of Nabooru, Sage of Spirit." },
    { "Shadow Medallion", "Sacred medallion of Impa, Sage of Shadow." },
    { "Light Medallion", "Sacred medallion of Rauru, Sage of Light." },
    { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL },
    { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL }, { NULL, NULL },
    { "Kokiri's Emerald", "Spiritual Stone of the forest, entrusted by the Great Deku Tree." },
    { "Goron's Ruby", "Spiritual Stone of the Gorons, a gift from Darunia." },
    { "Zora's Sapphire", "Spiritual Stone of the Zoras, given by Princess Ruto." },
    { "Stone of Agony", "Makes the controller rumble when a secret is nearby." },
    { "Gerudo Membership Card", "Proof that you are an honorary member of the Gerudo thieves." },
    { "Gold Skulltula Token", "Tokens of the Gold Skulltulas you have defeated." },
    { "Piece of Heart", "Collect four pieces to gain a new heart container." },
};

// Smooth shapes: the discs and hexagon tips use 64x64 IA8 textures with an anti-aliased edge (4 bits of alpha),
// generated once by code and stretched with bilinear filtering; the straight parts are rectangles with 1/4-unit
// precision (~1 pixel). So nothing looks "stepped", unlike the other tabs.
#define QUEST_AA_TEX 64
enum { QUEST_TEX_DISC, QUEST_TEX_TR, QUEST_TEX_TL, QUEST_TEX_BR, QUEST_TEX_BL, QUEST_TEX_COUNT };

static u8 sQuestAATex[QUEST_TEX_COUNT][QUEST_AA_TEX * QUEST_AA_TEX];
static bool sQuestAATexReady = false;

static void KaleidoScope_QuestInitAATex(void) {
    s32 x;
    s32 y;
    s32 t;

    if (sQuestAATexReady) {
        return;
    }

    for (y = 0; y < QUEST_AA_TEX; y++) {
        for (x = 0; x < QUEST_AA_TEX; x++) {
            f32 xc = (f32)x + 0.5f;
            f32 yc = (f32)y + 0.5f;
            f32 dx = xc - 32.0f;
            f32 dy = yc - 32.0f;
            f32 d[QUEST_TEX_COUNT];

            // distance (in texels) inward into the shape; >= 0.5 = fully covered
            d[QUEST_TEX_DISC] = 31.0f - sqrtf(dx * dx + dy * dy);
            d[QUEST_TEX_TR] = (yc - xc) * 0.70710678f;
            d[QUEST_TEX_TL] = (yc - (64.0f - xc)) * 0.70710678f;
            d[QUEST_TEX_BR] = (64.0f - xc - yc) * 0.70710678f;
            d[QUEST_TEX_BL] = (xc - yc) * 0.70710678f;

            for (t = 0; t < QUEST_TEX_COUNT; t++) {
                f32 cov = 0.5f + d[t];

                if (cov < 0.0f) {
                    cov = 0.0f;
                }
                if (cov > 1.0f) {
                    cov = 1.0f;
                }
                sQuestAATex[t][y * QUEST_AA_TEX + x] = (u8)(0xF0 | (s32)(cov * 15.0f + 0.5f));
            }
        }
    }
    sQuestAATexReady = true;
}

static void KaleidoScope_QuestTexBind(PlayState* play, s32 which) {
    OPEN_DISPS(play->state.gfxCtx);

    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    gDPLoadTextureBlock(POLY_OPA_DISP++, sQuestAATex[which], G_IM_FMT_IA, G_IM_SIZ_8b, QUEST_AA_TEX, QUEST_AA_TEX, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Solid rectangle (coordinates in quarter units) sampling the opaque center of the disc texture
static void KaleidoScope_QuestSolidQ(PlayState* play, s32 l, s32 t, s32 r, s32 b, u8 cr, u8 cg, u8 cb, u8 ca) {
    OPEN_DISPS(play->state.gfxCtx);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cg, cb, ca);
    gSPWideTextureRectangle(POLY_OPA_DISP++, l, t, r, b, G_TX_RENDERTILE, 32 << 5, 32 << 5, 0, 0);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Whole texture stretched over the rectangle (quarter units)
static void KaleidoScope_QuestTexRectQ(PlayState* play, s32 l, s32 t, s32 r, s32 b, u8 cr, u8 cg, u8 cb, u8 ca) {
    OPEN_DISPS(play->state.gfxCtx);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cg, cb, ca);
    gSPWideTextureRectangle(POLY_OPA_DISP++, l, t, r, b, G_TX_RENDERTILE, 0, 0,
                            (1 << 10) * (QUEST_AA_TEX * 4) / (r - l), (1 << 10) * (QUEST_AA_TEX * 4) / (b - t));

    CLOSE_DISPS(play->state.gfxCtx);
}

// Disc of radius rq (quarter units) centered at (cxq, cyq); the texture leaves 1 texel of margin at the edge
static void KaleidoScope_QuestDiscQ(PlayState* play, s32 cxq, s32 cyq, s32 rq, u8 cr, u8 cg, u8 cb, u8 ca) {
    s32 half = (rq * 32 + 15) / 31;

    KaleidoScope_QuestTexRectQ(play, cxq - half, cyq - half, cxq + half, cyq + half, cr, cg, cb, ca);
}

// Collection tab background (drawn behind the icons): black left panel, hexagon, stone strip and
// round frames of each slot (the selected one is gold and lighter, in place of the cursor).
bool KaleidoScope_GetQuestSlotText(s16 slot, const char** name, const char** desc) {
    if (slot < 0 || slot >= 25 || sQuestSlotTexts[slot].name == NULL) {
        return false;
    }
    if (name != NULL) {
        *name = sQuestSlotTexts[slot].name;
    }
    if (desc != NULL) {
        *desc = sQuestSlotTexts[slot].desc;
    }
    return true;
}

static void KaleidoScope_DrawQuestFrames(PlayState* play, u8 alpha) {
    // Hexagon layers, bottom to top: gold border, stone, gold fillet and core (circumradius in units)
    static const struct {
        s16 r;
        u8 cr, cg, cb;
    } sHexLayers[4] = { { 78, 140, 108, 62 }, { 76, 74, 55, 36 }, { 64, 120, 92, 54 }, { 63, 62, 46, 30 } };
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 l = OTRGetRectDimensionFromLeftEdge(0);
    s16 selected = (pauseCtx->cursorSpecialPos == 0) ? pauseCtx->cursorSlot[PAUSE_QUEST] : -1;
    s32 hcx;
    s32 hcy;
    s32 lxq;
    s32 rxq;
    s32 dummyY;
    s16 ringR;
    s16 slot;
    s32 i;
    s32 k;

    KaleidoScope_QuestInitAATex();
    KaleidoScope_GetQuestSlotCenterQ(19, &hcx, &hcy, &ringR);

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);

    // Black left panel, with a smooth transition (18 strips of 1 unit) into the brown
    for (i = 0; i < 18; i++) {
        u8 a = (u8)(alpha * (18 - i) * (18 - i) / 324);
        KaleidoScope_TabBarFill(play, QUEST_PANEL_EDGE + i, 0, QUEST_PANEL_EDGE + i + 1, SCREEN_HEIGHT, 6, 6, 9, a);
    }
    KaleidoScope_TabBarFill(play, l, 0, QUEST_PANEL_EDGE, SCREEN_HEIGHT, 6, 6, 9, alpha);

    // Hexagon: straight middle part (solid rectangles)...
    KaleidoScope_QuestTexBind(play, QUEST_TEX_DISC);
    for (k = 0; k < 4; k++) {
        s32 rq = sHexLayers[k].r * 4;
        s32 hq = rq / 2;
        s32 wq = (rq * 866 + 500) / 1000;

        KaleidoScope_QuestSolidQ(play, hcx - wq, hcy - hq, hcx + wq, hcy + hq, sHexLayers[k].cr, sHexLayers[k].cg,
                                 sHexLayers[k].cb, alpha);
    }

    // ...and the four slanted tips (anti-aliased triangular textures)
    for (i = 0; i < 4; i++) {
        KaleidoScope_QuestTexBind(play, QUEST_TEX_TR + i);
        for (k = 0; k < 4; k++) {
            s32 rq = sHexLayers[k].r * 4;
            s32 hq = rq / 2;
            s32 wq = (rq * 866 + 500) / 1000;
            s32 x0 = (i == 0 || i == 2) ? hcx : hcx - wq; // i: 0=TR 1=TL 2=BR 3=BL
            s32 y0 = (i <= 1) ? hcy - rq : hcy + hq;

            KaleidoScope_QuestTexRectQ(play, x0, y0, x0 + wq, y0 + (rq - hq), sHexLayers[k].cr, sHexLayers[k].cg,
                                       sHexLayers[k].cb, alpha);
        }
    }

    // Central strip of the spiritual stones
    KaleidoScope_GetQuestSlotCenterQ(18, &lxq, &dummyY, &ringR);
    KaleidoScope_GetQuestSlotCenterQ(20, &rxq, &dummyY, &ringR);
    KaleidoScope_SetupFillState(play);
    KaleidoScope_TabBarFill(play, lxq / 4 - 18, hcy / 4 - 16, rxq / 4 + 18, hcy / 4 + 16, 150, 118, 66, alpha);
    KaleidoScope_TabBarFill(play, lxq / 4 - 17, hcy / 4 - 15, rxq / 4 + 17, hcy / 4 + 15, 60, 44, 28, alpha);

    // Round frames
    KaleidoScope_QuestTexBind(play, QUEST_TEX_DISC);
    for (slot = 0; slot < 25; slot++) {
        s32 sxq;
        s32 syq;
        s16 ring;
        bool owned;

        if (!KaleidoScope_GetQuestSlotCenterQ(slot, &sxq, &syq, &ring)) {
            continue;
        }
        owned = KaleidoScope_IsQuestSlotOwned(slot);

        if (slot == selected) {
            // Selected: bright gold fill ring inside a white outline, as in
            // the reference slot language.
            KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4 + 16, 255, 226, 140, (u8)(alpha * 90 / 255));
            KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4 + 8, 255, 252, 240, alpha);
            KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4, 196, 144, 32, alpha);
        } else {
            KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4 + 4, owned ? 140 : 84, owned ? 110 : 66,
                                    owned ? 64 : 44, alpha);
            KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4, 24, 18, 13, alpha);
        }
        KaleidoScope_QuestDiscQ(play, sxq, syq, ring * 4 - 8, owned ? 34 : 28, owned ? 25 : 21, owned ? 17 : 15,
                                alpha);
    }
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}

// Collection tab left panel: highlighted item, name, divider with diamond and description
static void KaleidoScope_DrawQuestDetailPanel(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s16 slot = pauseCtx->cursorSlot[PAUSE_QUEST];
    const QuestSlotText* text;
    char nameBuf[64];
    s32 pieces = (gSaveContext.inventory.questItems >> 28) & 0xF;
    s32 iconX = QUEST_PANEL_CX - QUEST_PREVIEW_SIZE / 2;
    s32 iconY = QUEST_PREVIEW_Y;
    s32 availWq = (QUEST_PANEL_EDGE - 14) * 4;
    s32 nameSc = QUEST_NAME_SC;
    s32 nameWq;
    s32 nameY;
    s32 dividerY;
    s32 lineH;
    s32 halfDiv;

    if (pauseCtx->cursorSpecialPos != 0 || slot < 0 || slot >= 25 || !KaleidoScope_IsQuestSlotOwned(slot)) {
        return;
    }
    text = &sQuestSlotTexts[slot];
    if (text->name == NULL) {
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);

    // Large item (medallions/stones etc. are RGBA32 24x24; the heart piece is IA8 48x48)
    KaleidoScope_SetupFillState(play);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    if (slot == 24) {
        gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                          TEXEL0, 0, PRIMITIVE, 0);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 90, 90, alpha);
        gDPLoadTextureBlock(POLY_OPA_DISP++, gItemIcons[0x79 + pieces], G_IM_FMT_IA, G_IM_SIZ_8b, 48, 48, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
        gSPWideTextureRectangle(POLY_OPA_DISP++, iconX << 2, iconY << 2, (iconX + QUEST_PREVIEW_SIZE) << 2,
                                (iconY + QUEST_PREVIEW_SIZE) << 2, G_TX_RENDERTILE, 0, 0,
                                (1 << 10) * 48 / QUEST_PREVIEW_SIZE, (1 << 10) * 48 / QUEST_PREVIEW_SIZE);
    } else {
        void* icon = (slot < 6)    ? (void*)gItemIcons[ITEM_MEDALLION_FOREST + slot]
                     : (slot < 21) ? (void*)gItemIcons[ITEM_KOKIRI_EMERALD + slot - 18]
                                   : (void*)gItemIcons[ITEM_STONE_OF_AGONY + slot - 21];

        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
        gDPLoadTextureBlock(POLY_OPA_DISP++, icon, G_IM_FMT_RGBA, G_IM_SIZ_32b, 24, 24, 0, G_TX_NOMIRROR | G_TX_WRAP,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSPWideTextureRectangle(POLY_OPA_DISP++, iconX << 2, iconY << 2, (iconX + QUEST_PREVIEW_SIZE) << 2,
                                (iconY + QUEST_PREVIEW_SIZE) << 2, G_TX_RENDERTILE, 0, 0,
                                (1 << 10) * 24 / QUEST_PREVIEW_SIZE, (1 << 10) * 24 / QUEST_PREVIEW_SIZE);
    }
    gDPPipeSync(POLY_OPA_DISP++);

    // Name (with the count on items that stack)
    if (slot == 23) {
        snprintf(nameBuf, sizeof(nameBuf), "%s  %d", text->name, (int)gSaveContext.inventory.gsTokens);
    } else if (slot == 24) {
        snprintf(nameBuf, sizeof(nameBuf), "%s (%d/4)", text->name, (int)pieces);
    } else {
        snprintf(nameBuf, sizeof(nameBuf), "%s", text->name);
    }

    nameWq = KaleidoScope_FontWidthQ(nameBuf, -1, nameSc);
    if (nameWq > availWq) { // long name: reduces the scale to fit
        nameSc = nameSc * availWq / nameWq;
        if (nameSc < 70) {
            nameSc = 70;
        }
        nameWq = KaleidoScope_FontWidthQ(nameBuf, -1, nameSc);
    }
    nameY = iconY + QUEST_PREVIEW_SIZE + 8;
    lineH = (TABFONT_GH * nameSc / 100) / 4 + 1;
    KaleidoScope_FontDraw(play, nameBuf, -1, QUEST_PANEL_CX * 4 - nameWq / 2, nameY, nameSc, 255, 244, 214, alpha);

    // Divider with a diamond
    dividerY = nameY + lineH + 3;
    halfDiv = 46;
    KaleidoScope_SetupFillState(play);
    KaleidoScope_TabBarFill(play, QUEST_PANEL_CX - halfDiv, dividerY, QUEST_PANEL_CX - 6, dividerY + 1, 150, 118, 66,
                            alpha);
    KaleidoScope_TabBarFill(play, QUEST_PANEL_CX + 7, dividerY, QUEST_PANEL_CX + halfDiv + 1, dividerY + 1, 150, 118,
                            66, alpha);
    KaleidoScope_DrawDiamond(play, QUEST_PANEL_CX, dividerY, 2, 190, 150, 84, alpha);
    gDPPipeSync(POLY_OPA_DISP++);

    if (text->desc != NULL && text->desc[0] != '\0') {
        KaleidoScope_FontDrawWrapped(play, text->desc, QUEST_PANEL_CX * 4, dividerY + 6, QUEST_DESC_LINE_H,
                                     (QUEST_PANEL_EDGE - 16) * 4, QUEST_DESC_SC, 222, 212, 186, alpha);
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---- System tab sidebar (on the Map page) ----
#define MAP_SIDEBAR_MAX_BUTTONS 7
// Positions in screen units (320x240). To move everything further left/right, change only MAP_SIDEBAR_X.
#define MAP_SIDEBAR_X 0
#define MAP_SIDEBAR_W 104
#define MAP_SIDEBAR_BTN_X (MAP_SIDEBAR_X + 8)
#define MAP_SIDEBAR_BTN_W 88
#define MAP_SIDEBAR_BTN_H 21
#define MAP_SIDEBAR_BTN_Y0 38
#define MAP_SIDEBAR_BTN_Y0_CONFIRM 96 // on the confirmation screen the buttons move down to make room for the warning
#define MAP_SIDEBAR_BTN_STEP 26

typedef enum {
    MAP_SIDEBAR_VIEW_MAIN,    // Save / Load / Journal / Control List / Map / Settings / Title Screen
    MAP_SIDEBAR_VIEW_SLOTS,   // File 1..3 / Back
    MAP_SIDEBAR_VIEW_CONFIRM, // warning + Load / Cancel
    MAP_SIDEBAR_VIEW_TITLE,   // Title Screen / Cancel
} MapSidebarView;

typedef enum {
    MAP_SIDEBAR_SAVE,
    MAP_SIDEBAR_LOAD,
    MAP_SIDEBAR_JOURNAL,
    MAP_SIDEBAR_CONTROL_LIST, // was "Special Actions": shows the Control List panel (System view)
    MAP_SIDEBAR_MAP,          // shows the full map (Map view)
    MAP_SIDEBAR_SETTINGS,
    MAP_SIDEBAR_TITLE,
} MapSidebarMainButton;

// Same soft-reset path as the reset hotkey / debug console.
void TitleSetup_Init(GameState* gameState);
// (The old sMapSidebarControls toggle is gone: the Control List panel is
// simply what the System view draws on the right, the map is the Map view.)

// Defined in soh/soh/SohGui/Menu.cpp (opens/closes the Ship menu, the same as Esc)
extern void SohGui_ToggleMenuFromPause(void);

static s16 sMapSidebarView = MAP_SIDEBAR_VIEW_MAIN;
static s16 sMapSidebarIndex = 0;
static s16 sMapSidebarSlot = 0; // file chosen on the confirmation screen
static s16 sTouchPendingPage = -1; // tab target still being stepped to, -1 = none
static s32 sTouchDeferredAction = 0; // Back/OK held until a pending tab jump arrives
static s16 sGlassPendingSidebar = -1; // Glass bottom-bar action to run once the Map page arrives
static bool sSavePanelResetPending = false; // reset the Tabbed save panel choice on the next prompt frame

static void KaleidoScope_MapSidebarSfx(u16 sfxId) {
    Audio_PlaySfxGeneral(sfxId, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultReverb);
}

static void KaleidoScope_MapSidebarSetView(s16 view, s16 index) {
    sMapSidebarView = view;
    sMapSidebarIndex = index;
}

static s32 KaleidoScope_MapSidebarButtonCount(void) {
    switch (sMapSidebarView) {
        case MAP_SIDEBAR_VIEW_SLOTS:
            return 4;
        case MAP_SIDEBAR_VIEW_CONFIRM:
        case MAP_SIDEBAR_VIEW_TITLE:
            return 2;
        default:
            return 7;
    }
}

// Fills the button textures for the current screen and returns how many there are
static s32 KaleidoScope_MapSidebarGetLabels(u8** texs, s32* widths) {
    switch (sMapSidebarView) {
        case MAP_SIDEBAR_VIEW_SLOTS:
            texs[0] = sSidebarTexFile1, widths[0] = SIDEBAR_TEX_FILE1_W;
            texs[1] = sSidebarTexFile2, widths[1] = SIDEBAR_TEX_FILE2_W;
            texs[2] = sSidebarTexFile3, widths[2] = SIDEBAR_TEX_FILE3_W;
            texs[3] = sSidebarTexBack, widths[3] = SIDEBAR_TEX_BACK_W;
            return 4;
        case MAP_SIDEBAR_VIEW_CONFIRM:
            texs[0] = sSidebarTexLoad, widths[0] = SIDEBAR_TEX_LOAD_W;
            texs[1] = sSidebarTexCancel, widths[1] = SIDEBAR_TEX_CANCEL_W;
            return 2;
        case MAP_SIDEBAR_VIEW_TITLE:
            texs[0] = NULL, widths[0] = 0; // Title Screen: font label
            texs[1] = sSidebarTexCancel, widths[1] = SIDEBAR_TEX_CANCEL_W;
            return 2;
        default:
            texs[0] = sSidebarTexSave, widths[0] = SIDEBAR_TEX_SAVE_W;
            texs[1] = sSidebarTexLoad, widths[1] = SIDEBAR_TEX_LOAD_W;
            texs[2] = NULL, widths[2] = 0; // Journal: drawn with KaleidoScope_FontDraw
            texs[3] = NULL, widths[3] = 0; // Control List: font label
            texs[4] = NULL, widths[4] = 0; // Map: font label
            texs[5] = sSidebarTexSettings, widths[5] = SIDEBAR_TEX_SETTINGS_W;
            texs[6] = NULL, widths[6] = 0; // Title Screen: font label
            return 7;
    }
}

// Slot with a valid save compatible with the installed game files (same rule as file selection)
bool KaleidoScope_MapSidebarSlotUsable(s32 slot) {
    SaveFileMetaInfo* meta = Save_GetSaveMetaInfo(slot);

    if (!meta->valid) {
        return false;
    }
    if (meta->requiresMasterQuest && !ResourceMgr_GameHasMasterQuest()) {
        return false;
    }
    if (meta->requiresOriginal && !ResourceMgr_GameHasOriginal()) {
        return false;
    }
    return true;
}

// The sidebar focus is the map's left "special point" (where the page arrow was). Entering and leaving it already
// is handled by z_kaleido_map_PAL.c: left at the map edge enters, right returns to the map.
static bool KaleidoScope_MapSidebarHasFocus(PauseContext* pauseCtx) {
    return pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0 && sTouchPendingPage < 0 &&
           pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT;
}

// Same as pressing B on the page: opens the "Save?" prompt
void KaleidoScope_MapSidebarOpenSavePrompt(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;

    pauseCtx->mode = 0;
    pauseCtx->promptChoice = 0;
    sSavePanelResetPending = true;
    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
    gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
        gSaveContext.buttonStatus[3] = BTN_DISABLED;
    gSaveContext.buttonStatus[4] = BTN_ENABLED;
    gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
        gSaveContext.buttonStatus[8] = BTN_DISABLED;
    gSaveContext.hudVisibilityMode = 0;
    Interface_ChangeHudVisibilityMode(50);
    pauseCtx->unk_1EC = 0;
    pauseCtx->state = 7;
}

// Loads another file and restarts the game on it. Follows FileChoose_LoadGame (z_file_choose.c): the difference is that here
// the current PlayState is ended by the ongoing game itself.
void KaleidoScope_MapSidebarLoadSlot(PlayState* play, s32 slot) {
    KaleidoScope_MapSidebarSfx(NA_SE_SY_FSEL_DECIDE_L);
    Randomizer_WaitForGeneration();
    gSaveContext.fileNum = slot;
    gSaveContext.gameMode = GAMEMODE_NORMAL;

    Sram_OpenSave();
    SET_NEXT_GAMESTATE(&play->state, Play_Init, PlayState);
    play->state.running = false;

    gSaveContext.respawn[0].entranceIndex = ENTR_LOAD_OPENING;
    gSaveContext.respawnFlag = 0;
    gSaveContext.seqId = (u8)NA_BGM_DISABLED;
    gSaveContext.natureAmbienceId = 0xFF;
    gSaveContext.showTitleCard = true;
    if (!CVarGetInteger(CVAR_ENHANCEMENT("DogFollowsEverywhere"), 0)) {
        gSaveContext.dogParams = 0;
    }
    gSaveContext.timerState = TIMER_STATE_OFF;
    gSaveContext.subTimerState = SUBTIMER_STATE_OFF;
    gSaveContext.eventInf[0] = 0;
    gSaveContext.eventInf[1] = 0;
    gSaveContext.eventInf[2] = 0;
    gSaveContext.eventInf[3] = 0;
    gSaveContext.prevHudVisibilityMode = 0x32;
    gSaveContext.nayrusLoveTimer = 0;
    gSaveContext.healthAccumulator = 0;
    gSaveContext.magicState = MAGIC_STATE_IDLE;
    gSaveContext.prevMagicState = MAGIC_STATE_IDLE;
    gSaveContext.forcedSeqId = NA_BGM_GENERAL_SFX;
    gSaveContext.skyboxTime = 0;
    gSaveContext.nextTransitionType = TRANS_NEXT_TYPE_DEFAULT;
    gSaveContext.nextCutsceneIndex = 0xFFEF;
    gSaveContext.cutsceneTrigger = 0;
    gSaveContext.chamberCutsceneNum = 0;
    gSaveContext.nextDayTime = 0xFFFF;
    gSaveContext.retainWeatherMode = 0;

    for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
        gSaveContext.buttonStatus[buttonIndex] = BTN_ENABLED;
    }

    gSaveContext.forceRisingButtonAlphas = gSaveContext.nextHudVisibilityMode = gSaveContext.hudVisibilityMode =
        gSaveContext.hudVisibilityModeTimer = gSaveContext.magicCapacity = 0;

    gSaveContext.magicFillTarget = gSaveContext.magic;
    gSaveContext.magic = 0;
    gSaveContext.magicLevel = gSaveContext.magic;

    gSaveContext.naviTimer = 0;

    GameInteractor_ExecuteOnLoadGame(gSaveContext.fileNum);

    KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, 0);
}

// B inside the sidebar goes back one screen (instead of opening the save prompt). Returns true if it handled B.
static bool KaleidoScope_MapSidebarHandleBack(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (!KaleidoScope_IsTabbedMapPage(pauseCtx)) {
        return false;
    }
    if (!KaleidoScope_MapSidebarHasFocus(pauseCtx) || sMapSidebarView == MAP_SIDEBAR_VIEW_MAIN) {
        return false;
    }

    if (sMapSidebarView == MAP_SIDEBAR_VIEW_TITLE) {
        KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, MAP_SIDEBAR_TITLE);
    } else if (sMapSidebarView == MAP_SIDEBAR_VIEW_CONFIRM) {
        KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_SLOTS, sMapSidebarSlot);
    } else {
        KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, MAP_SIDEBAR_LOAD);
    }
    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
    return true;
}

static void KaleidoScope_MapSidebarActivate(PlayState* play);

static void KaleidoScope_MapSidebarUpdate(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    Input* input = &play->state.input[0];
    bool dpad = CVarGetInteger(CVAR_SETTING("DPadOnPause"), 0);
    s32 count;

    if (!KaleidoScope_MapSidebarHasFocus(pauseCtx)) {
        // The cursor went back to the map: next time the sidebar is entered it starts at the main menu
        KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, 0);
        return;
    }
    count = KaleidoScope_MapSidebarButtonCount();
    if (sMapSidebarIndex < 0) {
        sMapSidebarIndex = 0;
    } else if (sMapSidebarIndex >= count) {
        sMapSidebarIndex = count - 1;
    }
    if (sMapSidebarSlot < 0 || sMapSidebarSlot > 2) {
        sMapSidebarSlot = 0;
    }

    if ((pauseCtx->stickRelY > 30) || (dpad && CHECK_BTN_ALL(input->press.button, BTN_DUP))) {
        if (sMapSidebarIndex > 0) {
            sMapSidebarIndex--;
            KaleidoScope_MapSidebarSfx(NA_SE_SY_CURSOR);
        }
    } else if ((pauseCtx->stickRelY < -30) || (dpad && CHECK_BTN_ALL(input->press.button, BTN_DDOWN))) {
        if (sMapSidebarIndex < count - 1) {
            sMapSidebarIndex++;
            KaleidoScope_MapSidebarSfx(NA_SE_SY_CURSOR);
        }
    }

    if (!CHECK_BTN_ALL(input->press.button, BTN_A)) {
        return;
    }

    KaleidoScope_MapSidebarActivate(play);
}

// Runs the focused sidebar button. Called from KaleidoScope_Update (via
// KaleidoScope_MapSidebarUpdate) in the same frame the tap/OK/gamepad A
// press was injected. This used to run only from the draw path, where the
// injected press could already be gone, so Save/Load/Journal taps merely
// highlighted the button and never activated it.
static void KaleidoScope_MapSidebarActivate(PlayState* play) {
    switch (sMapSidebarView) {
        case MAP_SIDEBAR_VIEW_MAIN:
            switch (sMapSidebarIndex) {
                case MAP_SIDEBAR_SAVE:
                    KaleidoScope_MapSidebarOpenSavePrompt(play);
                    break;
                case MAP_SIDEBAR_LOAD:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_SLOTS,
                                                   (gSaveContext.fileNum >= 0 && gSaveContext.fileNum < 3)
                                                       ? gSaveContext.fileNum
                                                       : 0);
                    break;
                case MAP_SIDEBAR_JOURNAL:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    QuestLog_OpenFromPause();
                    break;
                case MAP_SIDEBAR_CONTROL_LIST:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    sPauseMapShowSystem = true; // right panel = Control List
                    KaleidoScope_MapViewCloseList();
                    break;
                case MAP_SIDEBAR_MAP:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    sPauseMapShowSystem = false; // right panel = full map
                    play->pauseCtx.cursorSpecialPos = 0; // hand focus to the map cursor
                    break;
                case MAP_SIDEBAR_SETTINGS:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    SohGui_ToggleMenuFromPause();
                    break;
                case MAP_SIDEBAR_TITLE:
                    KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                    KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_TITLE, 1); // starts on Cancel
                    break;
            }
            break;

        case MAP_SIDEBAR_VIEW_TITLE:
            if (sMapSidebarIndex == 0) {
                KaleidoScope_MapSidebarSfx(NA_SE_SY_FSEL_DECIDE_L);
                KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, 0);
                SET_NEXT_GAMESTATE(&play->state, TitleSetup_Init, GameState);
                play->state.running = false;
            } else {
                KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, MAP_SIDEBAR_TITLE);
            }
            break;

        case MAP_SIDEBAR_VIEW_SLOTS:
            if (sMapSidebarIndex == 3) { // Back
                KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_MAIN, MAP_SIDEBAR_LOAD);
            } else if (!KaleidoScope_MapSidebarSlotUsable(sMapSidebarIndex)) {
                KaleidoScope_MapSidebarSfx(NA_SE_SY_ERROR); // empty or incompatible slot
            } else {
                KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                sMapSidebarSlot = sMapSidebarIndex;
                KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_CONFIRM, 1); // starts on "Cancel"
            }
            break;

        case MAP_SIDEBAR_VIEW_CONFIRM:
            if (sMapSidebarIndex == 0) {
                KaleidoScope_MapSidebarLoadSlot(play, sMapSidebarSlot);
            } else {
                KaleidoScope_MapSidebarSfx(NA_SE_SY_DECIDE);
                KaleidoScope_MapSidebarSetView(MAP_SIDEBAR_VIEW_SLOTS, sMapSidebarSlot);
            }
            break;
    }
}

static const char* KaleidoScope_SidebarFontLabel(s32 i) {
    bool id = gSaveContext.language == LANGUAGE_INDONESIAN_SETTING;

    if (sMapSidebarView == MAP_SIDEBAR_VIEW_TITLE) {
        return id ? "Layar Judul" : "Title Screen";
    }
    switch (i) {
        case MAP_SIDEBAR_JOURNAL:
            return id ? "Jurnal" : "Journal";
        case MAP_SIDEBAR_CONTROL_LIST:
            return id ? "Kontrol" : "Control";
        case MAP_SIDEBAR_MAP:
            return id ? "Peta" : "Map";
        case MAP_SIDEBAR_TITLE:
            return id ? "Layar Judul" : "Title Screen";
        default:
            return "";
    }
}

static void KaleidoScope_DrawMapSidebar(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    u8* texs[MAP_SIDEBAR_MAX_BUTTONS];
    s32 texW[MAP_SIDEBAR_MAX_BUTTONS];
    bool disabled[MAP_SIDEBAR_MAX_BUTTONS] = { false, false, false, false, false, false, false };
    s32 count;
    s32 selected;
    s32 y0Base;
    s32 i;

    // Input/activation runs in KaleidoScope_Update; drawing must not
    // consume presses (see KaleidoScope_MapSidebarActivate).
    if (!play->state.running) {
        return;
    }

    count = KaleidoScope_MapSidebarGetLabels(texs, texW);
    // Highlights the button only when the sidebar has focus
    selected = KaleidoScope_MapSidebarHasFocus(pauseCtx) ? sMapSidebarIndex : -1;
    y0Base = (sMapSidebarView == MAP_SIDEBAR_VIEW_CONFIRM || sMapSidebarView == MAP_SIDEBAR_VIEW_TITLE)
                 ? MAP_SIDEBAR_BTN_Y0_CONFIRM
                 : MAP_SIDEBAR_BTN_Y0;

    if (sMapSidebarView == MAP_SIDEBAR_VIEW_SLOTS) {
        for (i = 0; i < 3; i++) {
            disabled[i] = !KaleidoScope_MapSidebarSlotUsable(i);
        }
    }

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);

    // Near-black brown panel with a thin gold inner frame.
    KaleidoScope_TabBarFill(play, MAP_SIDEBAR_X, TAB_BAR_H + 8, MAP_SIDEBAR_X + MAP_SIDEBAR_W, SCREEN_HEIGHT - 14, 18,
                            13, 9, (u8)(alpha * 235 / 255));
    KaleidoScope_TabBarFill(play, MAP_SIDEBAR_X + 3, TAB_BAR_H + 11, MAP_SIDEBAR_X + MAP_SIDEBAR_W - 3,
                            TAB_BAR_H + 12, 150, 112, 62, alpha);
    KaleidoScope_TabBarFill(play, MAP_SIDEBAR_X + MAP_SIDEBAR_W - 4, TAB_BAR_H + 11,
                            MAP_SIDEBAR_X + MAP_SIDEBAR_W - 3, SCREEN_HEIGHT - 17, 150, 112, 62, alpha);
    KaleidoScope_TabBarFill(play, MAP_SIDEBAR_X + 3, SCREEN_HEIGHT - 18, MAP_SIDEBAR_X + MAP_SIDEBAR_W - 3,
                            SCREEN_HEIGHT - 17, 150, 112, 62, alpha);

    for (i = 0; i < count; i++) {
        s32 x0 = MAP_SIDEBAR_BTN_X;
        s32 y0 = y0Base + i * MAP_SIDEBAR_BTN_STEP;
        s32 x1 = x0 + MAP_SIDEBAR_BTN_W;
        s32 y1 = y0 + MAP_SIDEBAR_BTN_H;
        s32 band;

        // Divider between Load and the rest of the system menu.
        if (sMapSidebarView == MAP_SIDEBAR_VIEW_MAIN && i == MAP_SIDEBAR_JOURNAL) {
            KaleidoScope_TabBarFill(play, x0 + 6, y0 - 4, x1 - 6, y0 - 3, 150, 112, 62, alpha);
            KaleidoScope_DrawDiamond(play, (x0 + x1) / 2, y0 - 4, 2, 190, 150, 84, alpha);
        }
        // Dark slot-like button; the selected one is bright gold, as in
        // the reference slot language.
        for (band = 0; band < 3; band++) {
            s32 by0 = y0 + MAP_SIDEBAR_BTN_H * band / 3;
            s32 by1 = y0 + MAP_SIDEBAR_BTN_H * (band + 1) / 3;

            if (disabled[i]) {
                KaleidoScope_TabBarFill(play, x0, by0, x1, by1, 34, 27, 20, alpha);
            } else if (i == selected) {
                KaleidoScope_TabBarFill(play, x0, by0, x1, by1, (u8)(204 - band * 12), (u8)(152 - band * 10),
                                        (u8)(44 - band * 6), alpha);
            } else {
                KaleidoScope_TabBarFill(play, x0, by0, x1, by1, (u8)(56 - band * 6), (u8)(41 - band * 5),
                                        (u8)(27 - band * 3), alpha);
            }
        }
        KaleidoScope_TabBarFill(play, x0, y0, x1, y0 + 1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x0, y1 - 1, x1, y1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x0, y0, x0 + 1, y1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x1 - 1, y0, x1, y1, 140, 108, 62, alpha);
        if (i == selected) {
            // Bright selection glow frame, as in the reference menu.
            KaleidoScope_TabBarFill(play, x0 - 2, y0 - 2, x1 + 2, y0, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x0 - 2, y1, x1 + 2, y1 + 2, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x0 - 2, y0, x0, y1, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x1, y0, x1 + 2, y1, 255, 252, 240, alpha);
        }
        // Gold tick on whichever right-panel view is showing.
        if (sMapSidebarView == MAP_SIDEBAR_VIEW_MAIN &&
            ((i == MAP_SIDEBAR_CONTROL_LIST && sPauseMapShowSystem) ||
             (i == MAP_SIDEBAR_MAP && !sPauseMapShowSystem))) {
            KaleidoScope_TabBarFill(play, x1 - 12, y0 + 3, x1 - 5, y0 + 8, 236, 200, 116, alpha);
        }
        // Gold marker on the file currently in use
        if (sMapSidebarView == MAP_SIDEBAR_VIEW_SLOTS && i < 3 && i == gSaveContext.fileNum) {
            KaleidoScope_TabBarFill(play, x1 - 12, y0 + 8, x1 - 6, y0 + 14, 236, 200, 116, alpha);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);

    // Labels (IA8 textures colored by the primary color, as in the tab bar)
    gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0,
                      TEXEL0, 0, PRIMITIVE, 0);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);

    for (i = 0; i < count; i++) {
        s32 y = y0Base + i * MAP_SIDEBAR_BTN_STEP + (MAP_SIDEBAR_BTN_H - TAB_TEX_H / 4) / 2;

        if (texs[i] == NULL) { // font label, centred on the button
            const char* label = KaleidoScope_SidebarFontLabel(i);
            s32 labelY = y0Base + i * MAP_SIDEBAR_BTN_STEP + 6;
            s32 sc = 92;

            while (sc > 54 && KaleidoScope_FontWidthQ(label, -1, sc) > (MAP_SIDEBAR_BTN_W - 8) * 4) {
                sc -= 6;
            }
            KaleidoScope_FontDrawCentered(play, label, (MAP_SIDEBAR_BTN_X + MAP_SIDEBAR_BTN_W / 2) * 4, labelY, sc,
                                          (i == selected) ? 48 : 236, (i == selected) ? 32 : 226,
                                          (i == selected) ? 16 : 196, alpha);
        } else {
            s32 x = MAP_SIDEBAR_BTN_X + (MAP_SIDEBAR_BTN_W - texW[i] / 4) / 2;

            if (disabled[i]) {
                KaleidoScope_TabBarText(play, texs[i], texW[i], x, y, 110, 96, 78, alpha);
            } else if (i == selected) {
                KaleidoScope_TabBarText(play, texs[i], texW[i], x, y, 48, 32, 16, alpha);
            } else {
                KaleidoScope_TabBarText(play, texs[i], texW[i], x, y, 236, 226, 196, alpha);
            }
        }
    }

    // Confirmation screen warning
    if (sMapSidebarView == MAP_SIDEBAR_VIEW_CONFIRM) {
        KaleidoScope_TabBarText(play, sSidebarTexWarn1, SIDEBAR_TEX_WARN1_W, MAP_SIDEBAR_BTN_X + 2, 58, 236, 200, 116,
                                alpha);
        KaleidoScope_TabBarText(play, sSidebarTexWarn2, SIDEBAR_TEX_WARN2_W, MAP_SIDEBAR_BTN_X + 2, 70, 236, 200, 116,
                                alpha);
    }
    if (sMapSidebarView == MAP_SIDEBAR_VIEW_TITLE) {
        const char* warn = (gSaveContext.language == LANGUAGE_INDONESIAN_SETTING)
                               ? "Kembali ke layar judul?"
                               : "Return to the title screen?";

        KaleidoScope_FontDrawCentered(play, warn, (MAP_SIDEBAR_X + MAP_SIDEBAR_W / 2) * 4, 62, 72, 236, 200, 116,
                                      alpha);
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

// ---- Control List panel (System tab, right side) ----
// Original code-drawn gamepad silhouette (stacked filled rectangles/discs,
// no copied artwork) on a parchment panel, with mapping labels on both
// sides and leader lines to the control they name. Xbox / PlayStation
// default mapping (not the Switch button-swap): LT Target, LB/RB Quick
// Select, View Open Map, Menu Open Menu, RT Use Item, A Actions (Dash on
// hold), B Put Away, Y Jump, X Attack, D-pad accessory/ocarina/Navi/boots,
// right stick camera. PlayStation equivalents are in the footer line.

static void KaleidoScope_ControlDisc(PlayState* play, s32 cx, s32 cy, s32 r, u8 cr, u8 cg, u8 cb, u8 a) {
    s32 y;

    for (y = cy - r; y <= cy + r; y++) {
        f32 t = (f32)(y - cy) / (f32)(r + 1);
        s32 chord = (s32)((r + 1) * sqrtf(1.0f - t * t));

        if (chord > 0) {
            KaleidoScope_TabBarFill(play, cx - chord, y, cx + chord, y + 1, cr, cg, cb, a);
        }
    }
}

static void KaleidoScope_ControlRoundRect(PlayState* play, s32 x0, s32 y0, s32 x1, s32 y1, s32 rad, u8 cr, u8 cg,
                                          u8 cb, u8 a) {
    s32 y;

    for (y = y0; y < y1; y++) {
        s32 inset = 0;

        if (y < y0 + rad) {
            f32 t = (f32)(y0 + rad - y) / (f32)rad;
            inset = rad - (s32)(rad * sqrtf(1.0f - t * t));
        } else if (y >= y1 - rad) {
            f32 t = (f32)(y - (y1 - rad) + 1) / (f32)rad;
            inset = rad - (s32)(rad * sqrtf(1.0f - t * t));
        }
        KaleidoScope_TabBarFill(play, x0 + inset, y, x1 - inset, y + 1, cr, cg, cb, a);
    }
}

// One gamepad silhouette in a single colour; called twice (gold, slightly
// larger, then dark) to get an outlined body with grips.
static void KaleidoScope_ControlPadShape(PlayState* play, s32 cx, s32 cy, s32 w, s32 grow, u8 cr, u8 cg, u8 cb,
                                         u8 a) {
    s32 hw = w / 2 + grow;
    s32 hh = w * 26 / 100 + grow;
    s32 i;

    // Shoulder bumps (LT/LB and RT/RB) peeking over the top edge.
    KaleidoScope_ControlRoundRect(play, cx - hw + 6, cy - hh - 5 - grow, cx - hw + 30, cy - hh + 4, 4, cr, cg, cb, a);
    KaleidoScope_ControlRoundRect(play, cx + hw - 30, cy - hh - 5 - grow, cx + hw - 6, cy - hh + 4, 4, cr, cg, cb, a);
    // Main body.
    KaleidoScope_ControlRoundRect(play, cx - hw, cy - hh, cx + hw, cy + hh, 14 + grow, cr, cg, cb, a);
    // Grips: stacks stepping down and outward from the lower corners.
    for (i = 0; i < 16; i++) {
        s32 gy = cy + hh - 8 + i;
        s32 out = i * 3 / 4;
        s32 gw = 24 - i / 3;

        KaleidoScope_TabBarFill(play, cx - hw - out, gy, cx - hw - out + gw + grow, gy + 1, cr, cg, cb, a);
        KaleidoScope_TabBarFill(play, cx + hw + out - gw - grow, gy, cx + hw + out, gy + 1, cr, cg, cb, a);
    }
}

static void KaleidoScope_DrawControlList(PlayState* play) {
    typedef struct {
        const char* en;
        const char* id;
        s32 anchorDx; // leader-line target, offset from pad centre
        s32 anchorDy;
    } ControlRow;
    // Left column, top to bottom; anchors on the pad's left half.
    static const ControlRow rowsL[8] = {
        { "Target  LT", "Target  LT", -34, -30 },       { "Quick Select  LB", "Pilih Cepat  LB", -24, -28 },
        { "Open Map  View", "Buka Peta  View", -10, -16 }, { "Move  L Stick", "Bergerak  Stick L", -30, -6 },
        { "Accessory  D-pad", "Aksesori  D-pad", -18, 12 }, { "Ocarina  D-pad", "Ocarina  D-pad", -18, 12 },
        { "Navi  D-pad", "Navi  D-pad", -18, 12 },         { "Boots  D-pad", "Boots  D-pad", -18, 12 },
    };
    static const ControlRow rowsR[8] = {
        { "RT  Use Item", "RT  Pakai Item", 34, -30 },     { "RB  Quick Select", "RB  Pilih Cepat", 24, -28 },
        { "Menu  Open Menu", "Menu  Buka Menu", 10, -16 }, { "A  Actions / Dash", "A  Aksi / Dash", 32, 2 },
        { "B  Put Away", "B  Simpan", 40, -6 },            { "Y  Jump", "Y  Lompat", 32, -14 },
        { "X  Attack", "X  Serang", 24, -6 },              { "R Stick  Camera", "Stick R  Kamera", 14, 14 },
    };
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 x0 = MAP_SIDEBAR_X + MAP_SIDEBAR_W + 12;
    s32 x1 = rightEdge - 10;
    s32 y0 = 36;
    s32 y1 = 214;
    s32 band;
    s32 i;
    bool id = gSaveContext.language == LANGUAGE_INDONESIAN_SETTING;
    s32 padCx = (x0 + x1) / 2;
    s32 padCy = 122;
    s32 padW = (x1 - x0) * 42 / 100;
    s32 colW;

    if (x1 - x0 < 150) {
        return;
    }
    if (padW < 84) {
        padW = 84;
    } else if (padW > 124) {
        padW = 124;
    }
    colW = (x1 - x0 - padW) / 2 - 14;

    OPEN_DISPS(play->state.gfxCtx);
    KaleidoScope_SetupFillState(play);
    // Black-brown panel like the item detail panel, thin gold frame.
    for (band = 0; band < 6; band++) {
        KaleidoScope_TabBarFill(play, x0, y0 + (y1 - y0) * band / 6, x1, y0 + (y1 - y0) * (band + 1) / 6,
                                (u8)(26 - band * 2), (u8)(19 - band * 2), (u8)(13 - band), (u8)(alpha * 242 / 255));
    }
    KaleidoScope_TabBarFill(play, x0, y0, x1, y0 + 1, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, x0, y1 - 1, x1, y1, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, x0, y0, x0 + 1, y1, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, x1 - 1, y0, x1, y1, 140, 108, 62, alpha);
    KaleidoScope_DrawDiamond(play, padCx - 58, y0 + 13, 3, 190, 150, 84, alpha);
    KaleidoScope_DrawDiamond(play, padCx + 58, y0 + 13, 3, 190, 150, 84, alpha);
    KaleidoScope_FontDrawCentered(play, id ? "Kontrol" : "Control", padCx * 4, y0 + 7, 100, 255, 244, 214,
                                  alpha);
    KaleidoScope_FontDrawCentered(play, "Xbox / PlayStation", padCx * 4, y0 + 20, 58, 190, 168, 128, alpha);

    // Gamepad silhouette: gold outline pass, then the dark body.
    KaleidoScope_SetupFillState(play);
    KaleidoScope_ControlPadShape(play, padCx, padCy, padW, 2, 150, 112, 62, alpha);
    KaleidoScope_ControlPadShape(play, padCx, padCy, padW, 0, 40, 34, 30, alpha);
    // Left stick, D-pad (plus), right stick.
    KaleidoScope_ControlDisc(play, padCx - padW * 30 / 100, padCy - 6, 8, 70, 62, 56, alpha);
    KaleidoScope_ControlDisc(play, padCx - padW * 30 / 100, padCy - 6, 5, 30, 26, 24, alpha);
    KaleidoScope_TabBarFill(play, padCx - padW * 18 / 100 - 3, padCy + 4, padCx - padW * 18 / 100 + 4, padCy + 20, 70,
                            62, 56, alpha);
    KaleidoScope_TabBarFill(play, padCx - padW * 18 / 100 - 8, padCy + 9, padCx - padW * 18 / 100 + 9, padCy + 15, 70,
                            62, 56, alpha);
    KaleidoScope_ControlDisc(play, padCx + padW * 14 / 100, padCy + 14, 8, 70, 62, 56, alpha);
    KaleidoScope_ControlDisc(play, padCx + padW * 14 / 100, padCy + 14, 5, 30, 26, 24, alpha);
    // View / Menu dots and the ABXY diamond.
    KaleidoScope_ControlDisc(play, padCx - 10, padCy - 16, 3, 120, 108, 96, alpha);
    KaleidoScope_ControlDisc(play, padCx + 10, padCy - 16, 3, 120, 108, 96, alpha);
    {
        static const char* face[4] = { "Y", "X", "B", "A" };
        static const s32 faceDx[4] = { 0, -11, 11, 0 };
        static const s32 faceDy[4] = { -11, 0, 0, 11 };
        s32 fx = padCx + padW * 32 / 100;
        s32 fy = padCy - 6;

        for (i = 0; i < 4; i++) {
            KaleidoScope_ControlDisc(play, fx + faceDx[i], fy + faceDy[i], 6, 84, 74, 66, alpha);
            KaleidoScope_FontDrawCentered(play, face[i], (fx + faceDx[i]) * 4, fy + faceDy[i] - 4, 52, 236, 226, 196,
                                          alpha);
        }
    }

    // Mapping labels with leader lines to their control on the pad.
    for (i = 0; i < 8; i++) {
        s32 ry = y0 + 36 + i * 15;
        const char* labelL = id ? rowsL[i].id : rowsL[i].en;
        const char* labelR = id ? rowsR[i].id : rowsR[i].en;
        s32 scL = 58;
        s32 scR = 58;
        s32 lineY = ry + 4;
        s32 anchorLx = padCx + rowsL[i].anchorDx * padW / 100;
        s32 anchorRx = padCx + rowsR[i].anchorDx * padW / 100;

        while (scL > 40 && KaleidoScope_FontWidthQ(labelL, -1, scL) > colW * 4) {
            scL -= 6;
        }
        while (scR > 40 && KaleidoScope_FontWidthQ(labelR, -1, scR) > colW * 4) {
            scR -= 6;
        }
        // Left labels right-aligned against the pad; right labels left-aligned.
        KaleidoScope_FontDraw(play, labelL, -1,
                              (padCx - padW / 2 - 10) * 4 - KaleidoScope_FontWidthQ(labelL, -1, scL), ry, scL, 236,
                              226, 196, alpha);
        KaleidoScope_FontDraw(play, labelR, -1, (padCx + padW / 2 + 10) * 4, ry, scR, 236, 226, 196, alpha);
        KaleidoScope_SetupFillState(play);
        KaleidoScope_TabBarFill(play, padCx - padW / 2 - 8, lineY, anchorLx, lineY + 1, 150, 118, 66,
                                (u8)(alpha * 170 / 255));
        KaleidoScope_TabBarFill(play, anchorRx, lineY, padCx + padW / 2 + 8, lineY + 1, 150, 118, 66,
                                (u8)(alpha * 170 / 255));
        KaleidoScope_ControlDisc(play, anchorLx, lineY, 2, 190, 150, 84, alpha);
        KaleidoScope_ControlDisc(play, anchorRx, lineY, 2, 190, 150, 84, alpha);
    }

    KaleidoScope_FontDrawCentered(
        play,
        id ? "PlayStation: L2/L1/R2/R1, Silang Aksi, Lingkaran Simpan, Segitiga Lompat, Kotak Serang"
           : "PlayStation: L2/L1/R2/R1, Cross Actions, Circle Put Away, Triangle Jump, Square Attack",
        padCx * 4, y1 - 15, 50, 190, 168, 128, alpha);
    CLOSE_DISPS(play->state.gfxCtx);
}


// Glass draws the map itself inside its own frame: dungeon/world map, cursor and marks, without the
// old page sections or sidebar. Input inside the map draw keeps working; Glass gates it by focus zone.

void KaleidoScope_GlassDrawMapContent(PlayState* play, f32 shiftX) {
    PauseContext* pauseCtx = &play->pauseCtx;
    GraphicsContext* gfxCtx = play->state.gfxCtx;

    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL_42Opa(gfxCtx);
    gDPSetTextureFilter(POLY_OPA_DISP++, G_TF_BILERP);
    KaleidoScope_InitVertices(play, gfxCtx);
    // Glass is screen-space with camera (0,0,64), but the map geometry only
    // projects correctly under the Map page camera (-64,0,0): restore it for
    // the map, with settled offsets (no page-turn rotation/WREG drift, which
    // left the map skewed giant at the right with an empty centre).
    KaleidoScope_SetView(pauseCtx, -64.0f, 0.0f, 0.0f);
    {
        // MapView zoom/pan (identity until the user zooms).
        f32 mapScale = 0.78f;
        f32 mapTransY = 0.0f;
        f32 mapTransZ = 0.0f;

        KaleidoScope_MapViewSetDungeon(sInDungeonScene);
        if (pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0) {
            KaleidoScope_MapViewTransform(&mapScale, &mapTransY, &mapTransZ);
        }
        Matrix_Translate(93.55f, mapTransY, shiftX + mapTransZ, MTXMODE_NEW);
        Matrix_Scale(mapScale, mapScale, mapScale, MTXMODE_APPLY);
    }
    Matrix_RotateY(-1.57f, MTXMODE_APPLY);
    gSPMatrix(POLY_OPA_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    // The map draw polls stick/D-pad itself; mute that input unless Glass
    // focus is on the map content (rail/bar/panel/Journal must not move it).
    {
        Input* mapInput = &play->state.input[0];
        s16 savedStickX = pauseCtx->stickRelX;
        s16 savedStickY = pauseCtx->stickRelY;
        u16 savedPress = mapInput->press.button;
        u16 savedCur = mapInput->cur.button;
        bool mapInputActive = KaleidoScope_GlassMapInputActive();

        if (!mapInputActive) {
            pauseCtx->stickRelX = 0;
            pauseCtx->stickRelY = 0;
            mapInput->press.button &= ~(BTN_DUP | BTN_DDOWN | BTN_DLEFT | BTN_DRIGHT);
            mapInput->cur.button &= ~(BTN_DUP | BTN_DDOWN | BTN_DLEFT | BTN_DRIGHT);
        }
        if (sInDungeonScene) {
            KaleidoScope_DrawDungeonMap(play, gfxCtx);
            Gfx_SetupDL_42Opa(gfxCtx);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
            if (pauseCtx->cursorSpecialPos == 0) {
                KaleidoScope_DrawCursor(play, PAUSE_MAP);
            }
            if (CHECK_DUNGEON_ITEM(DUNGEON_COMPASS, gSaveContext.mapIndex)) {
                PauseMapMark_Draw(play);
            }
        } else {
            KaleidoScope_DrawWorldMap(play, gfxCtx);
        }
        if (!mapInputActive) {
            pauseCtx->stickRelX = savedStickX;
            pauseCtx->stickRelY = savedStickY;
            mapInput->press.button = savedPress;
            mapInput->cur.button = savedCur;
        }
    }
    KaleidoScope_SetView(pauseCtx, 0.0f, 0.0f, 64.0f);
    CLOSE_DISPS(gfxCtx);
}

// Glass Map tap: left/right thirds step the world-map point, top/bottom thirds
// step the dungeon floor, the middle only takes focus. Mirrors the stick
// navigation in z_kaleido_map_PAL.c (skip unvisited points / unavailable
// floors) without going through the page-arrow special positions, which in
// Glass mean rail/bar focus. Returns true when the cursor actually moved.
bool KaleidoScope_GlassMapTapStep(PlayState* play, s32 dirX, s32 dirY) {
    PauseContext* pauseCtx = &play->pauseCtx;
    InterfaceContext* interfaceCtx = &play->interfaceCtx;
    s32 dir;
    s32 i;

    pauseCtx->cursorSpecialPos = 0;
    pauseCtx->nameDisplayTimer = 0;

    if (sInDungeonScene) {
        dir = (dirY != 0) ? dirY : dirX; // left/right taps step floors too
        if (dir == 0) {
            return false;
        }
        // gMapData is NULL between Map_Destroy and Map_Init, and mapIndex /
        // unk_25A index dungeonItems[20] / sceneFlags / floorID rows: never
        // dereference them on a cold first Map open after loading.
        if (gMapData == NULL || gSaveContext.mapIndex >= 20 || interfaceCtx->unk_25A < 0 ||
            interfaceCtx->unk_25A >= 20) {
            return false;
        }
        if (pauseCtx->cursorX[PAUSE_MAP] != 0 || pauseCtx->cursorPoint[PAUSE_MAP] < 3 ||
            pauseCtx->cursorPoint[PAUSE_MAP] > 10) {
            // Cursor was on the dungeon items: take focus on the current floor first.
            pauseCtx->cursorX[PAUSE_MAP] = 0;
            pauseCtx->cursorPoint[PAUSE_MAP] = pauseCtx->dungeonMapSlot;
            if (pauseCtx->cursorPoint[PAUSE_MAP] < 3 || pauseCtx->cursorPoint[PAUSE_MAP] > 10) {
                pauseCtx->cursorPoint[PAUSE_MAP] = 3;
            }
            pauseCtx->cursorSlot[PAUSE_MAP] = pauseCtx->cursorPoint[PAUSE_MAP];
            pauseCtx->cursorItem[PAUSE_MAP] = PAUSE_ITEM_NONE;
            return true;
        }
        for (i = pauseCtx->cursorPoint[PAUSE_MAP] - 3 + dir; i >= 0 && i < 8; i += dir) { // floorID/floorTexIndexOffset rows are [8]
            if ((gSaveContext.sceneFlags[gSaveContext.mapIndex].floors & gBitFlags[i]) ||
                (CHECK_DUNGEON_ITEM(DUNGEON_MAP, gSaveContext.mapIndex) &&
                 (gMapData->floorID[interfaceCtx->unk_25A][i] != 0))) {
                s32 oldTexIndex = R_MAP_TEX_INDEX;

                pauseCtx->cursorPoint[PAUSE_MAP] = (s16)(i + 3);
                pauseCtx->cursorSlot[PAUSE_MAP] = pauseCtx->cursorPoint[PAUSE_MAP];
                pauseCtx->cursorItem[PAUSE_MAP] = PAUSE_ITEM_NONE;
                pauseCtx->dungeonMapSlot = pauseCtx->cursorPoint[PAUSE_MAP];
                R_MAP_TEX_INDEX =
                    R_MAP_TEX_INDEX_BASE +
                    gMapData->floorTexIndexOffset[gSaveContext.mapIndex][pauseCtx->cursorPoint[PAUSE_MAP] - 3];
                if (oldTexIndex != R_MAP_TEX_INDEX) {
                    KaleidoScope_UpdateDungeonMap(play);
                }
                return true;
            }
        }
        return false;
    }

    dir = dirX;
    if (CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0) != 0) {
        dir = -dir; // the map image is flipped, so visual right is the previous point
    }
    if (dir == 0) {
        return false;
    }
    if (pauseCtx->cursorPoint[PAUSE_WORLD_MAP] < 0 || pauseCtx->cursorPoint[PAUSE_WORLD_MAP] > 11) {
        pauseCtx->cursorPoint[PAUSE_WORLD_MAP] = (dir > 0) ? -1 : 12;
    }
    for (i = 1; i <= 12; i++) { // wrap around both ends of the point list
        s32 point = (pauseCtx->cursorPoint[PAUSE_WORLD_MAP] + dir * i + 24) % 12;

        if (pauseCtx->worldMapPoints[point] != 0) {
            pauseCtx->cursorPoint[PAUSE_WORLD_MAP] = (s16)point;
            pauseCtx->cursorItem[PAUSE_MAP] = (u16)point;
            pauseCtx->cursorSlot[PAUSE_MAP] = (s16)(point + 0x1F);
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------------------------------------------
// ReDemake Glass pause layout (CVar gEnhancements.PauseMenuStyle == 1): dark blurred-look backdrop,
// vertical tab rail on the left, glass bottom bar, gold-ring chips in the ReDemake touch language.
// The page contents (items/equipment/collection/map) keep their existing draw paths and cursor state;
// only the chrome around them changes, so gamepad and native touch keep working unchanged.
// ---------------------------------------------------------------------------------------------------------------
#define GLASS_RAIL_W 58
#define GLASS_RAIL_Y0 44
#define GLASS_RAIL_STEP 32
#define GLASS_RAIL_COUNT 5
#define GLASS_BAR_Y 214
#define GLASS_BAR_H 22
#define GLASS_BAR_BTN_W 54
#define GLASS_BAR_BTN_GAP 6

bool KaleidoScope_GlassEnabled(void) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
           CVarGetInteger(CVAR_ENHANCEMENT("PauseMenuStyle"), 0) == 1;
}

static s32 KaleidoScope_GlassRailX(void) {
    return OTRGetRectDimensionFromLeftEdge(0) + 4;
}

// Rail entries 0..3 are the pause pages (same order as sTabBarLabels); entry 4 opens the Journal.
static void KaleidoScope_GlassRailRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    *x0 = KaleidoScope_GlassRailX();
    *x1 = *x0 + GLASS_RAIL_W;
    *y0 = GLASS_RAIL_Y0 + index * GLASS_RAIL_STEP;
    *y1 = *y0 + GLASS_RAIL_STEP - 2;
}

// Bottom bar buttons: 0 Save, 1 Load, 2 Settings (Back/OK stay the touch chrome pills in the corners)
static void KaleidoScope_GlassBarRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 total = 3 * GLASS_BAR_BTN_W + 2 * GLASS_BAR_BTN_GAP;
    s32 start = (SCREEN_WIDTH - total) / 2;

    *x0 = start + index * (GLASS_BAR_BTN_W + GLASS_BAR_BTN_GAP);
    *x1 = *x0 + GLASS_BAR_BTN_W;
    *y0 = GLASS_BAR_Y;
    *y1 = *y0 + GLASS_BAR_H;
}

// Small gold Triforce emblem (three triangles) drawn with scanline fills; (cx, top) is the top vertex.
static void KaleidoScope_GlassTriforce(PlayState* play, s32 cx, s32 top, s32 size, u8 alpha) {
    s32 row;

    for (row = 0; row < size; row++) {
        s32 half = (row * size) / (2 * size) + 1;
        s32 y = top + row;

        // top triangle
        KaleidoScope_TabBarFill(play, cx - half, y, cx + half, y + 1, 236, 200, 116, alpha);
        // bottom-left and bottom-right triangles
        KaleidoScope_TabBarFill(play, cx - size - half, y + size, cx - size + half, y + size + 1, 236, 200, 116,
                                alpha);
        KaleidoScope_TabBarFill(play, cx + size - half, y + size, cx + size + half, y + size + 1, 236, 200, 116,
                                alpha);
    }
}

// Glass backdrop: real gameplay blur (the captured pause framebuffer is
// downsampled to 160x120 in the N64-res buffer and drawn back full-screen with
// bilinear filtering, then darkened), with the dark gradient + vignette as
// fallback when the framebuffers are unavailable or the setting is off.
void KaleidoScope_GlassDrawBackdrop(PlayState* play, u8 alpha) {
    s32 l = OTRGetRectDimensionFromLeftEdge(0);
    s32 r = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 y;
    s32 i;
    bool blur = CVarGetInteger(CVAR_ENHANCEMENT("PauseGlassBlur"), 1) != 0 && gPauseFrameBuffer >= 0 &&
                gN64ResFrameBuffer >= 0;

    OPEN_DISPS(play->state.gfxCtx);
    if (blur) {
        // Downsample the captured gameplay frame, then upsample it blurred.
        gDPSetOtherMode(POLY_OPA_DISP++,
                        G_AD_DISABLE | G_CD_DISABLE | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                            G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE,
                        G_AC_NONE | G_ZS_PRIM | G_RM_CLD_SURF | G_RM_CLD_SURF2);
        gSPClearGeometryMode(POLY_OPA_DISP++, G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
        gSPSetGeometryMode(POLY_OPA_DISP++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
        gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, ENVIRONMENT, TEXEL0, 0, ENVIRONMENT,
                          0, 0, 0, 0, ENVIRONMENT);
        gDPSetEnvColor(POLY_OPA_DISP++, 255, 255, 255, 255);
        gsSPSetFB(POLY_OPA_DISP++, gN64ResFrameBuffer);
        gDPSetScissor(POLY_OPA_DISP++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        gDPSetTextureImageFB(POLY_OPA_DISP++, 0, 0, 0, gPauseFrameBuffer);
        gDPImageRectangle(POLY_OPA_DISP++, 0, 0, 0, 0, 160 << 2, 120 << 2, OTRGetGameRenderWidth(),
                          OTRGetGameRenderHeight(), G_TX_RENDERTILE, OTRGetGameRenderWidth(),
                          OTRGetGameRenderHeight());
        gsSPResetFB(POLY_OPA_DISP++);
        gDPSetScissor(POLY_OPA_DISP++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        gDPSetEnvColor(POLY_OPA_DISP++, 255, 255, 255, alpha);
        gDPSetTextureImageFB(POLY_OPA_DISP++, 0, 0, 0, gN64ResFrameBuffer);
        gDPImageRectangle(POLY_OPA_DISP++, l << 2, 0, 0, 0, r << 2, SCREEN_HEIGHT << 2, 160, 120, G_TX_RENDERTILE,
                          SCREEN_WIDTH, SCREEN_HEIGHT);
        gDPPipeSync(POLY_OPA_DISP++);
    }
    KaleidoScope_SetupFillState(play);
    for (y = 0; y < SCREEN_HEIGHT; y += 8) {
        s32 t = (y * 18) / SCREEN_HEIGHT;
        u8 a = blur ? (u8)(alpha * 80 / 255) : alpha;

        KaleidoScope_TabBarFill(play, l, y, r, y + 8, (u8)(8 + t / 3), (u8)(10 + t / 3), (u8)(18 + t), a);
    }
    for (i = 0; i < 8; i++) {
        u8 a = (u8)(alpha * ((8 - i) * 8) / 255);

        KaleidoScope_TabBarFill(play, l, i * 3, r, i * 3 + 3, 0, 0, 0, a);
        KaleidoScope_TabBarFill(play, l, SCREEN_HEIGHT - 3 - i * 3, r, SCREEN_HEIGHT - i * 3, 0, 0, 0, a);
        KaleidoScope_TabBarFill(play, l + i * 3, 0, l + i * 3 + 3, SCREEN_HEIGHT, 0, 0, 0, a);
        KaleidoScope_TabBarFill(play, r - 3 - i * 3, 0, r - i * 3, SCREEN_HEIGHT, 0, 0, 0, a);
    }
    // Gold frame
    KaleidoScope_TabBarFill(play, l + 2, 2, r - 2, 3, 150, 118, 66, alpha);
    KaleidoScope_TabBarFill(play, l + 2, SCREEN_HEIGHT - 3, r - 2, SCREEN_HEIGHT - 2, 150, 118, 66, alpha);
    KaleidoScope_TabBarFill(play, l + 2, 2, l + 3, SCREEN_HEIGHT - 2, 150, 118, 66, alpha);
    KaleidoScope_TabBarFill(play, r - 3, 2, r - 2, SCREEN_HEIGHT - 2, 150, 118, 66, alpha);
    KaleidoScope_GlassTriforce(play, l + 12, 5, 4, alpha);
    KaleidoScope_GlassTriforce(play, r - 12, 5, 4, alpha);
    gDPPipeSync(POLY_OPA_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
}

const char* KaleidoScope_GlassLabel(s32 index) {
    bool indonesian = gSaveContext.language == LANGUAGE_INDONESIAN_SETTING;
    static const char* en[GLASS_RAIL_COUNT] = { "Collection", "Equipment", "Items", "Map", "Journal" };
    static const char* id[GLASS_RAIL_COUNT] = { "Koleksi", "Perlengkapan", "Item", "Peta", "Jurnal" };

    if (index < 0 || index >= GLASS_RAIL_COUNT) {
        return "";
    }
    return indonesian ? id[index] : en[index];
}

// ---- Native touch hit-zones (TouchMenu bridge in TouchHud.h) ----
// Pointer coordinates arrive normalized (0..1) and are converted to screen units here. Taps move the
// existing cursor or inject the same button press the gamepad would produce, so all equip/sidebar logic
// stays in its current place. Nothing here runs while native touch is disabled.
#define TOUCH_TAP_SLOP 14.0f
#define TOUCH_SWIPE_MIN_DX 40.0f
#define TOUCH_CHIP_Y0 190
#define TOUCH_CHIP_Y1 216
#define TOUCH_CHIP_GAP 4
#define TOUCH_PAGE_TO_SCREEN 1.03f

enum { TOUCH_PHASE_DOWN, TOUCH_PHASE_MOVE, TOUCH_PHASE_UP, TOUCH_PHASE_CANCEL };
enum {
    TOUCH_HIT_NONE,
    TOUCH_HIT_TAB,
    TOUCH_HIT_ITEM_SLOT,
    TOUCH_HIT_EQUIP_CHIP,
    TOUCH_HIT_EQUIP_SLOT,
    TOUCH_HIT_QUEST_SLOT,
    TOUCH_HIT_SIDEBAR_BTN,
    TOUCH_HIT_MAP_AREA,
    TOUCH_HIT_GLASS_TAB,
    TOUCH_HIT_GLASS_BAR,
    TOUCH_HIT_TAB_PREV, // L box at the left end of the tab bar
    TOUCH_HIT_TAB_NEXT, // R box at the right end of the tab bar
};

static bool sTouchGestureActive = false;
static s32 sTouchGestureId = -1;
static f32 sTouchDownX = 0.0f;
static f32 sTouchDownY = 0.0f;
static f32 sTouchMaxDevX = 0.0f;
static f32 sTouchMaxDevY = 0.0f;

// Equip chips follow the single assignment model (ItemAssign.h): one chip per
// logical target of the current scheme, labelled for that scheme.

static void KaleidoScope_TouchCursorSfx(void) {
    Audio_PlaySfxGeneral(NA_SE_SY_CURSOR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
}

static void KaleidoScope_TouchInject(PlayState* play, u16 button) {
    play->state.input[0].press.button |= button;
}

// Same "selected item" rule as the detail panel, plus a slot the chips can compare against cButtonSlots
static bool KaleidoScope_TouchChipItemValid(PauseContext* pauseCtx) {
    u16 item = pauseCtx->cursorItem[PAUSE_ITEM];
    s16 slot = pauseCtx->cursorSlot[PAUSE_ITEM];

    return (pauseCtx->cursorSpecialPos == 0) && (item != PAUSE_ITEM_NONE) && (item != ITEM_NONE) &&
           (item < ARRAY_COUNT(gItemIcons)) && (slot >= 0) && (slot < 24);
}

// Single source of chip geometry for drawing and hit-testing (screen units)
static bool KaleidoScope_TouchChipRect(s32 chip, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 panelL = ITEM_DETAIL_X;
    s32 panelR = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH) - 8;
    s32 avail = panelR - panelL - 8;
    s32 count = ItemAssign_TargetCount();
    s32 chipW;
    s32 total;
    s32 start;

    if (chip < 0 || chip >= count || avail < 50) {
        return false;
    }
    chipW = (avail - (count - 1) * TOUCH_CHIP_GAP) / count;
    if (chipW > 40) {
        chipW = 40;
    }
    total = count * chipW + (count - 1) * TOUCH_CHIP_GAP;
    start = (panelL + panelR - total) / 2;
    *x0 = start + chip * (chipW + TOUCH_CHIP_GAP);
    *x1 = *x0 + chipW;
    *y0 = TOUCH_CHIP_Y0;
    *y1 = TOUCH_CHIP_Y1;
    return true;
}

static void KaleidoScope_DrawTouchEquipChips(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 chip;

    if (!TouchMenu_Enabled() || !KaleidoScope_TouchChipItemValid(pauseCtx)) {
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);
    for (chip = 0; chip < ItemAssign_TargetCount(); chip++) {
        s32 x0, y0, x1, y1;
        bool held = ItemAssign_IsAssigned(ItemAssign_TargetAt(chip), pauseCtx->cursorSlot[PAUSE_ITEM],
                                          pauseCtx->cursorItem[PAUSE_ITEM]);

        if (!KaleidoScope_TouchChipRect(chip, &x0, &y0, &x1, &y1)) {
            continue;
        }
        if (held) {
            KaleidoScope_TabBarFill(play, x0, y0, x1, y1, 92, 68, 40, alpha);
        } else {
            KaleidoScope_TabBarFill(play, x0, y0, x1, y1, 46, 34, 24, alpha);
        }
        KaleidoScope_TabBarFill(play, x0, y0, x1, y0 + 1, 120, 92, 52, alpha);
        KaleidoScope_TabBarFill(play, x0, y1 - 1, x1, y1, 120, 92, 52, alpha);
        KaleidoScope_TabBarFill(play, x0, y0, x0 + 1, y1, 120, 92, 52, alpha);
        KaleidoScope_TabBarFill(play, x1 - 1, y0, x1, y1, 120, 92, 52, alpha);
        if (held) {
            KaleidoScope_TabBarFill(play, x0, y1 - 3, x1, y1 - 1, 236, 200, 116, alpha);
        }
    }
    gDPPipeSync(POLY_OPA_DISP++);

    for (chip = 0; chip < ItemAssign_TargetCount(); chip++) {
        s32 x0, y0, x1, y1;
        const char* label = ItemAssign_TargetLabel(ItemAssign_TargetAt(chip));
        bool held = ItemAssign_IsAssigned(ItemAssign_TargetAt(chip), pauseCtx->cursorSlot[PAUSE_ITEM],
                                          pauseCtx->cursorItem[PAUSE_ITEM]);
        s32 sc = 100;

        if (!KaleidoScope_TouchChipRect(chip, &x0, &y0, &x1, &y1)) {
            continue;
        }
        while (sc > 55 && KaleidoScope_FontWidthQ(label, -1, sc) > (x1 - x0 - 4) * 4) {
            sc -= 5;
        }
        if (held) {
            KaleidoScope_FontDrawCentered(play, label, (x0 + x1) * 2, y0 + 7, sc, 255, 244, 214, alpha);
        } else {
            KaleidoScope_FontDrawCentered(play, label, (x0 + x1) * 2, y0 + 7, sc, 190, 176, 146, alpha);
        }
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

static void KaleidoScope_TouchSidebarBtnRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 y0Base = (sMapSidebarView == MAP_SIDEBAR_VIEW_CONFIRM || sMapSidebarView == MAP_SIDEBAR_VIEW_TITLE)
                     ? MAP_SIDEBAR_BTN_Y0_CONFIRM
                     : MAP_SIDEBAR_BTN_Y0;

    *x0 = MAP_SIDEBAR_BTN_X;
    *x1 = *x0 + MAP_SIDEBAR_BTN_W;
    *y0 = y0Base + index * MAP_SIDEBAR_BTN_STEP;
    *y1 = *y0 + MAP_SIDEBAR_BTN_H;
}

static void KaleidoScope_TouchItemSlotRect(s16 slot, f32* x0, f32* y0, f32* x1, f32* y1) {
    // The draw path translates by -ITEM_PAGE_SHIFT_X in world units before scaling the page by
    // ITEM_PAGE_SCALE, so the shift reaches the screen unscaled by the page scale.
    f32 cx = 160.0f + gKaleidoItemSlotLayout[slot][0] * TOUCH_PAGE_TO_SCREEN -
             ITEM_PAGE_SHIFT_X * (TOUCH_PAGE_TO_SCREEN / ITEM_PAGE_SCALE);
    f32 cy = 120.0f - gKaleidoItemSlotLayout[slot][1] * TOUCH_PAGE_TO_SCREEN;
    f32 hw = (KaleidoScope_GetItemSlotFrameRight(slot) - gKaleidoItemSlotLayout[slot][0]) * TOUCH_PAGE_TO_SCREEN + 1.0f;
    f32 hh =
        (gKaleidoItemSlotLayout[slot][1] - KaleidoScope_GetItemSlotFrameBottom(slot)) * TOUCH_PAGE_TO_SCREEN + 1.0f;

    *x0 = cx - hw;
    *x1 = cx + hw;
    *y0 = cy - hh;
    *y1 = cy + hh;
}

static void KaleidoScope_TouchEquipSlotRect(s16 slot, f32* x0, f32* y0, f32* x1, f32* y1) {
    s16 px;
    s16 py;
    f32 cx;
    f32 cy;
    f32 half;

    KaleidoScope_GetEquipSlotCenter(slot, &px, &py);
    cx = 160.0f + px * TOUCH_PAGE_TO_SCREEN;
    cy = 120.0f - py * TOUCH_PAGE_TO_SCREEN;
    half = KaleidoScope_GetEquipSlotIconSize(slot) * 0.5f * TOUCH_PAGE_TO_SCREEN + 3.0f;
    *x0 = cx - half;
    *x1 = cx + half;
    *y0 = cy - half;
    *y1 = cy + half;
}

// Uniform slot frames for the Equipment tab, centred on the exact rects the
// touch hit-test uses (KaleidoScope_TouchEquipSlotRect), so every slot reads
// as one tidy grid around Link's oval instead of loose icons. Border only:
// the icons were already drawn by DrawPages and stay fully visible.
static void KaleidoScope_DrawEquipSlotFrames(PlayState* play) {
    // Intentionally empty: the octagonal slot frames are drawn before the
    // icons by KaleidoScope_DrawEquipFrames (z_kaleido_equipment.c). This
    // screen-space pass used to redraw every slot as a plain rectangle on
    // top of the icons, which squared off the octagons and covered the
    // icon edges. Touch hit-zones are unaffected (they never read this).
    (void)play;
}

static bool KaleidoScope_TouchQuestSlotRect(s16 slot, f32* x0, f32* y0, f32* x1, f32* y1) {
    s32 xq;
    s32 yq;
    s16 ring;
    f32 cx;
    f32 cy;
    f32 half;

    if (!KaleidoScope_GetQuestSlotCenterQ(slot, &xq, &yq, &ring)) {
        return false;
    }
    cx = xq / 4.0f;
    cy = yq / 4.0f;
    half = ring + 2.0f;
    *x0 = cx - half;
    *x1 = cx + half;
    *y0 = cy - half;
    *y1 = cy + half;
    return true;
}


// Gold-ring chips around the current page's slots, in the ReDemake touch-button language.
// Ring centers come from the same rect functions the touch hit-test uses, so what is drawn
// is exactly what is tapped.
// Classifies a screen-unit point; *index is the tab/chip/slot/button inside the hit kind
static s32 KaleidoScope_TouchHitTest(PlayState* play, f32 x, f32 y, s32* index) {
    PauseContext* pauseCtx = &play->pauseCtx;
    s32 i;
    s32 best;
    f32 bestDist;

    *index = -1;
    if (KaleidoScope_GlassEnabled()) {
        for (i = 0; i < GLASS_RAIL_COUNT; i++) {
            s32 x0, y0, x1, y1;

            KaleidoScope_GlassRailRect(i, &x0, &y0, &x1, &y1);
            if (x >= x0 && x < x1 && y >= y0 && y < y1) {
                *index = i;
                return TOUCH_HIT_GLASS_TAB;
            }
        }
        for (i = 0; i < 3; i++) {
            s32 x0, y0, x1, y1;

            KaleidoScope_GlassBarRect(i, &x0, &y0, &x1, &y1);
            if (x >= x0 && x < x1 && y >= y0 - 2 && y < y1 + 2) {
                *index = i;
                return TOUCH_HIT_GLASS_BAR;
            }
        }
    } else if (y >= 0.0f && y < TAB_BAR_H + 4) {
        // L/R boxes drawn at both ends of the bar (26..40 and 280..294) are
        // tappable too, with a few units of slack around the drawn box.
        if (x >= 18.0f && x < TAB_FIRST_X) {
            return TOUCH_HIT_TAB_PREV;
        }
        if (x >= TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH && x < TAB_FIRST_X + TAB_BAR_COUNT * TAB_WIDTH + 30) {
            return TOUCH_HIT_TAB_NEXT;
        }
        for (i = 0; i < TAB_BAR_COUNT; i++) {
            s32 x0 = TAB_FIRST_X + i * TAB_WIDTH;

            if (x >= x0 && x < x0 + TAB_WIDTH) {
                *index = i;
                return TOUCH_HIT_TAB;
            }
        }
    }

    switch (pauseCtx->pageIndex) {
        case PAUSE_ITEM:
            if (KaleidoScope_TouchChipItemValid(pauseCtx)) {
                for (i = 0; i < ItemAssign_TargetCount(); i++) {
                    s32 x0, y0, x1, y1;

                    if (KaleidoScope_TouchChipRect(i, &x0, &y0, &x1, &y1) && x >= x0 && x < x1 && y >= y0 - 3 && y < y1 + 3) {
                        *index = i;
                        return TOUCH_HIT_EQUIP_CHIP;
                    }
                }
            }
            best = -1;
            bestDist = 0.0f;
            for (i = 0; i < 24; i++) {
                f32 x0, y0, x1, y1, dx, dy, dist;

                // Empty slots are tappable too: the cursor moves there (detail
                // panel and equip chips stay hidden for ITEM_NONE).
                KaleidoScope_TouchItemSlotRect(i, &x0, &y0, &x1, &y1);
                if (x < x0 || x >= x1 || y < y0 || y >= y1) {
                    continue;
                }
                dx = x - (x0 + x1) * 0.5f;
                dy = y - (y0 + y1) * 0.5f;
                dist = dx * dx + dy * dy;
                if (best < 0 || dist < bestDist) {
                    best = i;
                    bestDist = dist;
                }
            }
            if (best >= 0) {
                *index = best;
                return TOUCH_HIT_ITEM_SLOT;
            }
            break;

        case PAUSE_EQUIP:
            best = -1;
            bestDist = 0.0f;
            for (i = 0; i < 16; i++) {
                f32 x0, y0, x1, y1, dx, dy, dist;

                KaleidoScope_TouchEquipSlotRect(i, &x0, &y0, &x1, &y1);
                if (x < x0 || x >= x1 || y < y0 || y >= y1) {
                    continue;
                }
                dx = x - (x0 + x1) * 0.5f;
                dy = y - (y0 + y1) * 0.5f;
                dist = dx * dx + dy * dy;
                if (best < 0 || dist < bestDist) {
                    best = i;
                    bestDist = dist;
                }
            }
            if (best >= 0) {
                *index = best;
                return TOUCH_HIT_EQUIP_SLOT;
            }
            break;

        case PAUSE_QUEST:
            best = -1;
            bestDist = 0.0f;
            for (i = 0; i < 25; i++) {
                f32 x0, y0, x1, y1, dx, dy, dist;

                if (!KaleidoScope_TouchQuestSlotRect(i, &x0, &y0, &x1, &y1)) {
                    continue;
                }
                if (x < x0 || x >= x1 || y < y0 || y >= y1) {
                    continue;
                }
                dx = x - (x0 + x1) * 0.5f;
                dy = y - (y0 + y1) * 0.5f;
                dist = dx * dx + dy * dy;
                if (best < 0 || dist < bestDist) {
                    best = i;
                    bestDist = dist;
                }
            }
            if (best >= 0) {
                *index = best;
                return TOUCH_HIT_QUEST_SLOT;
            }
            break;

        case PAUSE_MAP:
            for (i = 0; i < KaleidoScope_MapSidebarButtonCount(); i++) {
                s32 x0, y0, x1, y1;

                KaleidoScope_TouchSidebarBtnRect(i, &x0, &y0, &x1, &y1);
                if (x >= x0 - 4 && x < x1 + 4 && y >= y0 - 4 && y < y0 + MAP_SIDEBAR_BTN_STEP - 2) {
                    *index = i;
                    return TOUCH_HIT_SIDEBAR_BTN;
                }
            }
            if (!sPauseMapShowSystem && x >= MAP_SIDEBAR_X + MAP_SIDEBAR_W && y >= TAB_BAR_H) {
                return TOUCH_HIT_MAP_AREA;
            }
            break;

        default:
            break;
    }
    return TOUCH_HIT_NONE;
}

static void KaleidoScope_TouchHandleTap(PlayState* play, s32 hit, s32 index) {
    PauseContext* pauseCtx = &play->pauseCtx;
    bool changed;

    // The hit-test already bounds these, but never let a stale or mismatched index reach the
    // cursor state or the sidebar/chip tables below.
    if ((hit == TOUCH_HIT_TAB && (index < 0 || index >= TAB_BAR_COUNT)) ||
        (hit == TOUCH_HIT_ITEM_SLOT && (index < 0 || index >= 24)) ||
        (hit == TOUCH_HIT_EQUIP_CHIP && (index < 0 || index >= ItemAssign_TargetCount())) ||
        (hit == TOUCH_HIT_EQUIP_SLOT && (index < 0 || index >= 16)) ||
        (hit == TOUCH_HIT_QUEST_SLOT && (index < 0 || index >= 25)) ||
        (hit == TOUCH_HIT_SIDEBAR_BTN && (index < 0 || index >= KaleidoScope_MapSidebarButtonCount())) ||
        (hit == TOUCH_HIT_GLASS_TAB && (index < 0 || index >= GLASS_RAIL_COUNT)) ||
        (hit == TOUCH_HIT_GLASS_BAR && (index < 0 || index >= 3))) {
        return;
    }
    if (hit != TOUCH_HIT_TAB && hit != TOUCH_HIT_TAB_PREV && hit != TOUCH_HIT_TAB_NEXT && hit != TOUCH_HIT_GLASS_TAB &&
        hit != TOUCH_HIT_GLASS_BAR) {
        sTouchPendingPage = -1; // any other tap cancels a pending tab jump
        sGlassPendingSidebar = -1;
    }
    switch (hit) {
        case TOUCH_HIT_TAB:
            if (sTabBarLabels[index].page == PAUSE_MAP) {
                sPauseMapShowSystem = sTabBarLabels[index].systemView;
                if (!sPauseMapShowSystem) {
                    // Map view: leave sidebar focus to the map cursor.
                    if (pauseCtx->pageIndex == PAUSE_MAP) {
                        pauseCtx->cursorSpecialPos = 0;
                    }
                } else {
                    KaleidoScope_MapViewCloseList();
                    if (pauseCtx->pageIndex == PAUSE_MAP) {
                        pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT;
                    }
                }
            }
            sTouchPendingPage = (sTabBarLabels[index].page == pauseCtx->pageIndex) ? -1 : sTabBarLabels[index].page;
            break;

        case TOUCH_HIT_TAB_PREV:
        case TOUCH_HIT_TAB_NEXT: {
            // Five tab stops (Collection, Equipment, Items, Map, System);
            // Map <-> System is a view flip on the same page, the rest are
            // page-ring steps towards the target page.
            s32 stop = 0;
            s32 target;
            s32 i;

            for (i = 0; i < TAB_BAR_COUNT; i++) {
                if (KaleidoScope_TabIsActive(i, pauseCtx)) {
                    stop = i;
                    break;
                }
            }
            target = (stop + ((hit == TOUCH_HIT_TAB_NEXT) ? 1 : TAB_BAR_COUNT - 1)) % TAB_BAR_COUNT;
            if (sTabBarLabels[target].page == PAUSE_MAP) {
                sPauseMapShowSystem = sTabBarLabels[target].systemView;
                if (sPauseMapShowSystem) {
                    KaleidoScope_MapViewCloseList();
                }
            }
            if (sTabBarLabels[target].page == pauseCtx->pageIndex) {
                sTouchPendingPage = -1;
                pauseCtx->cursorSpecialPos =
                    (pauseCtx->pageIndex == PAUSE_MAP && sPauseMapShowSystem) ? PAUSE_CURSOR_PAGE_LEFT : 0;
            } else {
                sTouchPendingPage = sTabBarLabels[target].page;
            }
            break;
        }

        case TOUCH_HIT_GLASS_TAB:
            if (index == 4) { // Journal
                sTouchPendingPage = -1;
                QuestLog_OpenFromPause();
            } else {
                if (sTabBarLabels[index].page == PAUSE_MAP) {
                    sPauseMapShowSystem = false; // Glass rail entry is the Map
                }
                sTouchPendingPage = (sTabBarLabels[index].page == pauseCtx->pageIndex) ? -1 : sTabBarLabels[index].page;
            }
            break;

        case TOUCH_HIT_GLASS_BAR: {
            static const s16 sidebarForBar[3] = { MAP_SIDEBAR_SAVE, MAP_SIDEBAR_LOAD, MAP_SIDEBAR_SETTINGS };

            sGlassPendingSidebar = sidebarForBar[index];
            if (pauseCtx->pageIndex == PAUSE_MAP) {
                pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT;
                sMapSidebarIndex = sGlassPendingSidebar;
                sGlassPendingSidebar = -1;
                KaleidoScope_TouchInject(play, BTN_A);
            } else {
                sTouchPendingPage = PAUSE_MAP;
            }
            break;
        }

        case TOUCH_HIT_ITEM_SLOT:
            changed = (pauseCtx->cursorSpecialPos != 0) || (pauseCtx->cursorPoint[PAUSE_ITEM] != index);
            pauseCtx->cursorSpecialPos = 0;
            pauseCtx->cursorPoint[PAUSE_ITEM] = index;
            pauseCtx->cursorSlot[PAUSE_ITEM] = index;
            pauseCtx->cursorX[PAUSE_ITEM] = index % 6;
            pauseCtx->cursorY[PAUSE_ITEM] = index / 6;
            pauseCtx->cursorItem[PAUSE_ITEM] = gSaveContext.inventory.items[index];
            pauseCtx->nameDisplayTimer = 0;
            if (changed) {
                KaleidoScope_TouchCursorSfx();
            }
            break;

        case TOUCH_HIT_EQUIP_CHIP: {
            // Explicit logical target: no carrier-button injection, so a chip can
            // never be mistaken for carousel navigation or a dead slot.
            s32 target = ItemAssign_TargetAt(index);
            u16 item = pauseCtx->cursorItem[PAUSE_ITEM];
            s16 slot = pauseCtx->cursorSlot[PAUSE_ITEM];

            if (target >= 0 && ItemAssign_Validate(slot, item) &&
                GameInteractor_Should(VB_EQUIP_ITEM_TO_C_BUTTON, true, play, slot, item)) {
                KaleidoScope_SetupItemEquipToTarget(play, target, item, slot, 0, 0);
            } else {
                Audio_PlaySfxGeneral(NA_SE_SY_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            }
            break;
        }

        case TOUCH_HIT_EQUIP_SLOT:
            if (pauseCtx->cursorSpecialPos == 0 && pauseCtx->cursorPoint[PAUSE_EQUIP] == index) {
                KaleidoScope_TouchInject(play, BTN_A);
            } else {
                pauseCtx->cursorSpecialPos = 0;
                pauseCtx->cursorPoint[PAUSE_EQUIP] = index;
                pauseCtx->cursorSlot[PAUSE_EQUIP] = index;
                pauseCtx->cursorX[PAUSE_EQUIP] = index & 3;
                pauseCtx->cursorY[PAUSE_EQUIP] = index >> 2;
                pauseCtx->nameDisplayTimer = 0;
                KaleidoScope_TouchCursorSfx();
            }
            break;

        case TOUCH_HIT_QUEST_SLOT:
            changed = (pauseCtx->cursorSpecialPos != 0) || (pauseCtx->cursorPoint[PAUSE_QUEST] != index);
            pauseCtx->cursorSpecialPos = 0;
            pauseCtx->cursorPoint[PAUSE_QUEST] = index;
            pauseCtx->cursorSlot[PAUSE_QUEST] = index;
            pauseCtx->cursorItem[PAUSE_QUEST] = KaleidoScope_GetQuestSlotCursorItem(index);
            pauseCtx->nameDisplayTimer = 0;
            if (changed) {
                KaleidoScope_TouchCursorSfx();
            }
            break;

        case TOUCH_HIT_SIDEBAR_BTN: // focus + A: the sidebar handler in the draw path runs it
            pauseCtx->cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT;
            sMapSidebarIndex = index;
            KaleidoScope_TouchInject(play, BTN_A);
            break;

        case TOUCH_HIT_MAP_AREA: // back to the map cursor, without touching its position
            if (pauseCtx->cursorSpecialPos == PAUSE_CURSOR_PAGE_LEFT) {
                pauseCtx->cursorSpecialPos = 0;
                KaleidoScope_TouchCursorSfx();
            }
            break;

        default:
            break;
    }
    LUSLOG_INFO("Pause touch tap: hit=%d index=%d page=%d state=%d unk1E4=%d cursorSpecial=%d pending=%d "
                "cursorSlot=%d cursorPoint=%d sidebarView=%d sidebarIndex=%d",
                (int)hit, (int)index, (int)pauseCtx->pageIndex, (int)pauseCtx->state, (int)pauseCtx->unk_1E4,
                (int)pauseCtx->cursorSpecialPos, (int)sTouchPendingPage,
                (int)pauseCtx->cursorSlot[pauseCtx->pageIndex < 4 ? pauseCtx->pageIndex : PAUSE_MAP],
                (int)pauseCtx->cursorPoint[pauseCtx->pageIndex < 4 ? pauseCtx->pageIndex : PAUSE_MAP],
                (int)sMapSidebarView, (int)sMapSidebarIndex);
}

static void KaleidoScope_TouchOutline(PlayState* play, s32 x0, s32 y0, s32 x1, s32 y1, u8 alpha) {
    KaleidoScope_TabBarFill(play, x0, y0, x1, y0 + 1, 255, 64, 255, alpha);
    KaleidoScope_TabBarFill(play, x0, y1 - 1, x1, y1, 255, 64, 255, alpha);
    KaleidoScope_TabBarFill(play, x0, y0, x0 + 1, y1, 255, 64, 255, alpha);
    KaleidoScope_TabBarFill(play, x1 - 1, y0, x1, y1, 255, 64, 255, alpha);
}

// Debug outlines of every hit-zone (gDeveloperTools.TouchHitboxes)
static void KaleidoScope_DrawTouchHitboxes(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 170) ? 170 : (u8)pauseCtx->alpha;
    s32 i;

    if (!TouchMenu_Enabled() || CVarGetInteger(CVAR_DEVELOPER_TOOLS("TouchHitboxes"), 0) == 0) {
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);

    KaleidoScope_SetupFillState(play);
    for (i = 0; i < TAB_BAR_COUNT; i++) {
        s32 x0 = TAB_FIRST_X + i * TAB_WIDTH;

        KaleidoScope_TouchOutline(play, x0, 0, x0 + TAB_WIDTH, TAB_BAR_H, alpha);
    }
    switch (pauseCtx->pageIndex) {
        case PAUSE_ITEM:
            for (i = 0; i < 24; i++) {
                f32 x0, y0, x1, y1;

                // Empty slots are tappable too: the cursor moves there (detail
                // panel and equip chips stay hidden for ITEM_NONE).
                KaleidoScope_TouchItemSlotRect(i, &x0, &y0, &x1, &y1);
                KaleidoScope_TouchOutline(play, (s32)x0, (s32)y0, (s32)x1, (s32)y1, alpha);
            }
            if (KaleidoScope_TouchChipItemValid(pauseCtx)) {
                for (i = 0; i < ItemAssign_TargetCount(); i++) {
                    s32 x0, y0, x1, y1;

                    if (KaleidoScope_TouchChipRect(i, &x0, &y0, &x1, &y1)) {
                        KaleidoScope_TouchOutline(play, x0, y0, x1, y1, alpha);
                    }
                }
            }
            break;

        case PAUSE_EQUIP:
            for (i = 0; i < 16; i++) {
                f32 x0, y0, x1, y1;

                KaleidoScope_TouchEquipSlotRect(i, &x0, &y0, &x1, &y1);
                KaleidoScope_TouchOutline(play, (s32)x0, (s32)y0, (s32)x1, (s32)y1, alpha);
            }
            break;

        case PAUSE_QUEST:
            for (i = 0; i < 25; i++) {
                f32 x0, y0, x1, y1;

                if (KaleidoScope_TouchQuestSlotRect(i, &x0, &y0, &x1, &y1)) {
                    KaleidoScope_TouchOutline(play, (s32)x0, (s32)y0, (s32)x1, (s32)y1, alpha);
                }
            }
            break;

        case PAUSE_MAP:
            for (i = 0; i < KaleidoScope_MapSidebarButtonCount(); i++) {
                s32 x0, y0, x1, y1;

                KaleidoScope_TouchSidebarBtnRect(i, &x0, &y0, &x1, &y1);
                KaleidoScope_TouchOutline(play, x0, y0, x1, y1, alpha);
            }
            break;

        default:
            break;
    }
    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(play->state.gfxCtx);
}


// Tabbed save panel: Better Save Menu may stay enabled, but under the
// Tabbed/Glass pause its blue textbox is replaced by this tappable panel
// (Yes/No/Continue, Back always exits). Glass has its own panel in
// z_kaleido_glass.c; this one serves the Tabbed style.
static s32 sTabbedSaveIndex = 0;
static s32 sTabbedSaveDownIndex = -1; // choice the current finger went down on, -1 = none in this prompt
static s32 sTabbedSavePendingIndex = -1; // tapped choice waiting for the prompt to accept A, -1 = none
static s32 sTabbedSaveAge = 0;           // frames since the prompt opened (state 7)
static s32 sTabbedSavePendingAge = 0;    // frames the pending choice has waited
static s32 sTabbedSavePendingPhase = 0;  // unk_1EC when the pending choice was queued

bool KaleidoScope_TabbedSavePanelActive(PlayState* play) {
    return CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 && !KaleidoScope_GlassEnabled() &&
           play->pauseCtx.state == 7;
}

static s32 KaleidoScope_SaveChoiceCount(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    bool betterSave = CVarGetInteger(CVAR_ENHANCEMENT("BetterSaveMenu"), 1) != 0;

    if (pauseCtx->unk_1EC == 4 && !betterSave) {
        return 1;
    }
    if (pauseCtx->unk_1EC == 4) {
        s16 scene = gSaveContext.savedSceneNum;
        bool dungeon = scene == SCENE_DEKU_TREE || scene == SCENE_DEKU_TREE_BOSS || scene == SCENE_DODONGOS_CAVERN ||
                       scene == SCENE_DODONGOS_CAVERN_BOSS || scene == SCENE_JABU_JABU ||
                       scene == SCENE_JABU_JABU_BOSS || scene == SCENE_FOREST_TEMPLE ||
                       scene == SCENE_FOREST_TEMPLE_BOSS || scene == SCENE_FIRE_TEMPLE ||
                       scene == SCENE_FIRE_TEMPLE_BOSS || scene == SCENE_WATER_TEMPLE ||
                       scene == SCENE_WATER_TEMPLE_BOSS || scene == SCENE_SPIRIT_TEMPLE ||
                       scene == SCENE_SPIRIT_TEMPLE_BOSS || scene == SCENE_SHADOW_TEMPLE ||
                       scene == SCENE_SHADOW_TEMPLE_BOSS || scene == SCENE_BOTTOM_OF_THE_WELL ||
                       scene == SCENE_GERUDO_TRAINING_GROUND || scene == SCENE_ICE_CAVERN ||
                       scene == SCENE_INSIDE_GANONS_CASTLE || scene == SCENE_GANONS_TOWER ||
                       scene == SCENE_GANONS_TOWER_COLLAPSE_EXTERIOR || scene == SCENE_GANONS_TOWER_COLLAPSE_INTERIOR ||
                       scene == SCENE_GANONDORF_BOSS || scene == SCENE_GANON_BOSS ||
                       scene == SCENE_INSIDE_GANONS_CASTLE_COLLAPSE;
        return (dungeon || CVarGetInteger(CVAR_ENHANCEMENT("RememberSaveLocation"), 0) != 0) ? 3 : 2;
    }
    return 2;
}

static void KaleidoScope_SavePanelSync(PlayState* play) {
    s32 count = KaleidoScope_SaveChoiceCount(play);

    if (sTabbedSaveIndex < 0) {
        sTabbedSaveIndex = 0;
    } else if (sTabbedSaveIndex >= count) {
        sTabbedSaveIndex = count - 1;
    }
    play->msgCtx.choiceIndex = (u8)sTabbedSaveIndex;
    play->pauseCtx.promptChoice = (s16)sTabbedSaveIndex;
}

static void KaleidoScope_SavePanelRect(s32 index, s32* x0, s32* y0, s32* x1, s32* y1) {
    s32 left = OTRGetRectDimensionFromLeftEdge(0);
    s32 right = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 cx = (left + right) / 2;

    *x0 = cx - 76;
    *x1 = cx + 76;
    *y0 = 90 + index * 30;
    *y1 = *y0 + 26;
}

static void KaleidoScope_DrawTabbedSavePanel(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    u8 alpha = (pauseCtx->alpha > 255) ? 255 : (u8)pauseCtx->alpha;
    s32 left = OTRGetRectDimensionFromLeftEdge(0);
    s32 right = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    s32 cx = (left + right) / 2;
    s32 count = KaleidoScope_SaveChoiceCount(play);
    bool indonesian = gSaveContext.language == LANGUAGE_INDONESIAN_SETTING;
    const char* title;
    s32 i;

    KaleidoScope_SavePanelSync(play);
    KaleidoScope_SetupFillState(play);
    // Dim backdrop, then a black-brown panel with a thin gold frame, in
    // the same language as the detail/Control panels.
    KaleidoScope_TabBarFill(play, left, 0, right, SCREEN_HEIGHT, 10, 8, 6, (u8)(alpha * 200 / 255));
    {
        s32 band;

        for (band = 0; band < 6; band++) {
            KaleidoScope_TabBarFill(play, cx - 92, 50 + 152 * band / 6, cx + 92, 50 + 152 * (band + 1) / 6,
                                    (u8)(30 - band * 2), (u8)(22 - band * 2), (u8)(15 - band), alpha);
        }
    }
    KaleidoScope_TabBarFill(play, cx - 92, 50, cx + 92, 51, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, cx - 92, 201, cx + 92, 202, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, cx - 92, 50, cx - 91, 202, 140, 108, 62, alpha);
    KaleidoScope_TabBarFill(play, cx + 91, 50, cx + 92, 202, 140, 108, 62, alpha);
    KaleidoScope_DrawDiamond(play, cx, 50, 3, 190, 150, 84, alpha);
    title = (pauseCtx->unk_1EC == 4)
                ? (count == 1 ? (indonesian ? "Tersimpan!" : "Saved!") : (indonesian ? "Lanjutkan?" : "Continue?"))
                : (indonesian ? "Simpan permainan?" : "Would you like to save?");
    KaleidoScope_FontDrawCentered(play, title, cx * 4, 62, 100, 255, 244, 214, alpha);
    for (i = 0; i < count; i++) {
        s32 x0, y0, x1, y1;
        bool focused = (i == sTabbedSaveIndex);
        const char* label;

        if (pauseCtx->unk_1EC == 4) {
            label = (count == 1)   ? (indonesian ? "Lanjutkan" : "Continue")
                    : (count == 3) ? (i == 0 ? (indonesian ? "Lanjutkan" : "Continue")
                                      : i == 1 ? (indonesian ? "Ulangi" : "Restart")
                                               : (indonesian ? "Kembali ke Awal" : "Return to Spawn"))
                                   : (i == 0 ? (indonesian ? "Lanjutkan" : "Continue")
                                             : (indonesian ? "Kembali ke Awal" : "Return to Spawn"));
        } else {
            label = (i == 0) ? (indonesian ? "Ya" : "Yes") : (indonesian ? "Tidak" : "No");
        }
        KaleidoScope_SavePanelRect(i, &x0, &y0, &x1, &y1);
        KaleidoScope_SetupFillState(play);
        // Dark slot-like button like the sidebar; focused is bright gold
        // with the white selection frame, so the tappable target is clear.
        KaleidoScope_TabBarFill(play, x0, y0, x1, y1, focused ? 204 : 56, focused ? 152 : 41,
                                focused ? 44 : 27, alpha);
        KaleidoScope_TabBarFill(play, x0, y0, x1, y0 + 1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x0, y1 - 1, x1, y1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x0, y0, x0 + 1, y1, 140, 108, 62, alpha);
        KaleidoScope_TabBarFill(play, x1 - 1, y0, x1, y1, 140, 108, 62, alpha);
        if (focused) {
            KaleidoScope_TabBarFill(play, x0 - 2, y0 - 2, x1 + 2, y0, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x0 - 2, y1, x1 + 2, y1 + 2, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x0 - 2, y0, x0, y1, 255, 252, 240, alpha);
            KaleidoScope_TabBarFill(play, x1, y0, x1 + 2, y1, 255, 252, 240, alpha);
        }
        KaleidoScope_FontDrawCentered(play, label, cx * 4, y0 + 8, 88, focused ? 48 : 236,
                                      focused ? 32 : 226, focused ? 16 : 196, alpha);
    }
}

// Called at the top of KaleidoScope_Update so injected presses are seen by the update and draw paths
static void KaleidoScope_TouchUpdate(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (KaleidoScope_GlassEnabled()) {
        KaleidoScope_GlassTouchUpdate(play);
        return;
    }
    bool tabbed = CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0;
    s32 action;

    if (!TouchMenu_Enabled()) {
        sTouchGestureActive = false;
        sTouchPendingPage = -1;
        sTouchDeferredAction = 0;
        return;
    }
    if ((QuestLog_IsOpen() || (TouchHud_GetState() & 1) != 0) && !(tabbed && pauseCtx->state == 7)) {
        // The journal / SoH menu owns touch input while open; leave its pointer queue alone.
        // The save prompt is modal and drawn on top, so it is exempt: with the
        // journal overlay still flagged open, this early return used to starve
        // the prompt of every tap and Back/OK action (dead Yes/No).
        sTouchGestureActive = false;
        sTouchPendingPage = -1;
        sTouchDeferredAction = 0;
        return;
    }

    if (tabbed && pauseCtx->state == 7) {
        // Tappable save panel (Better Save Menu textbox is suppressed here).
        s32 leftEdge = OTRGetRectDimensionFromLeftEdge(0);
        s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
        float nx, ny;
        int phase, pointerId;
        Input* input = &play->state.input[0];

        if (sSavePanelResetPending) {
            sSavePanelResetPending = false;
            sTabbedSaveIndex = 0;
            sTabbedSaveDownIndex = -1;
            sTabbedSavePendingIndex = -1;
            sTabbedSaveAge = 0;
            sTabbedSavePendingAge = 0;
        }
        sTabbedSaveAge++;
        KaleidoScope_SavePanelSync(play);
        if (CHECK_BTN_ALL(input->press.button, BTN_DUP)) {
            sTabbedSaveIndex =
                (sTabbedSaveIndex + KaleidoScope_SaveChoiceCount(play) - 1) % KaleidoScope_SaveChoiceCount(play);
        } else if (CHECK_BTN_ALL(input->press.button, BTN_DDOWN)) {
            sTabbedSaveIndex = (sTabbedSaveIndex + 1) % KaleidoScope_SaveChoiceCount(play);
        }
        KaleidoScope_SavePanelSync(play);
        while (TouchMenu_PollPointer(&nx, &ny, &phase, &pointerId)) {
            // A choice only fires when the finger went down AND up on the same
            // rect inside this prompt. An UP alone (finger pressed on the Map
            // sidebar Save button or a Back/OK pill, prompt opened under it)
            // must never confirm "Yes" by landing on its rect.
            if (phase == TOUCH_PHASE_DOWN || phase == TOUCH_PHASE_UP) {
                f32 x = leftEdge + nx * (rightEdge - leftEdge);
                f32 y = ny * SCREEN_HEIGHT;
                s32 i;
                s32 hitIndex = -1;

                for (i = 0; i < KaleidoScope_SaveChoiceCount(play); i++) {
                    s32 x0, y0, x1, y1;
                    KaleidoScope_SavePanelRect(i, &x0, &y0, &x1, &y1);
                    if (x >= x0 && x < x1 && y >= y0 && y < y1) {
                        hitIndex = i;
                        break;
                    }
                }
                if (phase == TOUCH_PHASE_DOWN) {
                    sTabbedSaveDownIndex = hitIndex;
                } else {
                    if (hitIndex >= 0 && (hitIndex == sTabbedSaveDownIndex ||
                                          (sTabbedSaveDownIndex < 0 && sTabbedSaveAge > 20))) {
                        // The age guard keeps the UP of the tap that opened
                        // the prompt (sidebar Save / Back pill) from ever
                        // confirming a choice; a later UP whose DOWN was lost
                        // to chrome-state lag or a queue clear still counts.
                        // Queue, do not inject yet: during the opening
                        // animation (unk_1EC == 0) or while the Better Save
                        // textbox is still typing, an A press is swallowed
                        // and the tap looks dead. It fires below as soon as
                        // the prompt actually accepts a choice.
                        sTabbedSaveIndex = hitIndex;
                        sTabbedSavePendingIndex = hitIndex;
                        sTabbedSavePendingAge = 0;
                        sTabbedSavePendingPhase = pauseCtx->unk_1EC;
                        KaleidoScope_SavePanelSync(play);
                    }
                    sTabbedSaveDownIndex = -1;
                }
            } else if (phase == TOUCH_PHASE_CANCEL) {
                sTabbedSaveDownIndex = -1;
            }
        }
        if (sTabbedSavePendingIndex >= 0) {
            // Fire as soon as the prompt can accept a choice. The old gate
            // also required the Better Save textbox to be in TEXT_STATE_CHOICE
            // with no fallback: if that textbox never started (prompt opened
            // straight from the sidebar), the pending tap waited forever and
            // Yes/No looked dead. Now: fire immediately when the vanilla
            // prompt is ready (unk_1EC 1/4) and either Better Save is off or
            // its textbox is at the choice; otherwise fire anyway after a
            // short wait, and re-inject every 30 frames while the prompt is
            // still unaccepted (unk_1EC 0/1). Accepting moves unk_1EC to
            // 2/4/5, so a retry can never double-save.
            if (sTabbedSavePendingPhase <= 1 && pauseCtx->unk_1EC >= 2) {
                // Queued for the Yes/No phase and already accepted: never let
                // it auto-fire on the Continue prompt that follows a save.
                sTabbedSavePendingIndex = -1;
                sTabbedSavePendingAge = 0;
            } else {
            bool textboxReady = CVarGetInteger(CVAR_ENHANCEMENT("BetterSaveMenu"), 1) == 0 ||
                                Message_GetState(&play->msgCtx) == TEXT_STATE_CHOICE;
            bool promptReady = pauseCtx->unk_1EC == 1 || pauseCtx->unk_1EC == 4;

            sTabbedSavePendingAge++;
            if ((promptReady && textboxReady) || sTabbedSavePendingAge == 45 ||
                (sTabbedSavePendingAge > 45 && (sTabbedSavePendingAge % 30) == 0 && pauseCtx->unk_1EC <= 1)) {
                sTabbedSaveIndex = sTabbedSavePendingIndex;
                if (promptReady && textboxReady) {
                    sTabbedSavePendingIndex = -1;
                    sTabbedSavePendingAge = 0;
                }
                KaleidoScope_SavePanelSync(play);
                KaleidoScope_TouchInject(play, BTN_A);
                if (pauseCtx->unk_1EC <= 1 && sTabbedSaveIndex == 0) {
                    sTabbedSaveIndex = 0; // Continue prompt starts on Continue
                }
            }
            if (sTabbedSavePendingPhase <= 1 && pauseCtx->unk_1EC >= 2) {
                sTabbedSavePendingIndex = -1; // accepted (or closing): stop retrying
                sTabbedSavePendingAge = 0;
            }
            }
        }
    } else if (tabbed && pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0) {
        s32 leftEdge = OTRGetRectDimensionFromLeftEdge(0);
        s32 rightEdge = OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
        float nx;
        float ny;
        int phase;
        int pointerId;

        while (TouchMenu_PollPointer(&nx, &ny, &phase, &pointerId)) {
            f32 x;
            f32 y;

            if (pauseCtx->unk_1E4 != 0) { // a swipe just started a page switch; drop the rest of the queue
                TouchMenu_ClearPointers();
                sTouchGestureActive = false;
                break;
            }
            if (nx < 0.0f) {
                nx = 0.0f;
            } else if (nx > 1.0f) {
                nx = 1.0f;
            }
            if (ny < 0.0f) {
                ny = 0.0f;
            } else if (ny > 1.0f) {
                ny = 1.0f;
            }
            x = leftEdge + nx * (rightEdge - leftEdge);
            y = ny * SCREEN_HEIGHT;

            // MapView owns tap/drag/pinch on the map area and its buttons,
            // but only on the Map view; on the System view the right side
            // is the Control List panel and taps there fall through to the
            // gesture below (tab swipe still works, no map markers).
            if (pauseCtx->pageIndex == PAUSE_MAP && !sPauseMapShowSystem) {
                s32 mapResult = KaleidoScope_MapViewPointer(play, 0, x, y, phase, pointerId);

                if (mapResult == 2 || mapResult == 3) {
                    sTouchPendingPage = (pauseCtx->pageIndex + ((mapResult == 2) ? 1 : 3)) % 4;
                    KaleidoScope_SwitchPage(pauseCtx, (mapResult == 2) ? 2 : 0);
                    continue;
                }
                if (mapResult != 0) {
                    continue;
                }
            }

            if (phase == TOUCH_PHASE_DOWN) {
                if (!sTouchGestureActive) { // first pointer owns the gesture
                    sTouchGestureActive = true;
                    sTouchGestureId = pointerId;
                    sTouchDownX = x;
                    sTouchDownY = y;
                    sTouchMaxDevX = 0.0f;
                    sTouchMaxDevY = 0.0f;
                }
            } else if (sTouchGestureActive && pointerId == sTouchGestureId) {
                f32 devX = fabsf(x - sTouchDownX);
                f32 devY = fabsf(y - sTouchDownY);

                if (devX > sTouchMaxDevX) {
                    sTouchMaxDevX = devX;
                }
                if (devY > sTouchMaxDevY) {
                    sTouchMaxDevY = devY;
                }
                if (phase == TOUCH_PHASE_UP) {
                    f32 dx = x - sTouchDownX;
                    f32 dy = y - sTouchDownY;

                    sTouchGestureActive = false;
                    if (fabsf(dx) >= TOUCH_SWIPE_MIN_DX && fabsf(dx) >= 2.0f * fabsf(dy)) {
                        // swipe left = next tab; pending marks the destination so arrival can focus the grid
                        sTouchPendingPage = (pauseCtx->pageIndex + ((dx < 0.0f) ? 1 : 3)) % 4;
                        KaleidoScope_SwitchPage(pauseCtx, (dx < 0.0f) ? 2 : 0);
                    } else if (sTouchMaxDevX <= TOUCH_TAP_SLOP && sTouchMaxDevY <= TOUCH_TAP_SLOP) {
                        s32 downIndex;
                        s32 upIndex;
                        s32 downHit = KaleidoScope_TouchHitTest(play, sTouchDownX, sTouchDownY, &downIndex);
                        s32 upHit = KaleidoScope_TouchHitTest(play, x, y, &upIndex);

                        if (downHit == upHit && downIndex == upIndex) { // down and up in the same zone
                            KaleidoScope_TouchHandleTap(play, downHit, downIndex);
                        }
                    }
                } else if (phase == TOUCH_PHASE_CANCEL) {
                    sTouchGestureActive = false;
                }
            }
        }
    } else if (tabbed && pauseCtx->state == 6 && pauseCtx->unk_1E4 == 1) {
        // Page switch in flight (one frame in tabbed mode): keep the pointer
        // queue so a tap made during the transition is handled on arrival
        // instead of being dropped. Back/OK are already held the same way.
        sTouchGestureActive = false;
    } else { // taps must not leak through opening/equip animations or the save prompt
        TouchMenu_ClearPointers();
        sTouchGestureActive = false;
        sTabbedSaveDownIndex = -1;
        if (pauseCtx->state != 6) {
            sTouchPendingPage = -1;
        }
    }

    if (pauseCtx->state == 6 || pauseCtx->state == 7) {
        // While a tapped tab is still being stepped to, the intermediate page (Map) must not consume
        // Back/OK: its left special point is the page arrow, not sidebar focus. Hold the first action
        // until arrival instead of cancelling the jump and injecting into the wrong page.
        if (sTouchPendingPage >= 0) {
            while ((action = TouchMenu_PollAction()) != 0) {
                if (sTouchDeferredAction == 0) {
                    sTouchDeferredAction = action;
                }
            }
        }
        // Back/OK only act on an idle page (unk_1E4 == 0), the ocarina staff
        // (8, where Back/Start is the documented exit) or the save prompt.
        // During a page switch (1) or equip animation (3) an injected
        // BTN_START/BTN_A would close the menu or cancel the animation from
        // under the transition, so stale actions are discarded instead of
        // being replayed when the page settles. A deferred action held for a
        // pending tab jump is exempt: it is only released on arrival, when
        // unk_1E4 is already 0 again.
        if (sTouchPendingPage < 0 && sTouchDeferredAction == 0 && pauseCtx->state == 6 &&
            pauseCtx->unk_1E4 != 0 && pauseCtx->unk_1E4 != 8) {
            while (TouchMenu_PollAction() != 0) {
                // discard stale actions during page/equip transitions
            }
        }
        while (sTouchPendingPage < 0 &&
               (pauseCtx->state == 7 || pauseCtx->unk_1E4 == 0 || pauseCtx->unk_1E4 == 8 ||
                sTouchDeferredAction != 0) &&
               ((action = (sTouchDeferredAction != 0) ? sTouchDeferredAction : TouchMenu_PollAction()) != 0)) {
            sTouchDeferredAction = 0;
            if (action == TOUCH_MENU_ACTION_BACK) {
                if (pauseCtx->state == 7) {
                    // Back always exits the prompt: No, or Continue after
                    // saving. Queued like a tap so it also works when
                    // pressed during the opening animation.
                    sTabbedSaveIndex = (pauseCtx->unk_1EC == 4) ? 0 : 1;
                    sTabbedSavePendingIndex = sTabbedSaveIndex;
                    sTabbedSavePendingAge = 0;
                    sTabbedSavePendingPhase = pauseCtx->unk_1EC;
                    KaleidoScope_SavePanelSync(play);
                } else if (KaleidoScope_MapViewListOpen()) {
                    KaleidoScope_MapViewCloseList(); // Back closes the area list first
                } else if (!KaleidoScope_MapSidebarHandleBack(play)) {
                    KaleidoScope_TouchInject(play, BTN_START); // close like Start
                }
            } else if (action == TOUCH_MENU_ACTION_OK) {
                if (pauseCtx->state == 7) {
                    sTabbedSavePendingIndex = sTabbedSaveIndex;
                    sTabbedSavePendingAge = 0;
                    sTabbedSavePendingPhase = pauseCtx->unk_1EC;
                } else {
                    KaleidoScope_TouchInject(play, BTN_A);
                }
            }
        }
    } else {
        sTouchDeferredAction = 0;
        while (TouchMenu_PollAction() != 0) {
            // discard stale actions outside the interactive states
        }
    }

    // One ring step per frame towards a tapped tab (shortest direction)
    if (tabbed && pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0 && sTouchPendingPage >= 0) {
        if (sTouchPendingPage == pauseCtx->pageIndex) {
            // Arrived: SwitchPage leaves the cursor on a page arrow, so focus the grid (sidebar on Map)
            LUSLOG_INFO("Pause touch arrival: page=%d state=%d cursorSpecial=%d cursorSlot=%d cursorPoint=%d "
                        "sidebarView=%d sidebarIndex=%d",
                        (int)pauseCtx->pageIndex, (int)pauseCtx->state, (int)pauseCtx->cursorSpecialPos,
                        (int)pauseCtx->cursorSlot[pauseCtx->pageIndex < 4 ? pauseCtx->pageIndex : PAUSE_MAP],
                        (int)pauseCtx->cursorPoint[pauseCtx->pageIndex < 4 ? pauseCtx->pageIndex : PAUSE_MAP],
                        (int)sMapSidebarView, (int)sMapSidebarIndex);
            sTouchPendingPage = -1;
            pauseCtx->cursorSpecialPos =
                (pauseCtx->pageIndex == PAUSE_MAP && sPauseMapShowSystem) ? PAUSE_CURSOR_PAGE_LEFT : 0;
            if (pauseCtx->pageIndex == PAUSE_MAP && sGlassPendingSidebar >= 0) {
                sMapSidebarIndex = sGlassPendingSidebar;
                sGlassPendingSidebar = -1;
                KaleidoScope_TouchInject(play, BTN_A);
            }
            if (pauseCtx->pageIndex == PAUSE_ITEM && pauseCtx->cursorPoint[PAUSE_ITEM] >= 0 &&
                pauseCtx->cursorPoint[PAUSE_ITEM] < 24) {
                pauseCtx->cursorItem[PAUSE_ITEM] = gSaveContext.inventory.items[pauseCtx->cursorPoint[PAUSE_ITEM]];
            } else if (pauseCtx->pageIndex == PAUSE_QUEST) {
                pauseCtx->cursorItem[PAUSE_QUEST] =
                    KaleidoScope_GetQuestSlotCursorItem(pauseCtx->cursorSlot[PAUSE_QUEST]);
            }
        } else {
            s32 diff = (sTouchPendingPage - pauseCtx->pageIndex + 4) % 4;

            KaleidoScope_SwitchPage(pauseCtx, (diff == 3) ? 0 : 2);
        }
    }
}

// Targeted diagnostics for the intermittent first-open pause crash. The display list is built before the
// renderer executes it, so these queue-time markers cannot by themselves prove which command crashed; they
// pin down the exact state, language setting, segment bases, name paths, and raw label/font texture
// addresses that were queued immediately before the tab bar, sidebar, and Map page draws.
static void KaleidoScope_LogPauseDiag(PlayState* play, const char* phase) {
    PauseContext* pauseCtx = &play->pauseCtx;
    void** mapTexs = (void**)sMapTexs[KaleidoScope_SafeLanguage()];

    LUSLOG_INFO(
        "Pause diag %s: frame=%u state=%d page=%d scene=%d worldMapArea=%d lang=%d langSetting=%d indonesian=%d "
        "cursorSlot=%d cursorSpecial=%d namedItem=%d alpha=%d unk1E4=%d mode=%d pending=%d sidebarView=%d "
        "sidebarIndex=%d colorSet=%d glass=%d",
        phase, play->state.frames, (int)pauseCtx->state, (int)pauseCtx->pageIndex, (int)play->sceneNum,
        (int)gSaveContext.worldMapArea, (int)gSaveContext.language,
        CVarGetInteger(CVAR_SETTING("Languages"), LANGUAGE_ENG), (int)gIndonesianText,
        (int)pauseCtx->cursorSlot[pauseCtx->pageIndex < 4 ? pauseCtx->pageIndex : PAUSE_MAP],
        (int)pauseCtx->cursorSpecialPos, (int)pauseCtx->namedItem, (int)pauseCtx->alpha, (int)pauseCtx->unk_1E4,
        (int)pauseCtx->mode, (int)sTouchPendingPage, (int)sMapSidebarView, (int)sMapSidebarIndex,
        (int)pauseCtx->cursorColorSet, (int)KaleidoScope_GlassEnabled());
    LUSLOG_INFO(
        "Pause diag %s ptrs: nameSeg=%p name0=%.48s name400=%.48s playerSeg=%p iconSeg=%p icon24Seg=%p "
        "mapSeg=%p mapPageVtx=%p cursorVtx=%p itemVtx=%p equipVtx=%p questVtx=%p infoPanelVtx=%p saveVtx=%p "
        "mapTex0=%p tabMap=%p sidebarSave=%p sidebarSettings=%p font=%p fontReady=%d",
        phase, pauseCtx->nameSegment,
        KaleidoScope_NameTextureReady(pauseCtx->nameSegment) ? (const char*)pauseCtx->nameSegment : "(empty/invalid)",
        (pauseCtx->nameSegment != NULL && KaleidoScope_NameTextureReady(pauseCtx->nameSegment + 0x400))
            ? (const char*)(pauseCtx->nameSegment + 0x400)
            : "(empty/invalid)",
        pauseCtx->playerSegment, pauseCtx->iconItemSegment, pauseCtx->iconItem24Segment,
        play->interfaceCtx.mapSegment, pauseCtx->mapPageVtx, pauseCtx->cursorVtx, pauseCtx->itemVtx,
        pauseCtx->equipVtx, pauseCtx->questVtx, pauseCtx->infoPanelVtx, pauseCtx->saveVtx,
        (mapTexs != NULL) ? mapTexs[0] : NULL, sTabTexMap, sSidebarTexSave, sSidebarTexSettings, sTabFontTex,
        (int)sTabFontReady);
}

void KaleidoScope_Draw(PlayState* play) {
    Input* input = &play->state.input[0];
    PauseContext* pauseCtx = &play->pauseCtx;
    InterfaceContext* interfaceCtx = &play->interfaceCtx;

    OPEN_DISPS(play->state.gfxCtx);

    {
        static u16 sDiagLastState = 0xFFFF;
        static u16 sDiagLastPage = 0xFFFF;
        static u32 sDiagLastFrame = 0;
        if ((pauseCtx->state != sDiagLastState) || (pauseCtx->pageIndex != sDiagLastPage) ||
            ((u32)(play->state.frames - sDiagLastFrame) >= 180)) {
            sDiagLastState = pauseCtx->state;
            sDiagLastPage = pauseCtx->pageIndex;
            sDiagLastFrame = play->state.frames;
            KaleidoScope_LogPauseDiag(play, "draw");
        }
    }

    pauseCtx->stickRelX = input->rel.stick_x;
    pauseCtx->stickRelY = input->rel.stick_y;

    // With the tabbed menu, during opening draws the final camera and page directly (without showing the cube rotating).
    // The real values are restored at the end of the function, so the Update logic stays the same.
    bool tabbedOpening = CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0 &&
                         (pauseCtx->state == 4 || pauseCtx->state == 5);
    f32 savedEyeX = pauseCtx->eye.x;
    f32 savedEyeZ = pauseCtx->eye.z;
    u16 savedPageIndex = pauseCtx->pageIndex;

    if (tabbedOpening) {
        f32 finalEyeX = savedEyeX;
        f32 finalEyeZ = savedEyeZ;
        u16 finalPage = savedPageIndex;
        KaleidoScope_GetOpenFinalView(pauseCtx, &finalEyeX, &finalEyeZ, &finalPage);
        pauseCtx->eye.x = finalEyeX;
        pauseCtx->eye.z = finalEyeZ;
        pauseCtx->pageIndex = finalPage;
    }

    // gSPSegment(POLY_OPA_DISP++, 0x02, interfaceCtx->parameterSegment);
    gSPSegment(POLY_OPA_DISP++, 0x07, KaleidoScope_SegmentBaseOrDummy(pauseCtx->playerSegment));
    // gSPSegment(POLY_OPA_DISP++, 0x08, pauseCtx->iconItemSegment);
    // gSPSegment(POLY_OPA_DISP++, 0x09, pauseCtx->iconItem24Segment);
    gSPSegment(POLY_OPA_DISP++, 0x0A, KaleidoScope_SegmentBaseOrDummy(pauseCtx->nameSegment));
    // gSPSegment(POLY_OPA_DISP++, 0x0C, pauseCtx->iconItemAltSegment);
    // gSPSegment(POLY_OPA_DISP++, 0x0D, pauseCtx->iconItemLangSegment);

    if (pauseCtx->debugState == 0 && KaleidoScope_GlassEnabled() &&
        (pauseCtx->state == 4 || pauseCtx->state == 5 || pauseCtx->state == 6 || pauseCtx->state == 0x12 ||
         pauseCtx->state == 7)) {
        // Standalone Glass pause: it draws its own screen-space menu and the old
        // pages / info panel / detail panels / Map sidebar are skipped entirely.
        u16 bgAlpha = (pauseCtx->alpha > 255) ? 255 : pauseCtx->alpha;

        KaleidoScope_SetView(pauseCtx, 0.0f, 0.0f, 64.0f);
        // Per-page interpolation child: without it frame interpolation mixes
        // the old and new page display lists (tab-change ghosting).
        FrameInterpolation_RecordOpenChild(NULL, 6000 + pauseCtx->pageIndex);
        KaleidoScope_GlassDrawBackdrop(play, (u8)bgAlpha);
        KaleidoScope_GlassDraw(play);
        FrameInterpolation_RecordCloseChild();
        // State 7 (save prompt) is drawn as a Glass panel by GlassDraw; the
        // vanilla prompt and the blue textbox stay suppressed there.
        // The Map page / save prompt allocated frame-arena vertices above; the
        // display list already captured them. Null the fields so the vanilla
        // state-6 update on the next frame cannot write through a stale arena
        // address (or the 0xabab fill of a fresh Glass open).
        KaleidoScope_ClearPauseVtxPointers(pauseCtx);
    } else if (pauseCtx->debugState == 0) {
        // With the tabbed menu, the camera has an interpolation ID per page, so the camera jump
        // when switching pages is not smoothed between interpolated frames (avoids the side 'flicker')
        bool tabbedMenu = CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0;
        if (tabbedMenu) {
            FrameInterpolation_RecordOpenChild(NULL, 5000 + pauseCtx->pageIndex);
        }
        KaleidoScope_SetView(pauseCtx, pauseCtx->eye.x, pauseCtx->eye.y, pauseCtx->eye.z);
        if (tabbedMenu) {
            FrameInterpolation_RecordCloseChild();
        }

        // With the tabbed menu, draws a dark background filling the whole screen (including the edges in widescreen)
        // behind the pages. The alpha follows the menu's open/close fade.
        if (tabbedMenu && !((pauseCtx->state >= 8) && (pauseCtx->state <= 0x11))) {
            u16 bgAlpha = (pauseCtx->alpha > 255) ? 255 : pauseCtx->alpha;

            Gfx_SetupDL_39Opa(play->state.gfxCtx);
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetCycleType(POLY_OPA_DISP++, G_CYC_1CYCLE);
            gDPSetRenderMode(POLY_OPA_DISP++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
            gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 10, 12, 20, bgAlpha);
            gDPFillWideRectangle(POLY_OPA_DISP++, OTRGetRectDimensionFromLeftEdge(0), 0,
                                 OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH), SCREEN_HEIGHT);
            gDPPipeSync(POLY_OPA_DISP++);

            if (pauseCtx->pageIndex == PAUSE_ITEM) {
                KaleidoScope_DrawItemPageBackground(play, (u8)bgAlpha, true);
            } else if (KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
                // Equipment page: the same brown background, without the right panel
                KaleidoScope_DrawItemPageBackground(play, (u8)bgAlpha, false);
            } else if (KaleidoScope_IsTabbedQuestPage(pauseCtx)) {
                // Collection page: same brown background, with black left panel and the medallion hexagon
                KaleidoScope_DrawItemPageBackground(play, (u8)bgAlpha, false);
                KaleidoScope_DrawQuestFrames(play, (u8)bgAlpha);
            } else if (KaleidoScope_IsTabbedMapPage(pauseCtx)) {
                // Map page: same brown background (the sidebar is drawn after the pages)
                KaleidoScope_DrawItemPageBackground(play, (u8)bgAlpha, false);
            }
        }

        Gfx_SetupDL_42Opa(play->state.gfxCtx);
        KaleidoScope_InitVertices(play, play->state.gfxCtx);
        KaleidoScope_DrawPages(play, play->state.gfxCtx);

        Gfx_SetupDL_42Opa(play->state.gfxCtx);
        gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                          PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);

        KaleidoScope_SetView(pauseCtx, 0.0f, 0.0f, 64.0f);

        if (!((pauseCtx->state >= 8) && (pauseCtx->state <= 0x11))) {
            KaleidoScope_DrawInfoPanel(play);
        }

        // Tab bar at the top (menu open, opening and closing)
        if (tabbedMenu && (pauseCtx->state == 4 || pauseCtx->state == 5 || pauseCtx->state == 6 ||
                           pauseCtx->state == 0x12 || KaleidoScope_SaveLayoutActive(pauseCtx)) &&
            pauseCtx->pageIndex <= PAUSE_EQUIP) {
            KaleidoScope_DrawTabBar(play);
            if (!TouchMenu_PauseActive()) {
                KaleidoScope_DrawTabBarRupees(play);

                // Footer hints on the item page (the HUD buttons are hidden there, see z_parameter.c).
                // Native touch has Back/OK chrome and equip chips instead.
                if (pauseCtx->pageIndex == PAUSE_ITEM) {
                    KaleidoScope_DrawFooterHints(play);
                }
            }
        }

        // Item detail panel (item page with menu open)
        if (tabbedMenu && (pauseCtx->state == 5 || pauseCtx->state == 6) && pauseCtx->pageIndex == PAUSE_ITEM) {
            KaleidoScope_DrawItemDetailPanel(play);
            KaleidoScope_DrawTouchEquipChips(play);
        }

        // Collection tab detail panel (menu open)
        if (tabbedMenu && (pauseCtx->state == 5 || pauseCtx->state == 6) && KaleidoScope_IsTabbedQuestPage(pauseCtx)) {
            KaleidoScope_DrawQuestDetailPanel(play);
        }

        // Map tab sidebar (menu open, or paused during the save prompt)
        if (tabbedMenu && (pauseCtx->state == 6 || KaleidoScope_SaveLayoutActive(pauseCtx)) &&
            KaleidoScope_IsTabbedMapPage(pauseCtx)) {
            KaleidoScope_DrawMapSidebar(play);
        }

        // Right side of the shared Map/System page: the Map tab gets the
        // MapView interface (position chip, zoom/marker/list buttons, info
        // strip) over the full map; the System tab gets the Control List
        // parchment panel and no map at all. Nothing map-related is drawn
        // over the System sidebar/panel.
        if (tabbedMenu && pauseCtx->state == 6 && KaleidoScope_IsTabbedMapPage(pauseCtx)) {
            if (sPauseMapShowSystem) {
                KaleidoScope_DrawControlList(play);
            } else {
                KaleidoScope_MapViewSetDungeon(sInDungeonScene);
                KaleidoScope_MapViewDrawOverlay(play, 0);
            }
        }

        // Equipment name inside the oval (equipment page with menu open)
        if (tabbedMenu && (pauseCtx->state == 5 || pauseCtx->state == 6) && pauseCtx->pageIndex == PAUSE_EQUIP &&
            KaleidoScope_IsTabbedEquipPage(pauseCtx)) {
            KaleidoScope_DrawEquipSlotFrames(play);
            KaleidoScope_DrawEquipDetailPanel(play);
        }

        if (tabbedMenu && (pauseCtx->state == 5 || pauseCtx->state == 6)) {
            KaleidoScope_DrawTouchHitboxes(play);
        }

        if (KaleidoScope_TabbedSavePanelActive(play)) {
            KaleidoScope_SetView(pauseCtx, 0.0f, 0.0f, 64.0f);
            KaleidoScope_DrawTabbedSavePanel(play);
        }
    }

    if ((pauseCtx->state >= 0xB) && (pauseCtx->state <= 0x11)) {
        KaleidoScope_DrawGameOver(play);
    }

    if ((pauseCtx->debugState == 1) || (pauseCtx->debugState == 2)) {
        KaleidoScope_DrawDebugEditor(play);
    }

    func_800AAA50(&play->view, 15);

    if (tabbedOpening) {
        pauseCtx->eye.x = savedEyeX;
        pauseCtx->eye.z = savedEyeZ;
        pauseCtx->pageIndex = savedPageIndex;
    }

    CLOSE_DISPS(play->state.gfxCtx);
}

uint32_t _bswap32(uint32_t a) {
    a = ((a & 0x000000FF) << 24) | ((a & 0x0000FF00) << 8) | ((a & 0x00FF0000) >> 8) | ((a & 0xFF000000) >> 24);
    return a;
}

void func_808265BC(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;

    if (pauseCtx->mode > 7) {
        return;
    }

    pauseCtx->eye.x += D_8082ABAC[pauseCtx->mode] * ZREG(46);
    pauseCtx->eye.z += D_8082ABCC[pauseCtx->mode] * ZREG(46);
    pauseCtx->unk_1EA += 4 * ZREG(46);

    if ((ZREG(47) > 0) && (pauseCtx->unk_1EA >= (64 * ZREG(47)))) {
        func_80084BF4(play, 1);

        for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
            gSaveContext.buttonStatus[buttonIndex] = D_8082AB6C[pauseCtx->pageIndex][buttonIndex];
        }

        pauseCtx->pageIndex = D_8082ABEC[pauseCtx->mode];

        if ((CVarGetInteger(CVAR_ENHANCEMENT("AssignableTunicsAndBoots"), 0) != 0) &&
            (pauseCtx->pageIndex == PAUSE_EQUIP)) {
            gSaveContext.buttonStatus[1] = BTN_ENABLED;
            gSaveContext.buttonStatus[2] = BTN_ENABLED;
            gSaveContext.buttonStatus[3] = BTN_ENABLED;
            // A-Button is already enabled
            gSaveContext.buttonStatus[5] = BTN_ENABLED;
            gSaveContext.buttonStatus[6] = BTN_ENABLED;
            gSaveContext.buttonStatus[7] = BTN_ENABLED;
            gSaveContext.buttonStatus[8] = BTN_ENABLED;
        }

        pauseCtx->unk_1E4 = 0;
        pauseCtx->state++;
        pauseCtx->alpha = 255;
        Interface_LoadActionLabelB(play, DO_ACTION_SAVE);
    } else if ((pauseCtx->unk_1EA >= 64) && (pauseCtx->unk_1EA < (64 * ZREG(47)))) {
        pauseCtx->pageIndex = D_8082ABEC[pauseCtx->mode];
        pauseCtx->mode = (u16)(pauseCtx->pageIndex * 2) + 1;
    }
}

void KaleidoScope_UpdateCursorSize(PauseContext* pauseCtx) {
    s32 temp1;
    s32 temp2;
    s32 temp3;
    s32 temp4;

    if (!KaleidoScope_PauseVtxUsable(pauseCtx->cursorVtx)) {
        return; // Glass (or any frame without InitVertices): no cursor vertices to size
    }

    if (pauseCtx->cursorSpecialPos == 0) {
        temp1 = -1;
        temp2 = 1;
        temp3 = 14;
        temp4 = 14;
        if (pauseCtx->pageIndex == PAUSE_MAP) {
            if (!sInDungeonScene) {
                temp1 = -6;
                temp2 = 6;
                temp3 = 4;
                temp4 = 4;
            } else if (pauseCtx->cursorSlot[pauseCtx->pageIndex] >= 3) {
                temp1 = -6;
                temp2 = 5;
                temp4 = 7;
                temp3 = 19;
            } else {
                temp1 = -3;
                temp2 = 3;
                temp3 = 13;
                temp4 = 13;
            }
        } else if (pauseCtx->pageIndex == PAUSE_QUEST) {
            temp1 = -4;
            temp2 = 4;
            temp3 = 12;
            temp4 = 12;
            if (pauseCtx->cursorSlot[pauseCtx->pageIndex] == 0x18) {
                temp1 = -2;
                temp2 = 2;
                temp3 = 32;
                temp4 = 32;
            } else if (pauseCtx->cursorSlot[pauseCtx->pageIndex] == 0x17) {
                temp1 = -4;
                temp2 = 4;
                temp4 = 13;
                temp3 = 34;
            } else if (pauseCtx->cursorSlot[pauseCtx->pageIndex] < 6) {
                temp1 = -1;
                temp2 = 1;
                temp3 = 10;
                temp4 = 10;
            } else if ((pauseCtx->cursorSlot[pauseCtx->pageIndex] >= 6) &&
                       (pauseCtx->cursorSlot[pauseCtx->pageIndex] < 0x12)) {
                temp1 = -5;
                temp2 = 3;
                temp3 = 8;
                temp4 = 8;
            }
        }
    } else {
        temp1 = -4;
        temp2 = 4;
        temp3 = 16;
        temp4 = 16;
    }

    pauseCtx->cursorVtx[0].v.ob[0] = pauseCtx->cursorVtx[2].v.ob[0] = pauseCtx->cursorVtx[0].v.ob[0] + temp1;
    pauseCtx->cursorVtx[1].v.ob[0] = pauseCtx->cursorVtx[3].v.ob[0] = pauseCtx->cursorVtx[0].v.ob[0] + 16;
    pauseCtx->cursorVtx[0].v.ob[1] = pauseCtx->cursorVtx[1].v.ob[1] = pauseCtx->cursorVtx[0].v.ob[1] + temp2;
    pauseCtx->cursorVtx[2].v.ob[1] = pauseCtx->cursorVtx[3].v.ob[1] = pauseCtx->cursorVtx[0].v.ob[1] - 16;

    pauseCtx->cursorVtx[4].v.ob[0] = pauseCtx->cursorVtx[6].v.ob[0] = pauseCtx->cursorVtx[0].v.ob[0] + temp3;
    pauseCtx->cursorVtx[5].v.ob[0] = pauseCtx->cursorVtx[7].v.ob[0] = pauseCtx->cursorVtx[4].v.ob[0] + 16;
    pauseCtx->cursorVtx[4].v.ob[1] = pauseCtx->cursorVtx[5].v.ob[1] = pauseCtx->cursorVtx[0].v.ob[1];
    pauseCtx->cursorVtx[6].v.ob[1] = pauseCtx->cursorVtx[7].v.ob[1] = pauseCtx->cursorVtx[4].v.ob[1] - 16;

    pauseCtx->cursorVtx[8].v.ob[0] = pauseCtx->cursorVtx[10].v.ob[0] = pauseCtx->cursorVtx[0].v.ob[0];
    pauseCtx->cursorVtx[9].v.ob[0] = pauseCtx->cursorVtx[11].v.ob[0] = pauseCtx->cursorVtx[8].v.ob[0] + 16;
    pauseCtx->cursorVtx[8].v.ob[1] = pauseCtx->cursorVtx[9].v.ob[1] = pauseCtx->cursorVtx[0].v.ob[1] - temp4;
    pauseCtx->cursorVtx[10].v.ob[1] = pauseCtx->cursorVtx[11].v.ob[1] = pauseCtx->cursorVtx[8].v.ob[1] - 16;

    pauseCtx->cursorVtx[12].v.ob[0] = pauseCtx->cursorVtx[14].v.ob[0] = pauseCtx->cursorVtx[0].v.ob[0] + temp3;
    pauseCtx->cursorVtx[13].v.ob[0] = pauseCtx->cursorVtx[15].v.ob[0] = pauseCtx->cursorVtx[12].v.ob[0] + 16;
    pauseCtx->cursorVtx[12].v.ob[1] = pauseCtx->cursorVtx[13].v.ob[1] = pauseCtx->cursorVtx[0].v.ob[1] - temp4;
    pauseCtx->cursorVtx[14].v.ob[1] = pauseCtx->cursorVtx[15].v.ob[1] = pauseCtx->cursorVtx[12].v.ob[1] - 16;
}

// Modifed map texture buffers for registered blend effects and the room indicator color
static uint8_t mapLeftTexModified[MAP_48x85_TEX_SIZE];
static uint8_t mapRightTexModified[MAP_48x85_TEX_SIZE];
static uint8_t* mapLeftTexModifiedRaw = NULL;
static uint8_t* mapRightTexModifiedRaw = NULL;
static uint8_t mapBlendMask[MAP_48x85_TEX_WIDTH * MAP_48x85_TEX_HEIGHT];

// Load dungeon maps into the interface context
// SoH [General] - Modified to account for our resource system and HD textures
void KaleidoScope_LoadDungeonMap(PlayState* play) {
    InterfaceContext* interfaceCtx = &play->interfaceCtx;

    // Free old textures
    if (mapLeftTexModifiedRaw != NULL) {
        free(mapLeftTexModifiedRaw);
        mapLeftTexModifiedRaw = NULL;
    }
    if (mapRightTexModifiedRaw != NULL) {
        free(mapRightTexModifiedRaw);
        mapRightTexModifiedRaw = NULL;
    }

    if ((R_MAP_TEX_INDEX < 0) || (R_MAP_TEX_INDEX + 1 >= ARRAY_COUNT(sDungeonMapTexs))) {
        R_MAP_TEX_INDEX = 0;
    }

    // Unload original textures to bypass cache result for lookups
    ResourceMgr_UnloadOriginalWhenAltExists(sDungeonMapTexs[R_MAP_TEX_INDEX]);
    ResourceMgr_UnloadOriginalWhenAltExists(sDungeonMapTexs[R_MAP_TEX_INDEX + 1]);

    interfaceCtx->mapSegmentName[0] = sDungeonMapTexs[R_MAP_TEX_INDEX];
    interfaceCtx->mapSegmentName[1] = sDungeonMapTexs[R_MAP_TEX_INDEX + 1];

    // When the texture is HD (raw) we need to copy a dynamic amount of data
    // Otherwise the original asset has a static size
    if (ResourceMgr_TexIsRaw(interfaceCtx->mapSegmentName[0])) {
        u32 width = ResourceGetTexWidthByName(interfaceCtx->mapSegmentName[0]);
        u32 height = ResourceGetTexHeightByName(interfaceCtx->mapSegmentName[0]);
        size_t size = (width * height) / 2; // account for CI4 size

        // Resource size being larger than the calculated CI size means it is most likely not a CI4 texture
        // Abort early and unregister the blended effect to avoid crashing
        if (size < ResourceGetTexSizeByName(interfaceCtx->mapSegmentName[0])) {
            interfaceCtx->mapSegment[0] = NULL;
            interfaceCtx->mapSegment[1] = NULL;

            Gfx_UnregisterBlendedTexture(interfaceCtx->mapSegmentName[0]);
            Gfx_UnregisterBlendedTexture(interfaceCtx->mapSegmentName[1]);

            Gfx_TextureCacheDelete(interfaceCtx->mapSegmentName[0]);
            Gfx_TextureCacheDelete(interfaceCtx->mapSegmentName[1]);
            return;
        }

        u8* map1TexRaw = ResourceGetDataByName(interfaceCtx->mapSegmentName[0]);
        u8* map2TexRaw = ResourceGetDataByName(interfaceCtx->mapSegmentName[1]);

        if (map1TexRaw == NULL || map2TexRaw == NULL) {
            interfaceCtx->mapSegment[0] = NULL;
            interfaceCtx->mapSegment[1] = NULL;
            return;
        }

        mapLeftTexModifiedRaw = malloc(size);
        mapRightTexModifiedRaw = malloc(size);

        memcpy(mapLeftTexModifiedRaw, map1TexRaw, size);
        memcpy(mapRightTexModifiedRaw, map2TexRaw, size);

        interfaceCtx->mapSegment[0] = mapLeftTexModifiedRaw;
        interfaceCtx->mapSegment[1] = mapRightTexModifiedRaw;
    } else {
        u8* map1Tex = ResourceGetDataByName(interfaceCtx->mapSegmentName[0]);
        u8* map2Tex = ResourceGetDataByName(interfaceCtx->mapSegmentName[1]);

        if (map1Tex == NULL || map2Tex == NULL) {
            interfaceCtx->mapSegment[0] = NULL;
            interfaceCtx->mapSegment[1] = NULL;
            return;
        }
        memcpy(mapLeftTexModified, map1Tex, MAP_48x85_TEX_SIZE);
        memcpy(mapRightTexModified, map2Tex, MAP_48x85_TEX_SIZE);

        interfaceCtx->mapSegment[0] = mapLeftTexModified;
        interfaceCtx->mapSegment[1] = mapRightTexModified;
    }

    // Mark and register the blend mask for the copied textures
    if (mapBlendMask[0] != 1) {
        for (size_t i = 0; i < ARRAY_COUNT(mapBlendMask); i++) {
            mapBlendMask[i] = 1;
        }
    }

    Gfx_RegisterBlendedTexture(interfaceCtx->mapSegmentName[0], mapBlendMask, interfaceCtx->mapSegment[0]);
    Gfx_RegisterBlendedTexture(interfaceCtx->mapSegmentName[1], mapBlendMask, interfaceCtx->mapSegment[1]);

    Gfx_TextureCacheDelete(interfaceCtx->mapSegmentName[0]);
    Gfx_TextureCacheDelete(interfaceCtx->mapSegmentName[1]);
    Gfx_TextureCacheDelete(interfaceCtx->mapSegment[0]);
    Gfx_TextureCacheDelete(interfaceCtx->mapSegment[1]);
}

static uint8_t registeredDungeonMapTextureHook = false;

void KaleidoScope_RegisterUpdatedDungeonMapTexture() {
    if (gPlayState == NULL) {
        return;
    }

    PauseContext* pauseCtx = &gPlayState->pauseCtx;

    // Kaleido is not open in a dungeon so there is nothing to do
    if (R_PAUSE_MENU_MODE < 3 || pauseCtx->state < 4 || pauseCtx->state > 7 || !sInDungeonScene) {
        return;
    }

    KaleidoScope_UpdateDungeonMap(gPlayState);

    // KaleidoScope_UpdateDungeonMap will update the palette index for the current floor if the cursor is on the floor
    // If the player toggles alt assets while the cursor is not in the floor level, then we handle the palette index
    // here
    if (gPlayState->sceneNum >= SCENE_DEKU_TREE && gPlayState->sceneNum <= SCENE_TREASURE_BOX_SHOP &&
        (VREG(30) + 3) == pauseCtx->dungeonMapSlot && (VREG(30) + 3) != pauseCtx->cursorPoint[PAUSE_MAP]) {

        InterfaceContext* interfaceCtx = &gPlayState->interfaceCtx;
        int32_t size = ResourceGetTexSizeByName(interfaceCtx->mapSegmentName[0]);

        KaleidoScope_OverridePalIndexCI4(interfaceCtx->mapSegment[0], size, interfaceCtx->mapPaletteIndex, 14);
        KaleidoScope_OverridePalIndexCI4(interfaceCtx->mapSegment[1], size, interfaceCtx->mapPaletteIndex, 14);
    }
}

void KaleidoScope_UpdateDungeonMap(PlayState* play) {
    PauseContext* pauseCtx = &play->pauseCtx;
    InterfaceContext* interfaceCtx = &play->interfaceCtx;

    osSyncPrintf("ＭＡＰ ＤＭＡ = %d\n", play->interfaceCtx.mapPaletteIndex);

    if (pauseCtx->dungeonMapSlot < 3 || pauseCtx->dungeonMapSlot > 10) {
        pauseCtx->dungeonMapSlot = 3; // floor index into [8] tables
    }
    KaleidoScope_LoadDungeonMap(play);
    Map_SetFloorPalettesData(play, pauseCtx->dungeonMapSlot - 3);

    // Copy the map palette values to all pulse palettes
    for (uint8_t i = 0; i < ARRAY_COUNT(interfaceCtx->mapPalettesPulse); i++) {
        memcpy(interfaceCtx->mapPalettesPulse[i], interfaceCtx->mapPalette, sizeof(interfaceCtx->mapPalette));
    }

    s32 size = MAP_48x85_TEX_SIZE;

    if (ResourceMgr_TexIsRaw(interfaceCtx->mapSegmentName[0])) {
        size = ResourceGetTexSizeByName(interfaceCtx->mapSegmentName[0]);
    }

    if ((play->sceneNum >= SCENE_DEKU_TREE) && (play->sceneNum <= SCENE_TREASURE_BOX_SHOP)) {
        if ((VREG(30) + 3) == pauseCtx->cursorPoint[PAUSE_MAP]) {
            KaleidoScope_OverridePalIndexCI4(interfaceCtx->mapSegment[0], size, interfaceCtx->mapPaletteIndex, 14);
        }
    }

    if ((play->sceneNum >= SCENE_DEKU_TREE) && (play->sceneNum <= SCENE_TREASURE_BOX_SHOP)) {
        if ((VREG(30) + 3) == pauseCtx->cursorPoint[PAUSE_MAP]) {
            KaleidoScope_OverridePalIndexCI4(interfaceCtx->mapSegment[1], size, interfaceCtx->mapPaletteIndex, 14);
        }
    }

    // Register alt listener to update the blended dungeon map textures on alt toggle
    if (!registeredDungeonMapTextureHook) {
        registeredDungeonMapTextureHook = true;
        GameInteractor_RegisterOnAssetAltChange(KaleidoScope_RegisterUpdatedDungeonMapTexture);
    }
}

void KaleidoScope_Update(PlayState* play) {
    static s16 D_8082B258 = 0;
    static s16 D_8082B25C = 10;
    static s16 D_8082B260 = 0;
    PauseContext* pauseCtx = &play->pauseCtx;
    InterfaceContext* interfaceCtx = &play->interfaceCtx;
    GameOverContext* gameOverCtx = &play->gameOverCtx;
    Player* player = GET_PLAYER(play);
    Input* input = &play->state.input[0];
    size_t size = 0;
    size_t size0 = 0;
    size_t size1 = 0;
    size_t size2 = 0;
    u16 i = 0;
    s16 stepR;
    s16 stepG;
    s16 stepB;
    s16 stepA;
    s32 pad;

    // MapView first: an open area list owns B/A/stick, and zoom/pan input
    // must be consumed before Glass/Touch or the map draw react to it.
    KaleidoScope_MapViewSetDungeon(sInDungeonScene);
    if (!KaleidoScope_IsSystemView(pauseCtx)) {
        KaleidoScope_MapViewUpdate(play);
    }
    if (KaleidoScope_GlassEnabled()) {
        KaleidoScope_GlassUpdateInput(play);
    }
    KaleidoScope_TouchUpdate(play);

    if ((R_PAUSE_MENU_MODE >= 3) && (((pauseCtx->state >= 4) && (pauseCtx->state <= 7)) ||
                                     ((pauseCtx->state >= 0xA) && (pauseCtx->state <= 0x12)))) {

        if ((!pauseCtx->unk_1E4 || (pauseCtx->unk_1E4 == 8)) && (pauseCtx->state == 6)) {
            pauseCtx->stickRelX = input->rel.stick_x;
            pauseCtx->stickRelY = input->rel.stick_y;
            KaleidoScope_UpdateCursorSize(&play->pauseCtx);
            KaleidoScope_HandlePageToggles(pauseCtx, input);
        } else if ((pauseCtx->pageIndex == PAUSE_QUEST) && ((pauseCtx->unk_1E4 < 3) || (pauseCtx->unk_1E4 == 5))) {
            KaleidoScope_UpdateCursorSize(&play->pauseCtx);
        }

        if (pauseCtx->state == 6) {
            KaleidoScope_UpdateNamePanel(play);
        }
    }

    // Tabbed Map sidebar input (navigation + Save/Load/Journal/Settings
    // activation) in the update path, same frame as the injected tap/OK
    // press. Glass has its own direct activation and is excluded.
    if (pauseCtx->state == 6 && pauseCtx->unk_1E4 == 0 && KaleidoScope_IsTabbedMapPage(pauseCtx) &&
        !KaleidoScope_GlassEnabled() && !QuestLog_IsOpen()) {
        KaleidoScope_MapSidebarUpdate(play);
        if (!play->state.running) {
            return; // loading a file ended this PlayState
        }
    }

    switch (pauseCtx->state) {
        case 3:
            // Vertex pointers are per-frame Graph_Alloc results; never carry a
            // previous session's (or uninitialised) values into this open.
            KaleidoScope_ClearPauseVtxPointers(pauseCtx);
            for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
                sButtonStatusSave[buttonIndex] = gSaveContext.buttonStatus[buttonIndex];
            }

            pauseCtx->cursorX[PAUSE_MAP] = 0;
            pauseCtx->cursorSlot[PAUSE_MAP] = pauseCtx->cursorPoint[PAUSE_MAP] = pauseCtx->dungeonMapSlot =
                VREG(30) + 3;

            WREG(16) = -175;
            WREG(17) = 155;

            pauseCtx->unk_204 = -314.0f;

            pauseCtx->playerSegment = (void*)(((uintptr_t)play->objectCtx.spaceStart + 0x30) & ~0x3F);

            size1 = func_80091738(play, pauseCtx->playerSegment, &pauseCtx->playerSkelAnime);
            osSyncPrintf("プレイヤー size1＝%x\n", size1);

            pauseCtx->iconItemSegment = (void*)(((uintptr_t)pauseCtx->playerSegment + size1 + 0xF) & ~0xF);

            size0 = (uintptr_t)_icon_item_staticSegmentRomEnd - (uintptr_t)_icon_item_staticSegmentRomStart;
            osSyncPrintf("icon_item size0=%x\n", size0);
            DmaMgr_SendRequest1(pauseCtx->iconItemSegment, (uintptr_t)_icon_item_staticSegmentRomStart, size0, __FILE__,
                                __LINE__);

            gSegments[8] = VIRTUAL_TO_PHYSICAL(pauseCtx->iconItemSegment);

            pauseCtx->iconItem24Segment = (void*)(((uintptr_t)pauseCtx->iconItemSegment + size0 + 0xF) & ~0xF);

#if 1
            // size = (uintptr_t)_icon_item_24_staticSegmentRomEnd - (uintptr_t)_icon_item_24_staticSegmentRomStart;
            // osSyncPrintf("icon_item24 size=%x\n", size);
            // DmaMgr_SendRequest1(pauseCtx->iconItem24Segment, (uintptr_t)_icon_item_24_staticSegmentRomStart, size,
            //__FILE__, __LINE__);

            // pauseCtx->iconItemAltSegment = (void*)(((uintptr_t)pauseCtx->iconItem24Segment + size + 0xF) & ~0xF);
#endif

            switch (play->sceneNum) {
                case SCENE_DEKU_TREE:
                case SCENE_DODONGOS_CAVERN:
                case SCENE_JABU_JABU:
                case SCENE_FOREST_TEMPLE:
                case SCENE_FIRE_TEMPLE:
                case SCENE_WATER_TEMPLE:
                case SCENE_SPIRIT_TEMPLE:
                case SCENE_SHADOW_TEMPLE:
                case SCENE_BOTTOM_OF_THE_WELL:
                case SCENE_ICE_CAVERN:
                case SCENE_DEKU_TREE_BOSS:
                case SCENE_DODONGOS_CAVERN_BOSS:
                case SCENE_JABU_JABU_BOSS:
                case SCENE_FOREST_TEMPLE_BOSS:
                case SCENE_FIRE_TEMPLE_BOSS:
                case SCENE_WATER_TEMPLE_BOSS:
                case SCENE_SPIRIT_TEMPLE_BOSS:
                case SCENE_SHADOW_TEMPLE_BOSS:
#if 1
                    sInDungeonScene = true;
                    // size2 = (uintptr_t)_icon_item_dungeon_staticSegmentRomEnd -
                    // (uintptr_t)_icon_item_dungeon_staticSegmentRomStart; osSyncPrintf("icon_item_dungeon
                    // dungeon-size2=%x\n", size2); DmaMgr_SendRequest1(pauseCtx->iconItemAltSegment,
                    // (uintptr_t)_icon_item_dungeon_staticSegmentRomStart, size2, __FILE__, __LINE__);
#endif

                    interfaceCtx->mapPalette[28] = 6;
                    interfaceCtx->mapPalette[29] = 99;
                    KaleidoScope_UpdateDungeonMap(play);
                    break;

                default:
#if 1
                    sInDungeonScene = false;
                    // size2 = (uintptr_t)_icon_item_field_staticSegmentRomEnd -
                    // (uintptr_t)_icon_item_field_staticSegmentRomStart; osSyncPrintf("icon_item_field
                    // field-size2=%x\n", size2); DmaMgr_SendRequest1(pauseCtx->iconItemAltSegment,
                    // (uintptr_t)_icon_item_field_staticSegmentRomStart, size2, __FILE__, __LINE__);
#endif
                    break;
            }

                // OTRTODO: LANGUAGE SUPPORT
#if 1
            // pauseCtx->iconItemLangSegment = (void*)(((uintptr_t)pauseCtx->iconItemAltSegment + size2 + 0xF) & ~0xF);

            if (gSaveContext.language == LANGUAGE_ENG) {
                // size = (uintptr_t)_icon_item_nes_staticSegmentRomEnd -
                // (uintptr_t)_icon_item_nes_staticSegmentRomStart; osSyncPrintf("icon_item_dungeon dungeon-size=%x\n",
                // size); DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment, _icon_item_nes_staticSegmentRomStart, size,
                //__FILE__, __LINE__);
            } else if (gSaveContext.language == LANGUAGE_GER) {
                // size = (uintptr_t)_icon_item_ger_staticSegmentRomEnd -
                // (uintptr_t)_icon_item_ger_staticSegmentRomStart; osSyncPrintf("icon_item_dungeon dungeon-size=%x\n",
                // size); DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment,
                // (uintptr_t)_icon_item_ger_staticSegmentRomStart, size,
                //__FILE__, __LINE__);
            } else {
                // size = (uintptr_t)_icon_item_fra_staticSegmentRomEnd -
                // (uintptr_t)_icon_item_fra_staticSegmentRomStart; osSyncPrintf("icon_item_dungeon dungeon-size=%x\n",
                // size); DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment,
                // (uintptr_t)_icon_item_fra_staticSegmentRomStart, size,
                //__FILE__, __LINE__);
            }
#endif

            // pauseCtx->nameSegment = (void*)(((uintptr_t)pauseCtx->iconItemLangSegment + size + 0xF) & ~0xF);
            // The name textures are selected by copying an OTR resource path into this buffer, so its content must always
            // be a valid (or empty) string. It used to be a fresh, uninitialized malloc on every pause open (never freed):
            // the renderer could then read garbage as the texture path before the first path was copied in.
            // A single static, zeroed buffer (with room for the pre-render coverage area placed after it) is used instead.
            {
                static u8 sNameSegmentBuffer[0x400 + 0xA00 + 0x4000] __attribute__((aligned(16)));
                memset(sNameSegmentBuffer, 0, sizeof(sNameSegmentBuffer));
                pauseCtx->nameSegment = sNameSegmentBuffer;
                pauseCtx->namedItem = PAUSE_ITEM_NONE;
                if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0) {
                    KaleidoScope_FontInit();
                }
                LUSLOG_INFO("Pause open: nameSegment=%p (static, zeroed) page=%d lang=%d", pauseCtx->nameSegment,
                            (int)pauseCtx->pageIndex, (int)gSaveContext.language);
            }

            osSyncPrintf("サイズ＝%x\n", size2 + size1 + size0 + size);
            osSyncPrintf("item_name I_N_PT=%x\n", 0x800);
            Interface_SetDoAction(play, DO_ACTION_DECIDE);
            osSyncPrintf("サイズ＝%x\n", size2 + size1 + size0 + size + 0x800);

            if ((gSaveContext.worldMapArea >= 0) && (gSaveContext.worldMapArea < 22)) {
                // SOH [NTSC] - change offsets to fit jpn textures
                const uint8_t offsets[] = { 48, 70, 92, 114 };
                const char* textureName =
                    mapNameTextures[offsets[KaleidoScope_SafeLanguage()] + gSaveContext.worldMapArea];
                KaleidoScope_CopyNameTexture(pauseCtx->nameSegment + 0x400, textureName);
            }
            KaleidoScope_LogPauseDiag(play, "open");
// OTRTODO - player on pause
#if 1
            // HDTODO: Remove sPreRenderCvg stuff?
            sPreRenderCvg = (void*)(((uintptr_t)pauseCtx->nameSegment + 0x400 + 0xA00 + 0xF) & ~0xF);

            PreRender_Init(&sPlayerPreRender);
            PreRender_SetValuesSave(&sPlayerPreRender, PAUSE_EQUIP_PLAYER_WIDTH, PAUSE_EQUIP_PLAYER_HEIGHT,
                                    pauseCtx->playerSegment, NULL, sPreRenderCvg);

            KaleidoScope_DrawPlayerWork(play);
// KaleidoScope_SetupPlayerPreRender(play);
#endif
            for (i = 0; i < ARRAY_COUNT(pauseCtx->worldMapPoints); i++) {
                pauseCtx->worldMapPoints[i] = 0;
            }

            if (CHECK_QUEST_ITEM(QUEST_GERUDO_CARD)) {
                pauseCtx->worldMapPoints[0] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_MEDALLION_SPIRIT)) {
                pauseCtx->worldMapPoints[0] = 1;
            }

            if (INV_CONTENT(ITEM_LONGSHOT) == ITEM_LONGSHOT) {
                pauseCtx->worldMapPoints[1] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_GERUDO_CARD)) {
                pauseCtx->worldMapPoints[1] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_ENTERED_GERUDO_VALLEY)) {
                pauseCtx->worldMapPoints[2] = 1;
            }

            if (INV_CONTENT(ITEM_LONGSHOT) == ITEM_LONGSHOT) {
                pauseCtx->worldMapPoints[2] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_GERUDO_CARD)) {
                pauseCtx->worldMapPoints[2] = 1;
            }

            if (CUR_UPG_VALUE(UPG_SCALE)) {
                pauseCtx->worldMapPoints[3] = 1;
            }

            if (CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, EQUIP_INV_BOOTS_IRON)) {
                pauseCtx->worldMapPoints[3] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_MEDALLION_WATER)) {
                pauseCtx->worldMapPoints[3] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[4] = 1;
            }

            if (INV_CONTENT(ITEM_OCARINA_FAIRY) != ITEM_NONE) {
                pauseCtx->worldMapPoints[4] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_EPONA)) {
                pauseCtx->worldMapPoints[4] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_TALON_WOKEN_IN_KAKARIKO)) {
                pauseCtx->worldMapPoints[4] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_EPONA_OBTAINED)) {
                pauseCtx->worldMapPoints[4] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[5] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_ZELDAS_LETTER)) {
                pauseCtx->worldMapPoints[5] = 1;
            }

            if (INV_CONTENT(ITEM_OCARINA_TIME) == ITEM_OCARINA_TIME) {
                pauseCtx->worldMapPoints[5] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) {
                pauseCtx->worldMapPoints[5] = 1;
            }

            if (INV_CONTENT(ITEM_ARROW_LIGHT) == ITEM_ARROW_LIGHT) {
                pauseCtx->worldMapPoints[5] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[6] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_ZELDAS_LETTER)) {
                pauseCtx->worldMapPoints[7] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP)) {
                pauseCtx->worldMapPoints[7] = 1;
            }

            if (INV_CONTENT(ITEM_HOOKSHOT) == ITEM_HOOKSHOT) {
                pauseCtx->worldMapPoints[7] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[7] = 1;
            }

            if (gBitFlags[1] & gSaveContext.worldMapAreaData) {
                pauseCtx->worldMapPoints[8] = 1;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_LULLABY)) {
                pauseCtx->worldMapPoints[8] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_SUN)) {
                pauseCtx->worldMapPoints[8] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) {
                pauseCtx->worldMapPoints[8] = 2;
            }

            if (INV_CONTENT(ITEM_HOOKSHOT) == ITEM_HOOKSHOT) {
                pauseCtx->worldMapPoints[8] = 1;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_STORMS)) {
                pauseCtx->worldMapPoints[8] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_DRAINED_WELL_IN_KAKARIKO)) {
                pauseCtx->worldMapPoints[8] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_BONGO_BONGO_ESCAPED_FROM_WELL)) {
                pauseCtx->worldMapPoints[8] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_MEDALLION_SHADOW)) {
                pauseCtx->worldMapPoints[8] = 1;
            }

            if (gBitFlags[10] & gSaveContext.worldMapAreaData) {
                pauseCtx->worldMapPoints[9] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_SPOKE_TO_MIDO_ABOUT_SARIA)) {
                pauseCtx->worldMapPoints[9] = 2;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_SARIA)) {
                pauseCtx->worldMapPoints[9] = 1;
            }

            if (INV_CONTENT(ITEM_HOOKSHOT) == ITEM_HOOKSHOT) {
                pauseCtx->worldMapPoints[9] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[9] = 1;
            }

            pauseCtx->worldMapPoints[10] = 2;

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP)) {
                pauseCtx->worldMapPoints[10] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_6E)) {
                pauseCtx->worldMapPoints[10] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_SPOKE_TO_MIDO_ABOUT_SARIA)) {
                pauseCtx->worldMapPoints[10] = 1;
            }

            if (CHECK_QUEST_ITEM(QUEST_SONG_LULLABY)) {
                pauseCtx->worldMapPoints[11] = 1;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP)) {
                pauseCtx->worldMapPoints[11] = 2;
            }

            if (Flags_GetEventChkInf(EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP)) {
                pauseCtx->worldMapPoints[11] = 1;
            }

            if (INV_CONTENT(ITEM_HOOKSHOT) == ITEM_HOOKSHOT) {
                pauseCtx->worldMapPoints[11] = 2;
            }

            if (CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, EQUIP_INV_BOOTS_IRON)) {
                pauseCtx->worldMapPoints[11] = 1;
            }

            pauseCtx->tradeQuestLocation = 0xFF;

            i = INV_CONTENT(ITEM_TRADE_ADULT);
            if (LINK_AGE_IN_YEARS == YEARS_ADULT) {
                if ((i <= ITEM_POCKET_CUCCO) || (i == ITEM_ODD_MUSHROOM)) {
                    pauseCtx->tradeQuestLocation = 8;
                }
                if ((i == ITEM_COJIRO) || (i == ITEM_ODD_POTION)) {
                    pauseCtx->tradeQuestLocation = 9;
                }
                if (i == ITEM_SAW) {
                    pauseCtx->tradeQuestLocation = 2;
                }
                if ((i == ITEM_SWORD_BROKEN) || (i == ITEM_EYEDROPS)) {
                    pauseCtx->tradeQuestLocation = 7;
                }
                if (i == ITEM_PRESCRIPTION) {
                    pauseCtx->tradeQuestLocation = 11;
                }
                if (i == ITEM_FROG) {
                    pauseCtx->tradeQuestLocation = 3;
                }
                if ((i == ITEM_CLAIM_CHECK) && (gSaveContext.bgsFlag == 0)) {
                    pauseCtx->tradeQuestLocation = 7;
                }
            }

            KaleidoScope_ResetItemCycling();

            pauseCtx->state = 4;
            break;

        case 4:
            if (pauseCtx->unk_1F4 == 160.0f) {
                sTabOpenHold = 0;
                KaleidoScope_SetDefaultCursor(play);
                // OTRTODO - Player on pause
                // KaleidoScope_ProcessPlayerPreRender();
            }

            pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 -= 160.0f / WREG(6);
            pauseCtx->infoPanelOffsetY += 40 / WREG(6);
            interfaceCtx->startAlpha += 255 / WREG(6);
            WREG(16) += WREG(25) / WREG(6);
            WREG(17) += WREG(26) / WREG(6);
            XREG(5) += 150 / WREG(6);
            pauseCtx->alpha += (u16)(255 / (WREG(6) + WREG(4)));

            if (pauseCtx->unk_1F4 == 0) {
                interfaceCtx->startAlpha = 255;
                WREG(2) = 0;
                pauseCtx->state = 5;
            }

            // With the tabbed menu the cube does not rotate on opening: Draw already shows the final page
            if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) == 0) {
                func_808265BC(play);
            }
            break;

        case 5:
            pauseCtx->alpha += (u16)(255 / (WREG(6) + WREG(4)));
            if (pauseCtx->alpha > 255) {
                pauseCtx->alpha = 255;
            }
            if (CVarGetInteger(CVAR_ENHANCEMENT("TabbedPauseMenu"), 0) != 0) {
                // Waits for the fade to finish and completes the cube rotation all at once. The menu is held in
                // this state for a few extra frames first, so that Link's framebuffer, the font atlas and the
                // detail panels have been drawn at least once before the menu is handed to the player (without
                // this the first pause after starting the game shows empty panels and no Link in the oval).
                if ((s32)pauseCtx->alpha + (s32)(255 / (WREG(6) + WREG(4))) >= 255) {
                    s32 spinGuard = 0;
                    if (sTabOpenHold < TAB_OPEN_HOLD_FRAMES) {
                        sTabOpenHold++;
                        if (pauseCtx->alpha > 255) {
                            pauseCtx->alpha = 255;
                        }
                    } else {
                        while (pauseCtx->state == 5 && spinGuard++ < 256) {
                            func_808265BC(play);
                        }
                    }
                }
            } else {
                func_808265BC(play);
            }
            if (pauseCtx->state == 6) {
                KaleidoScope_UpdateNamePanel(play);
            }
            break;

        case 6:
            switch (pauseCtx->unk_1E4) {
                case 0:
                    if (GameInteractor_Should(VB_CLOSE_PAUSE_MENU, CHECK_BTN_ALL(input->press.button, BTN_START))) {
                        Interface_SetDoAction(play, DO_ACTION_NONE);
                        pauseCtx->state = 0x12;
                        WREG(2) = -6240;
                        func_800F64E0(0);
                    } else if (CHECK_BTN_ALL(input->press.button, BTN_B) && !KaleidoScope_MapSidebarHandleBack(play)) {
                        pauseCtx->mode = 0;
                        pauseCtx->promptChoice = 0;
                        Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
                            gSaveContext.buttonStatus[3] = BTN_DISABLED;
                        gSaveContext.buttonStatus[4] = BTN_ENABLED;
                        gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
                            gSaveContext.buttonStatus[8] = BTN_DISABLED;
                        gSaveContext.hudVisibilityMode = 0;
                        Interface_ChangeHudVisibilityMode(50);
                        pauseCtx->unk_1EC = 0;
                        pauseCtx->state = 7;
                    } else if (IS_RANDO && CHECK_BTN_ALL(input->press.button, BTN_CUP) &&
                               pauseCtx->pageIndex == PAUSE_QUEST) {
                        Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        pauseCtx->randoQuestMode ^= 1;
                    }
                    break;

                case 1:
                    func_808237B4(play, play->state.input);
                    break;

                case 2:
                    pauseCtx->ocarinaStaff = AudioOcarina_GetPlaybackStaff();
                    if (pauseCtx->ocarinaStaff->state == 0) {
                        pauseCtx->unk_1E4 = 4;
                        AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                    }
                    break;

                case 3:
                    KaleidoScope_UpdateItemEquip(play);
                    break;

                case 4:
                    break;

                case 5:
                    pauseCtx->ocarinaStaff = AudioOcarina_GetPlayingStaff();

                    if (CHECK_BTN_ALL(input->press.button, BTN_START)) {
                        AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                        Interface_SetDoAction(play, DO_ACTION_NONE);
                        pauseCtx->state = 0x12;
                        WREG(2) = -6240;
                        func_800F64E0(0);
                        pauseCtx->unk_1E4 = 0;
                        break;
                    } else if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
                        AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                        pauseCtx->unk_1E4 = 0;
                        pauseCtx->mode = 0;
                        pauseCtx->promptChoice = 0;
                        Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
                            gSaveContext.buttonStatus[3] = BTN_DISABLED;
                        gSaveContext.buttonStatus[4] = BTN_ENABLED;
                        gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
                            gSaveContext.buttonStatus[8] = BTN_DISABLED;
                        gSaveContext.hudVisibilityMode = 0;
                        Interface_ChangeHudVisibilityMode(50);
                        pauseCtx->unk_1EC = 0;
                        pauseCtx->state = 7;
                    } else if (pauseCtx->ocarinaStaff->state == pauseCtx->ocarinaSongIdx) {
                        Audio_PlaySfxGeneral(NA_SE_SY_TRE_BOX_APPEAR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        D_8082B258 = 0;
                        D_8082B25C = 30;
                        pauseCtx->unk_1E4 = 6;
                    } else if (pauseCtx->ocarinaStaff->state == 0xFF) {
                        Audio_PlaySfxGeneral(NA_SE_SY_OCARINA_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        D_8082B258 = 4;
                        D_8082B25C = 20;
                        pauseCtx->unk_1E4 = 6;
                    }
                    break;

                case 6:
                    D_8082B25C--;
                    if (D_8082B25C == 0) {
                        pauseCtx->unk_1E4 = D_8082B258;
                        if (pauseCtx->unk_1E4 == 0) {
                            AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                        }
                    }
                    break;

                case 7:
                    break;

                case 8:
                    if (CHECK_BTN_ALL(input->press.button, BTN_START)) {
                        AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                        Interface_SetDoAction(play, DO_ACTION_NONE);
                        pauseCtx->state = 0x12;
                        WREG(2) = -6240;
                        func_800F64E0(0);
                        pauseCtx->unk_1E4 = 0;
                    } else if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
                        AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
                        pauseCtx->unk_1E4 = 0;
                        pauseCtx->mode = 0;
                        pauseCtx->promptChoice = 0;
                        Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                        gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
                            gSaveContext.buttonStatus[3] = BTN_DISABLED;
                        gSaveContext.buttonStatus[4] = BTN_ENABLED;
                        gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
                            gSaveContext.buttonStatus[8] = BTN_DISABLED;
                        gSaveContext.hudVisibilityMode = 0;
                        Interface_ChangeHudVisibilityMode(50);
                        pauseCtx->unk_1EC = 0;
                        pauseCtx->state = 7;
                    }
                    break;

                case 9:
                    break;

                default:
                    pauseCtx->unk_1E4 = 0;
                    break;
            }
            break;

        case 7:
            if (GameInteractor_Should(VB_LOAD_SAVE_MENU, 1, play)) {
                switch (pauseCtx->unk_1EC) {
                    case 0:
                        pauseCtx->unk_204 -= 314.0f / WREG(6);
                        WREG(16) -= WREG(25) / WREG(6);
                        WREG(17) -= WREG(26) / WREG(6);
                        if (pauseCtx->unk_204 <= -628.0f) {
                            pauseCtx->unk_204 = -628.0f;
                            pauseCtx->unk_1EC = 1;
                        }
                        break;

                    case 1:
                        if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
                            if (pauseCtx->promptChoice != 0) {
                                Interface_SetDoAction(play, DO_ACTION_NONE);
                                gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] =
                                    gSaveContext.buttonStatus[2] = gSaveContext.buttonStatus[3] = BTN_ENABLED;
                                gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] =
                                    gSaveContext.buttonStatus[7] = gSaveContext.buttonStatus[8] = BTN_ENABLED;
                                gSaveContext.hudVisibilityMode = 0;
                                Interface_ChangeHudVisibilityMode(50);
                                pauseCtx->unk_1EC = 2;
                                WREG(2) = -6240;
                                YREG(8) = pauseCtx->unk_204;
                                func_800F64E0(0);
                            } else {
                                Audio_PlaySfxGeneral(NA_SE_SY_PIECE_OF_HEART, &gSfxDefaultPos, 4,
                                                     &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale,
                                                     &gSfxDefaultReverb);
                                Play_PerformSave(play);
                                pauseCtx->unk_1EC = 4;
                                D_8082B25C = CVarGetInteger(CVAR_ENHANCEMENT("SkipSaveConfirmation"), 0)
                                                 ? 3 /* 0.1 sec */
                                                 : 90 /* 3 secs */;
                            }
                        } else if (CHECK_BTN_ALL(input->press.button, BTN_START) ||
                                   CHECK_BTN_ALL(input->press.button, BTN_B)) {
                            Interface_SetDoAction(play, DO_ACTION_NONE);
                            pauseCtx->unk_1EC = 2;
                            WREG(2) = -6240;
                            YREG(8) = pauseCtx->unk_204;
                            func_800F64E0(0);
                            gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
                                gSaveContext.buttonStatus[3] = BTN_ENABLED;
                            gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
                                gSaveContext.buttonStatus[8] = BTN_ENABLED;
                            gSaveContext.hudVisibilityMode = 0;
                            Interface_ChangeHudVisibilityMode(50);
                        }
                        break;

                    case 4:
                        if (CHECK_BTN_ALL(input->press.button, BTN_B) || CHECK_BTN_ALL(input->press.button, BTN_A) ||
                            CHECK_BTN_ALL(input->press.button, BTN_START) || (--D_8082B25C == 0)) {
                            Interface_SetDoAction(play, DO_ACTION_NONE);
                            gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
                                gSaveContext.buttonStatus[3] = BTN_ENABLED;
                            gSaveContext.buttonStatus[5] = gSaveContext.buttonStatus[6] = gSaveContext.buttonStatus[7] =
                                gSaveContext.buttonStatus[8] = BTN_ENABLED;
                            gSaveContext.hudVisibilityMode = 0;
                            Interface_ChangeHudVisibilityMode(50);
                            pauseCtx->unk_1EC = 5;
                            WREG(2) = -6240;
                            YREG(8) = pauseCtx->unk_204;
                            func_800F64E0(0);
                        }
                        break;

                    case 3:
                    case 6:
                        pauseCtx->unk_204 += 314.0f / WREG(6);
                        WREG(16) += WREG(25) / WREG(6);
                        WREG(17) += WREG(26) / WREG(6);
                        if (pauseCtx->unk_204 >= -314.0f) {
                            pauseCtx->state = 6;
                            pauseCtx->unk_1EC = 0;
                            pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 = 0.0f;
                            pauseCtx->unk_204 = -314.0f;
                        }
                        break;

                    case 2:
                    case 5:
                        if (pauseCtx->unk_204 != (YREG(8) + 160.0f)) {
                            pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 +=
                                160.0f / WREG(6);
                            pauseCtx->unk_204 += 160.0f / WREG(6);
                            pauseCtx->infoPanelOffsetY -= 40 / WREG(6);
                            WREG(16) -= WREG(25) / WREG(6);
                            WREG(17) -= WREG(26) / WREG(6);
                            XREG(5) -= 150 / WREG(6);
                            pauseCtx->alpha -= (u16)(255 / WREG(6));
                            if (pauseCtx->unk_204 == (YREG(8) + 160.0f)) {
                                pauseCtx->alpha = 0;
                            }
                        } else {
                            pauseCtx->debugState = 0;
                            pauseCtx->state = 0x13;
                            pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 = 160.0f;
                            pauseCtx->namedItem = PAUSE_ITEM_NONE;
                            pauseCtx->unk_1E4 = 0;
                            pauseCtx->unk_204 = -434.0f;
                        }
                        break;
                }
            }
            break;

        case 0xA:
            pauseCtx->cursorSlot[PAUSE_MAP] = pauseCtx->cursorPoint[PAUSE_MAP] = pauseCtx->dungeonMapSlot =
                VREG(30) + 3;
            WREG(16) = -175;
            WREG(17) = 155;
            pauseCtx->unk_204 = -434.0f;
            Interface_ChangeHudVisibilityMode(1);

#if 1
            pauseCtx->iconItemSegment = (void*)(((uintptr_t)play->objectCtx.spaceStart + 0x30) & ~0x3F);
            size0 = (uintptr_t)_icon_item_staticSegmentRomEnd - (uintptr_t)_icon_item_staticSegmentRomStart;
            osSyncPrintf("icon_item size0=%x\n", size0);
            DmaMgr_SendRequest1(pauseCtx->iconItemSegment, (uintptr_t)_icon_item_staticSegmentRomStart, size0, __FILE__,
                                __LINE__);

            pauseCtx->iconItem24Segment = (void*)(((uintptr_t)pauseCtx->iconItemSegment + size0 + 0xF) & ~0xF);
            // size = (uintptr_t)_icon_item_24_staticSegmentRomEnd - (uintptr_t)_icon_item_24_staticSegmentRomStart;
            osSyncPrintf("icon_item24 size=%x\n", size);
            // DmaMgr_SendRequest1(pauseCtx->iconItem24Segment, (uintptr_t)_icon_item_24_staticSegmentRomStart, size,
            //__FILE__, __LINE__);

            pauseCtx->iconItemAltSegment = (void*)(((uintptr_t)pauseCtx->iconItem24Segment + size + 0xF) & ~0xF);
            // size2 = (uintptr_t)_icon_item_gameover_staticSegmentRomEnd -
            // (uintptr_t)_icon_item_gameover_staticSegmentRomStart; osSyncPrintf("icon_item_dungeon
            // gameover-size2=%x\n", size2); DmaMgr_SendRequest1(pauseCtx->iconItemAltSegment,
            // (uintptr_t)_icon_item_gameover_staticSegmentRomStart, size2,
            //__FILE__, __LINE__);

            pauseCtx->iconItemLangSegment = (void*)(((uintptr_t)pauseCtx->iconItemAltSegment + size2 + 0xF) & ~0xF);

            /*
            if (gSaveContext.language == LANGUAGE_ENG) {
                size = (uintptr_t)_icon_item_nes_staticSegmentRomEnd - (uintptr_t)_icon_item_nes_staticSegmentRomStart;
                osSyncPrintf("icon_item_dungeon dungeon-size=%x\n", size);
                DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment, (uintptr_t)_icon_item_nes_staticSegmentRomStart,
            size,
                                    __FILE__, __LINE__);
            } else if (gSaveContext.language == LANGUAGE_GER) {
                size = (uintptr_t)_icon_item_ger_staticSegmentRomEnd - (uintptr_t)_icon_item_ger_staticSegmentRomStart;
                osSyncPrintf("icon_item_dungeon dungeon-size=%x\n", size);
                DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment, (uintptr_t)_icon_item_ger_staticSegmentRomStart,
            size,
                                    __FILE__, __LINE__);
            } else {
                size = (uintptr_t)_icon_item_fra_staticSegmentRomEnd - (uintptr_t)_icon_item_fra_staticSegmentRomStart;
                osSyncPrintf("icon_item_dungeon dungeon-size=%x\n", size);
                DmaMgr_SendRequest1(pauseCtx->iconItemLangSegment, (uintptr_t)_icon_item_fra_staticSegmentRomStart,
            size,
                                    __FILE__, __LINE__);
            }
            */
#endif

            D_8082AB8C = 255;
            D_8082AB90 = 130;
            D_8082AB94 = 0;
            D_8082AB98 = 0;
            D_8082AB9C = 30;
            D_8082ABA0 = 0;
            D_8082ABA4 = 0;
            D_8082B260 = 30;
            VREG(88) = 98;
            pauseCtx->promptChoice = 0;
            pauseCtx->state++;
            break;

        case 0xB:
            stepR = ABS(D_8082AB8C - 30) / D_8082B260;
            stepG = ABS(D_8082AB90) / D_8082B260;
            stepB = ABS(D_8082AB94) / D_8082B260;
            stepA = ABS(D_8082AB98 - 255) / D_8082B260;
            if (D_8082AB8C >= 30) {
                D_8082AB8C -= stepR;
            } else {
                D_8082AB8C += stepR;
            }
            if (D_8082AB90 >= 0) {
                D_8082AB90 -= stepG;
            } else {
                D_8082AB90 += stepG;
            }
            if (D_8082AB94 >= 0) {
                D_8082AB94 -= stepB;
            } else {
                D_8082AB94 += stepB;
            }
            if (D_8082AB98 >= 255) {
                D_8082AB98 -= stepA;
            } else {
                D_8082AB98 += stepA;
            }

            stepR = ABS(D_8082AB9C - 255) / D_8082B260;
            stepG = ABS(D_8082ABA0 - 130) / D_8082B260;
            stepB = ABS(D_8082ABA4) / D_8082B260;
            if (D_8082AB9C >= 255) {
                D_8082AB9C -= stepR;
            } else {
                D_8082AB9C += stepR;
            }
            if (D_8082ABA0 >= 130) {
                D_8082ABA0 -= stepG;
            } else {
                D_8082ABA0 += stepG;
            }
            if (D_8082ABA4 >= 0) {
                D_8082ABA4 -= stepB;
            } else {
                D_8082ABA4 += stepB;
            }

            D_8082B260--;
            if (D_8082B260 == 0) {
                D_8082AB8C = 30;
                D_8082AB90 = 0;
                D_8082AB94 = 0;
                D_8082AB98 = 255;

                D_8082AB9C = 255;
                D_8082ABA0 = 130;
                D_8082ABA4 = 0;

                pauseCtx->state++;
                D_8082B260 = 40;
            }
            break;

        case 0xC:
            D_8082B260--;
            if (D_8082B260 == 0) {
                pauseCtx->state = 0xD;
            }
            break;

        case 0xD:
            pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 = pauseCtx->unk_204 -=
                160.0f / WREG(6);
            pauseCtx->infoPanelOffsetY += 40 / WREG(6);
            interfaceCtx->startAlpha += 255 / WREG(6);
            VREG(88) -= 3;
            WREG(16) += WREG(25) / WREG(6);
            WREG(17) += WREG(26) / WREG(6);
            XREG(5) += 150 / WREG(6);
            pauseCtx->alpha += (u16)(255 / (WREG(6) + WREG(4)));
            if (pauseCtx->unk_204 < -628.0f) {
                pauseCtx->unk_204 = -628.0f;
                interfaceCtx->startAlpha = 255;
                VREG(88) = 66;
                WREG(2) = 0;
                pauseCtx->alpha = 255;
                if (GameInteractor_Should(VB_TRANSITION_TO_SAVE_SCREEN_ON_DEATH, true, pauseCtx)) {
                    pauseCtx->state = 0xE;
                }
                gSaveContext.deaths++;
                if (gSaveContext.deaths > 999) {
                    gSaveContext.deaths = 999;
                }
            }
            osSyncPrintf("kscope->angle_s = %f\n", pauseCtx->unk_204);
            break;

        case 0xE:
            if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
                if (pauseCtx->promptChoice != 0) {
                    pauseCtx->promptChoice = 0;
                    Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                    pauseCtx->state = 0x10;
                    gameOverCtx->state++;
                } else {
                    Audio_PlaySfxGeneral(NA_SE_SY_PIECE_OF_HEART, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                    pauseCtx->promptChoice = 0;
                    Play_SaveSceneFlags(play);
                    gSaveContext.savedSceneNum = play->sceneNum;
                    Save_SaveFile();
                    pauseCtx->state = 0xF;
                    D_8082B25C =
                        CVarGetInteger(CVAR_ENHANCEMENT("SkipSaveConfirmation"), 0) ? 3 /* 0.1 sec */ : 90 /* 3 secs */;
                }
            }
            break;

        case 0xF:
            D_8082B25C--;
            if (D_8082B25C == 0) {
                pauseCtx->state = 0x10;
                gameOverCtx->state++;
            } else if ((D_8082B25C <= 80) &&
                       (CHECK_BTN_ALL(input->press.button, BTN_A) || CHECK_BTN_ALL(input->press.button, BTN_START))) {
                pauseCtx->state = 0x10;
                gameOverCtx->state++;
                func_800F64E0(0);
            }
            break;

        case 0x10:
            if (CHECK_BTN_ALL(input->press.button, BTN_A) || CHECK_BTN_ALL(input->press.button, BTN_START)) {
                if (pauseCtx->promptChoice == 0 && GameInteractor_Should(VB_BE_ABLE_TO_SAVE, true)) {
                    Audio_PlaySfxGeneral(NA_SE_SY_PIECE_OF_HEART, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                    Play_SaveSceneFlags(play);

                    switch (gSaveContext.entranceIndex) {
                        case ENTR_DEKU_TREE_ENTRANCE:
                        case ENTR_DODONGOS_CAVERN_ENTRANCE:
                        case ENTR_JABU_JABU_ENTRANCE:
                        case ENTR_FOREST_TEMPLE_ENTRANCE:
                        case ENTR_FIRE_TEMPLE_ENTRANCE:
                        case ENTR_WATER_TEMPLE_ENTRANCE:
                        case ENTR_SPIRIT_TEMPLE_ENTRANCE:
                        case ENTR_SHADOW_TEMPLE_ENTRANCE:
                        case ENTR_GANONS_TOWER_0:
                        case ENTR_GERUDO_TRAINING_GROUND_ENTRANCE:
                        case ENTR_ICE_CAVERN_ENTRANCE:
                        case ENTR_THIEVES_HIDEOUT_0:
                        case ENTR_BOTTOM_OF_THE_WELL_ENTRANCE:
                        case ENTR_INSIDE_GANONS_CASTLE_ENTRANCE:
                        case ENTR_GANONS_TOWER_COLLAPSE_INTERIOR_0:
                            break;
                        case ENTR_DEKU_TREE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_DEKU_TREE_ENTRANCE;
                            break;
                        case ENTR_DODONGOS_CAVERN_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_DODONGOS_CAVERN_ENTRANCE;
                            break;
                        case ENTR_JABU_JABU_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_JABU_JABU_ENTRANCE;
                            break;
                        case ENTR_FOREST_TEMPLE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_FOREST_TEMPLE_ENTRANCE;
                            break;
                        case ENTR_FIRE_TEMPLE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_FIRE_TEMPLE_ENTRANCE;
                            break;
                        case ENTR_WATER_TEMPLE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_WATER_TEMPLE_ENTRANCE;
                            break;
                        case ENTR_SPIRIT_TEMPLE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_SPIRIT_TEMPLE_ENTRANCE;
                            break;
                        case ENTR_SHADOW_TEMPLE_BOSS_ENTRANCE:
                            gSaveContext.entranceIndex = ENTR_SHADOW_TEMPLE_ENTRANCE;
                            break;
                        case ENTR_GANONDORF_BOSS_0:
                            gSaveContext.entranceIndex = ENTR_GANONS_TOWER_0;
                            break;
                    }
                } else {
                    Audio_PlaySfxGeneral(NA_SE_SY_DECIDE, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                         &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
                }

                pauseCtx->state = 0x11;
            }
            break;

        case 0x11:
            if (interfaceCtx->unk_244 != 255) {
                interfaceCtx->unk_244 += 10;
                if (interfaceCtx->unk_244 >= 255) {
                    interfaceCtx->unk_244 = 255;
                    pauseCtx->state = 0;
                    R_UPDATE_RATE = 3;
                    R_PAUSE_MENU_MODE = 0;
                    func_800981B8(&play->objectCtx);
                    func_800418D0(&play->colCtx, play);
                    if (pauseCtx->promptChoice == 0 && GameInteractor_Should(VB_BE_ABLE_TO_SAVE, true)) {
                        Play_TriggerRespawn(play);
                        gSaveContext.respawnFlag = -2;
                        // Reset frame counter to prevent autosave on respawn
                        play->gameplayFrames = 0;
                        gSaveContext.nextTransitionType = TRANS_TYPE_FADE_BLACK;
                        gSaveContext.health = CVarGetInteger(CVAR_ENHANCEMENT("FullHealthSpawn"), 0)
                                                  ? gSaveContext.healthCapacity
                                                  : STARTING_HEALTH;
                        Audio_QueueSeqCmd(0xF << 28 | SEQ_PLAYER_BGM_MAIN << 24 | 0xA);
                        gSaveContext.healthAccumulator = 0;
                        gSaveContext.magicState = MAGIC_STATE_IDLE;
                        gSaveContext.prevMagicState = MAGIC_STATE_IDLE;
                        osSyncPrintf(VT_FGCOL(YELLOW));
                        osSyncPrintf("MAGIC_NOW=%d ", gSaveContext.magic);
                        osSyncPrintf("Z_MAGIC_NOW_NOW=%d   →  ", gSaveContext.magicFillTarget);
                        gSaveContext.magicCapacity = 0;
                        gSaveContext.magicFillTarget = gSaveContext.magic;
                        gSaveContext.magicLevel = gSaveContext.magic = 0;
                        osSyncPrintf("MAGIC_NOW=%d ", gSaveContext.magic);
                        osSyncPrintf("Z_MAGIC_NOW_NOW=%d\n", gSaveContext.magicFillTarget);
                        osSyncPrintf(VT_RST);
                    } else {
                        play->state.running = 0;
                        SET_NEXT_GAMESTATE(&play->state, Opening_Init, OpeningContext);
                        GameInteractor_ExecuteOnExitGame(gSaveContext.fileNum);
                    }
                }
            }
            break;

        case 0x12:
            if (pauseCtx->unk_1F4 != 160.0f) {
                pauseCtx->unk_1F4 = pauseCtx->unk_1F8 = pauseCtx->unk_1FC = pauseCtx->unk_200 += 160.0f / WREG(6);
                pauseCtx->infoPanelOffsetY -= 40 / WREG(6);
                interfaceCtx->startAlpha -= 255 / WREG(6);
                WREG(16) -= WREG(25) / WREG(6);
                WREG(17) -= WREG(26) / WREG(6);
                XREG(5) -= 150 / WREG(6);
                pauseCtx->alpha -= (u16)(255 / WREG(6));
                if (pauseCtx->unk_1F4 == 160.0f) {
                    pauseCtx->alpha = 0;
                }
            } else {
                pauseCtx->debugState = 0;
                pauseCtx->state = 0x13;
                pauseCtx->unk_200 = 160.0f;
                pauseCtx->unk_1FC = 160.0f;
                pauseCtx->unk_1F8 = 160.0f;
                pauseCtx->unk_1F4 = 160.0f;
                pauseCtx->namedItem = PAUSE_ITEM_NONE;
                play->interfaceCtx.startAlpha = 0;
            }
            break;

        case 0x13:
            if (!GameInteractor_Should(VB_KALEIDO_UNPAUSE_CLOSE, true)) {
                break;
            }

            pauseCtx->state = 0;
            R_UPDATE_RATE = 3;
            R_PAUSE_MENU_MODE = 0;

            CVarSetInteger(CVAR_GENERAL("PauseMenuAnimatedLinkTriforce"), 0);

            func_800981B8(&play->objectCtx);
            func_800418D0(&play->colCtx, play);

            switch (play->sceneNum) {
                case SCENE_DEKU_TREE:
                case SCENE_DODONGOS_CAVERN:
                case SCENE_JABU_JABU:
                case SCENE_FOREST_TEMPLE:
                case SCENE_FIRE_TEMPLE:
                case SCENE_WATER_TEMPLE:
                case SCENE_SPIRIT_TEMPLE:
                case SCENE_SHADOW_TEMPLE:
                case SCENE_BOTTOM_OF_THE_WELL:
                case SCENE_ICE_CAVERN:
                case SCENE_DEKU_TREE_BOSS:
                case SCENE_DODONGOS_CAVERN_BOSS:
                case SCENE_JABU_JABU_BOSS:
                case SCENE_FOREST_TEMPLE_BOSS:
                case SCENE_FIRE_TEMPLE_BOSS:
                case SCENE_WATER_TEMPLE_BOSS:
                case SCENE_SPIRIT_TEMPLE_BOSS:
                case SCENE_SHADOW_TEMPLE_BOSS:
                    Map_InitData(play, play->interfaceCtx.mapRoomNum);
                    break;
            }

            for (int buttonIndex = 0; buttonIndex < ARRAY_COUNT(gSaveContext.buttonStatus); buttonIndex++) {
                gSaveContext.buttonStatus[buttonIndex] = sButtonStatusSave[buttonIndex];
            }

            // Used to clear swordless temp B after unpause so minigame/epona handling restarts
            GameInteractor_Should(VB_TEMP_B_RESTORE_SWORDLESS, true);

            interfaceCtx->unk_1FA = interfaceCtx->unk_1FC = 0;
            osSyncPrintf(VT_FGCOL(YELLOW));
            osSyncPrintf("i=%d  LAST_TIME_TYPE=%d\n", i, gSaveContext.prevHudVisibilityMode);
            gSaveContext.hudVisibilityMode = 0;
            Interface_ChangeHudVisibilityMode(gSaveContext.prevHudVisibilityMode);
            player->talkActor = NULL;
            Player_SetEquipmentData(play, player);
            osSyncPrintf(VT_RST);
            break;
    }

    GameInteractor_ExecuteOnKaleidoscopeUpdate(sInDungeonScene);
}
