#include "modding.h"
#include "recompconfig.h"

#include "common_structs.h"
#include "defines.h"
#include "main.h"
#include "code_80057C60.h"
#include "racing/math_util.h"
#include "racing/memory.h"

// Item curve addresses.
#define common_grand_prix_human_item_curve 0x0D008150
#define common_grand_prix_kart_ai_item_curve 0x0D008470
#define common_versus_2_player_item_curve 0x0D008790
#define common_versus_3_player_item_curve 0x0D008858
#define common_versus_4_player_item_curve 0x0D008984
#define common_battle_item_curve 0x0D008B14

// Configuration from recomp config.
static const char* const item_config[] = {
    [ITEM_BANANA] = "banana",
    [ITEM_BANANA_BUNCH] = "banana_bunch",
    [ITEM_GREEN_SHELL] = "green_shell",
    [ITEM_TRIPLE_GREEN_SHELL] = "triple_green_shell",
    [ITEM_RED_SHELL] = "red_shell",
    [ITEM_TRIPLE_RED_SHELL] = "triple_red_shell",
    [ITEM_BLUE_SPINY_SHELL] = "blue_shell",
    [ITEM_THUNDERBOLT] = "lightning",
    [ITEM_FAKE_ITEM_BOX] = "fake_item_box",
    [ITEM_STAR] = "star",
    [ITEM_BOO] = "boo",
    [ITEM_MUSHROOM] = "mushroom",
    [ITEM_DOUBLE_MUSHROOM] = "double_mushroom",
    [ITEM_TRIPLE_MUSHROOM] = "triple_mushroom",
    [ITEM_SUPER_MUSHROOM] = "golden_mushroom",
};

//@recomp Patched to use weighted random selection.
RECOMP_PATCH u8 gen_random_item(s16 rank, s16 isCpu) {
    u16 rand = random_int(100);
    u8* curve;
    u8 randomItem;
    u8* rankCurve;
    s32 curveCount = NUM_PLAYERS;
    u16 weights[ITEM_SUPER_MUSHROOM + 1] = { 0 };
    u32 totalWeight = 0;
    s32 changed = 0;
    s32 i;
    s32 j;
    s32 weight;
    u32 roll;

    sRandomItemIndex = ((u32) rand + (sRandomItemIndex + gControllerRandom) + gRaceFrameCounter) % 100U;

    //@recomp Apply the curves.
    if (gModeSelection == VERSUS) {
        switch (gPlayerCountSelection1) {
            case TWO_PLAYERS_SELECTED:
                curve = segmented_to_virtual((void*) common_versus_2_player_item_curve);
                break;
            case THREE_PLAYERS_SELECTED:
                curve = segmented_to_virtual((void*) common_versus_3_player_item_curve);
                break;
            case FOUR_PLAYERS_SELECTED:
                curve = segmented_to_virtual((void*) common_versus_4_player_item_curve);
                break;
            default:
                return ITEM_NONE;
        }
        curveCount = gPlayerCountSelection1;
        // randomItem = *((rank * 100) + curve + sRandomItemIndex);

    } else if (gModeSelection == BATTLE) {
        curve = segmented_to_virtual((void*) common_battle_item_curve);
        curveCount = 1;
        rank = 0;
        // randomItem = curve[sRandomItemIndex];
    } else {
        if (isCpu == 0) {
            curve = segmented_to_virtual((void*) common_grand_prix_human_item_curve);
        } else {
            curve = segmented_to_virtual((void*) common_grand_prix_kart_ai_item_curve);
        }
        // randomItem = *((rank * 100) + curve + sRandomItemIndex);
    }

    //@recomp Read the rank weights.
    if (rank < 0 || rank >= curveCount) {
        return ITEM_NONE;
    }
    rankCurve = curve + rank * 100;
    randomItem = rankCurve[sRandomItemIndex];

    if (gDemoMode) {
        return randomItem;
    }

    for (i = 0; i < 100; i++) {
        if (rankCurve[i] <= ITEM_SUPER_MUSHROOM) {
            weights[rankCurve[i]]++;
        }
    }

    //@recomp Apply custom item weights.
    for (i = ITEM_BANANA; i <= ITEM_SUPER_MUSHROOM; i++) {
        weight = (s32) recomp_get_config_double(item_config[i]);
        if (weight < 0 || weight > 100 || weights[i] == weight) {
            continue;
        }

        if (weight > 0 && (gModeSelection == BATTLE || isCpu)) {
            for (j = 0; j < curveCount * 100 && curve[j] != i; j++) {}
            if (j == curveCount * 100) {
                continue;
            }
        }

        weights[i] = weight;
        changed = 1;
    }

    if (!changed) {
        return randomItem;
    }

    for (i = ITEM_NONE; i <= ITEM_SUPER_MUSHROOM; i++) {
        totalWeight += weights[i];
    }

    //@recomp Select an item by its relative weight.
    if (totalWeight > 0) {
        roll = ((u32) random_u16() * totalWeight) >> 16;
        for (i = ITEM_NONE; i <= ITEM_SUPER_MUSHROOM; i++) {
            if (roll < weights[i]) {
                return i;
            }
            roll -= weights[i];
        }
    }

    return ITEM_NONE;
}
