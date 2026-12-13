#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/cvar_prefixes.h"
#include "ItemAssign.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"

// Defined in RemakeControls.cpp / RemakeControlsOverlay.cpp (C linkage)
int RemakeControls_IsEnabled(void);
int RemakeControls_DpadEquipsActive(void);
int RemakeHud_ButtonFamily(void);

// Defined in BombArrows.cpp (C linkage)
unsigned char BombArrows_HandleEquipCommit(PlayState* play, unsigned short targetButtonIndex, unsigned short* item,
                                           unsigned short* slot);

// Defined in z_parameter.c
void Interface_LoadItemIcon1(PlayState* play, unsigned short button);
void Interface_LoadItemIcon2(PlayState* play, unsigned short button);
}

#ifndef AGE_REQ_NONE
#define AGE_REQ_NONE 9
#endif

namespace {

// Display order of the targets per scheme.
const int kRemakeTargets[] = { 0, 4, 5, 6 };          // focus, D-Down, D-Left, D-Right
const int kDpadEquipsTargets[] = { 0, 1, 2, 3, 4, 5, 6 };
const int kVanillaTargets[] = { 0, 1, 2 };

bool RemakeOn() {
    return RemakeControls_IsEnabled() != 0;
}

const int* SchemeTargets(int* count) {
    if (RemakeOn()) {
        *count = (int)ARRAY_COUNT(kRemakeTargets);
        return kRemakeTargets;
    }
    if (RemakeControls_DpadEquipsActive() != 0) {
        *count = (int)ARRAY_COUNT(kDpadEquipsTargets);
        return kDpadEquipsTargets;
    }
    *count = (int)ARRAY_COUNT(kVanillaTargets);
    return kVanillaTargets;
}

void ClearTarget(PlayState* play, int target) {
    gSaveContext.equips.buttonItems[target + 1] = ITEM_NONE;
    gSaveContext.equips.cButtonSlots[target] = SLOT_NONE;
    if (play != nullptr) {
        Interface_LoadItemIcon2(play, (unsigned short)(target + 1));
    }
}

} // namespace

extern "C" int ItemAssign_TargetCount(void) {
    int count = 0;
    SchemeTargets(&count);
    return count;
}

extern "C" int ItemAssign_TargetAt(int index) {
    int count = 0;
    const int* targets = SchemeTargets(&count);
    if (index < 0 || index >= count) {
        return -1;
    }
    return targets[index];
}

extern "C" int ItemAssign_IsTargetActive(int target) {
    int count = 0;
    const int* targets = SchemeTargets(&count);
    for (int i = 0; i < count; i++) {
        if (targets[i] == target) {
            return 1;
        }
    }
    return 0;
}

extern "C" int ItemAssign_IsFocusTarget(int target) {
    return (RemakeOn() && target == 0) ? 1 : 0;
}

extern "C" int ItemAssign_IsPinnedTarget(int target) {
    return (RemakeOn() && target >= 4 && target <= 6) ? 1 : 0;
}

extern "C" const char* ItemAssign_TargetLabel(int target) {
    if (ItemAssign_IsFocusTarget(target)) {
        // The focus item is used with the right trigger of the chosen family.
        switch (RemakeHud_ButtonFamily()) {
            case 1:
                return "R2";
            case 2:
                return "ZR";
            default:
                return "RT";
        }
    }
    switch (target) {
        case 0:
            return "C-Left";
        case 1:
            return "C-Down";
        case 2:
            return "C-Right";
        case 3:
            return "D-Up";
        case 4:
            return "D-Down";
        case 5:
            return "D-Left";
        case 6:
            return "D-Right";
        default:
            return "";
    }
}

extern "C" int ItemAssign_TargetForPress(unsigned int pressButton, int dpadAssignAllowed) {
    if (RemakeOn()) {
        // C-Up is the RT carrier (use focused item); in pause it assigns the focus.
        // C-Left/C-Down/C-Right are carousel/jump carriers and never assign.
        if (dpadAssignAllowed) {
            if (pressButton & BTN_DDOWN) {
                return 4;
            }
            if (pressButton & BTN_DLEFT) {
                return 5;
            }
            if (pressButton & BTN_DRIGHT) {
                return 6;
            }
        }
        if (pressButton & BTN_CUP) {
            return 0;
        }
        return -1;
    }

    if (pressButton & BTN_CLEFT) {
        return 0;
    }
    if (pressButton & BTN_CDOWN) {
        return 1;
    }
    if (pressButton & BTN_CRIGHT) {
        return 2;
    }
    if (dpadAssignAllowed && RemakeControls_DpadEquipsActive() != 0) {
        if (pressButton & BTN_DUP) {
            return 3;
        }
        if (pressButton & BTN_DDOWN) {
            return 4;
        }
        if (pressButton & BTN_DLEFT) {
            return 5;
        }
        if (pressButton & BTN_DRIGHT) {
            return 6;
        }
    }
    return -1;
}

extern "C" int ItemAssign_Validate(int slot, int item) {
    if (item == ITEM_NONE || item == ITEM_SOLD_OUT || slot < 0) {
        return 0;
    }
    if (slot < 24) {
        const int slotReq = gSlotAgeReqs[slot];
        if (slotReq != AGE_REQ_NONE && slotReq != gSaveContext.linkAge) {
            return 0;
        }
        if (item < 0x80) {
            const int itemReq = gItemAgeReqs[item];
            if (itemReq != AGE_REQ_NONE && itemReq != gSaveContext.linkAge) {
                return 0;
            }
        }
        // The slot must not be empty (magic-arrow variants equip from the bow slot).
        if (gSaveContext.inventory.items[slot] == ITEM_NONE && item != ITEM_BOW_ARROW_FIRE &&
            item != ITEM_BOW_ARROW_ICE && item != ITEM_BOW_ARROW_LIGHT) {
            return 0;
        }
    }
    return 1;
}

extern "C" void ItemAssign_NormalizeVariant(int* item, int* slot) {
    if (item == nullptr || slot == nullptr) {
        return;
    }
    int variant = -1;
    if (*item == ITEM_ARROW_FIRE) {
        variant = ITEM_BOW_ARROW_FIRE;
    } else if (*item == ITEM_ARROW_ICE) {
        variant = ITEM_BOW_ARROW_ICE;
    } else if (*item == ITEM_ARROW_LIGHT) {
        variant = ITEM_BOW_ARROW_LIGHT;
    }
    if (variant >= 0) {
        *item = variant;
        if (CVarGetInteger(CVAR_ENHANCEMENT("SeparateArrows"), 0) == 0) {
            *slot = SLOT_BOW;
        }
    }
}

extern "C" int ItemAssign_IsAssigned(int target, int slot, int item) {
    if (target < 0 || target >= 7) {
        return 0;
    }
    int normItem = item;
    int normSlot = slot;
    ItemAssign_NormalizeVariant(&normItem, &normSlot);
    return (gSaveContext.equips.cButtonSlots[target] == normSlot &&
            gSaveContext.equips.buttonItems[target + 1] == normItem)
               ? 1
               : 0;
}

extern "C" int ItemAssign_Assign(PlayState* play, int target, int item, int slot) {
    if (play == nullptr || target < 0 || target >= 7 || !ItemAssign_IsTargetActive(target)) {
        return 0;
    }
    if (!ItemAssign_Validate(slot, item)) {
        return 0;
    }

    int normItem = item;
    int normSlot = slot;
    ItemAssign_NormalizeVariant(&normItem, &normSlot);
    unsigned short commitItem = (unsigned short)normItem;
    unsigned short commitSlot = (unsigned short)normSlot;

    const int targetButton = target + 1;
    const bool bombArrowCommit = BombArrows_HandleEquipCommit(play, (unsigned short)targetButton, &commitItem,
                                                              &commitSlot) != 0;

    if (!bombArrowCommit) {
        if (ItemAssign_IsFocusTarget(target)) {
            // Focus overwrites without swap; a pinned copy of the same item stays.
        } else if (ItemAssign_IsPinnedTarget(target)) {
            // Pinned targets are unique among themselves: move, never swap, and
            // never touch the focus slot.
            for (int other = 4; other <= 6; other++) {
                if (other != target && gSaveContext.equips.cButtonSlots[other] == commitSlot) {
                    ClearTarget(play, other);
                }
            }
            // Plain bow replaces a pinned bow+magic-arrow of the same slot.
            if (commitItem == ITEM_BOW) {
                for (int other = 4; other <= 6; other++) {
                    const int otherItem = gSaveContext.equips.buttonItems[other + 1];
                    if (other != target && otherItem >= ITEM_BOW_ARROW_FIRE && otherItem <= ITEM_BOW_ARROW_LIGHT &&
                        CVarGetInteger(CVAR_ENHANCEMENT("SeparateArrows"), 0) == 0) {
                        ClearTarget(play, other);
                    }
                }
            }
        } else {
            // Classic schemes keep the original swap with the other buttons.
            for (int other = 0; other < 7; other++) {
                if (other == target) {
                    continue;
                }
                const bool sameSlot = gSaveContext.equips.cButtonSlots[other] == commitSlot;
                const bool bowDupe = commitItem == ITEM_BOW &&
                                     gSaveContext.equips.buttonItems[other + 1] >= ITEM_BOW_ARROW_FIRE &&
                                     gSaveContext.equips.buttonItems[other + 1] <= ITEM_BOW_ARROW_LIGHT &&
                                     CVarGetInteger(CVAR_ENHANCEMENT("SeparateArrows"), 0) == 0;
                if (sameSlot || bowDupe) {
                    if (gSaveContext.equips.buttonItems[targetButton] != ITEM_NONE) {
                        gSaveContext.equips.buttonItems[other + 1] = gSaveContext.equips.buttonItems[targetButton];
                        gSaveContext.equips.cButtonSlots[other] = gSaveContext.equips.cButtonSlots[target];
                        Interface_LoadItemIcon2(play, (unsigned short)(other + 1));
                    } else {
                        ClearTarget(play, other);
                    }
                }
            }
        }
    }

    gSaveContext.equips.buttonItems[targetButton] = (u8)commitItem;
    gSaveContext.equips.cButtonSlots[target] = (u8)commitSlot;
    Interface_LoadItemIcon1(play, (unsigned short)targetButton);
    return 1;
}

extern "C" void ItemAssign_Clear(PlayState* play, int target) {
    if (target < 0 || target >= 7) {
        return;
    }
    ClearTarget(play, target);
}
