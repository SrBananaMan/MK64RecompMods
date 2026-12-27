#include "modding.h"

#include "common_structs.h"
#include "defines.h"
#include "course.h"
#include "sounds.h"
#include "code_800029B0.h"
#include "main.h"
#include "menu_items.h"
#include "menus.h"
#include "spawn_players.h"
#include "racing/race_logic.h"
#include "audio/external.h"

RECOMP_PATCH void render_pause_grand_prix(MenuItem* arg0) {
    s32 temp_t0;
    s32 temp_v1;
    s32 temp_s0;
    s32 temp_s1;
    s32 temp_t3;
    s32 temp_t4;
    s32 var_s0;
    Unk_D_800E70A0* temp_s3;
    struct UnkStruct_800DC5EC* temp_v0;
    f32 one = 1.0f;

    temp_v0 = &D_8015F480[gIsGamePaused - 1];
    temp_v1 = temp_v0->screenStartX;
    temp_t0 = temp_v0->screenStartY;
    temp_t3 = temp_v0->screenWidth / 2;
    temp_t4 = temp_v0->screenHeight / 2;
    gDisplayListHead = draw_box(gDisplayListHead, temp_v1 - temp_t3, temp_t0 - temp_t4, temp_v1 + temp_t3,
                                temp_t0 + temp_t4, 0, 0, 0, 140);
    temp_s3 = &D_800E85C0[(gScreenModeSelection * 4) + (gIsGamePaused - 1)];
    temp_s0 = ((get_string_width(gCupNames[gCupSelection]) * one) + 10.0f) / 2;
    temp_s1 = ((get_string_width(D_800E76CC[gCCSelection]) * one) + 10.0f) / 2;
    set_text_color(TEXT_YELLOW);
    print_text1_center_mode_1(160 - temp_s1, temp_s3->row - 50, gCupNames[gCupSelection], 0, 1.0f, 1.0f);
    set_text_color(TEXT_YELLOW);
    print_text1_center_mode_1(160 + temp_s0, temp_s3->row - 50, D_800E76CC[gCCSelection], 0, 1.0f, 1.0f);
    set_text_color(TEXT_YELLOW);
    print_text1_center_mode_1(160, temp_s3->row - 30,
                              gCourseNamesDup[gCupCourseOrder[gCupSelection][gCourseIndexInCup]], 0, 1.0f, 1.0f);
    //@recomp Add Restart Race.
    // for (var_s0 = 0; var_s0 < 2; var_s0++) {
    for (var_s0 = 0; var_s0 < 3; var_s0++) {
        text_rainbow_effect(arg0->state - 31, var_s0, TEXT_YELLOW);
        // print_text_mode_1(temp_s3->column, temp_s3->row + (var_s0 * 13), gTextPauseButton[var_s0 * 4], 0, 0.75f, 0.75f);
        print_text_mode_1(temp_s3->column, temp_s3->row + (var_s0 * 13),
                          var_s0 == 1 ? "RESTART RACE" : gTextPauseButton[var_s0 * 2], 0, 0.75f, 0.75f);
    }
}

RECOMP_PATCH void render_pause_menu_versus(MenuItem* arg0) {
    s16 temp_t0;
    s16 temp_v1;
    s32 temp_t3;
    s32 temp_t4;
    s32 var_s0;
    // s32 var_s1;
    Unk_D_800E70A0* temp_s3;
    struct UnkStruct_800DC5EC* temp_v0;

    temp_v0 = &D_8015F480[gIsGamePaused - 1];
    temp_v1 = temp_v0->screenStartX;
    temp_t0 = temp_v0->screenStartY;
    temp_t3 = temp_v0->screenWidth / 2;
    temp_t4 = temp_v0->screenHeight / 2;
    gDisplayListHead = draw_box(gDisplayListHead, temp_v1 - temp_t3, temp_t0 - temp_t4, temp_v1 + temp_t3,
                                temp_t0 + temp_t4, 0, 0, 0, 0x0000008C);
    temp_s3 = &D_800E8540[(gScreenModeSelection * 4) + (gIsGamePaused - 1)];
    //@recomp Add Restart Race.
    // for (var_s0 = 0; var_s0 < 4; var_s0++) {
    for (var_s0 = 0; var_s0 < 5; var_s0++) {
        // if (var_s0 > 0) {
        //     var_s1 = var_s0 + 1;
        // } else {
        //     var_s1 = var_s0;
        // }
        text_rainbow_effect(arg0->state - 0x15, var_s0, TEXT_YELLOW);
        // print_text_mode_1(temp_s3->column - 2, temp_s3->row + (13 * var_s0), gTextPauseButton[var_s1], 0, 0.75f, 0.75f);
        print_text_mode_1(temp_s3->column - 2, temp_s3->row + (13 * var_s0),
                          var_s0 == 1 ? "RESTART RACE" : gTextPauseButton[var_s0], 0, 0.75f, 0.75f);
    }
}

#ifdef VERSION_EU
#define FUNC_800ADF48DEF 70
#else
#define FUNC_800ADF48DEF 60
#endif
RECOMP_PATCH void func_800ADF48(MenuItem* arg0) {
    UNUSED s32 stackPadding;
    struct Controller* controller;

    if (gIsGamePaused != 0) {
        switch (arg0->state) {
            case 0:
                arg0->state = D_800F0B50[gModeSelection];
                break;
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 21:
            case 22:
            case 23:
            case 24:
            //@recomp Extra VS option.
            case 25:
            case 31:
            case 32:
            //@recomp Extra GP option.
            case 33:
            case 41:
            case 42:
            case 43:
            case 44:
                if (is_screen_being_faded() == 0) {
                    controller = &gControllers[gIsGamePaused - 1];
                    if ((controller->buttonPressed | controller->stickPressed) & 0x800) {
                        if (D_800F0B50[gModeSelection] < arg0->state) {
                            arg0->state--;
                            play_sound2(SOUND_MENU_CURSOR_MOVE);
                            if (arg0->paramf < 4.2) {
                                arg0->paramf += 4.0;
                            }
                            arg0->subState = -1;
                        }
                    }
                    if ((controller->buttonPressed | controller->stickPressed) & 0x400) {
                        //@recomp Extend GP/VS selection.
                        // if (arg0->state < D_800F0B54[gModeSelection]) {
                        if (arg0->state < D_800F0B54[gModeSelection] + (gModeSelection == GRAND_PRIX || gModeSelection == VERSUS)) {
                            arg0->state++;
                            play_sound2(SOUND_MENU_CURSOR_MOVE);
                            if (arg0->paramf < 4.2) {
                                arg0->paramf += 4.0;
                            }
                            arg0->subState = 1;
                        }
                    }
                    if (controller->buttonPressed & B_BUTTON) {
                        if (arg0->state != D_800F0B50[gModeSelection]) {
                            arg0->state = D_800F0B50[gModeSelection];
                            play_sound2(SOUND_MENU_GO_BACK);
                            return;
                        }
                    }
                    if (controller->buttonPressed & (START_BUTTON | A_BUTTON)) {
                        if (arg0->state == D_800F0B50[gModeSelection]) {
                            arg0->state = 0;
                            gIsGamePaused = 0;
                            func_8028DF38();
                            func_800C9F90(0U);
                        } else {
                            func_8009DFE0(30);
                            play_sound2(SOUND_ACTION_CONTINUE_UNKNOWN);
                            func_800CA330(FUNC_800ADF48DEF);
                            if (arg0->paramf < 4.2) {
                                arg0->paramf += 4.0;
                            }
                        }
                    }
                }
                break;
            default:
                break;
        }
    } else {
        arg0->state = 0;
    }
}

//@recomp Save VS places before racing.
static u8 vs_standings[23];

RECOMP_HOOK_RETURN("setup_race") void save_vs_standings(void) {
    s32 i;

    if (gModeSelection == VERSUS) {
        for (i = 0; i < 23; i++) {
            vs_standings[i] = gNmiUnknown1[i];
        }
    }
}

//@recomp Reuse the retry transition.
RECOMP_HOOK("func_8009CE64") void restart_race_on_fade(s32 screen) {
    MenuItem* item;
    s32 i;

    if (screen != 4 || gGamestate != RACING || gIsGamePaused == 0 || D_8018E7AC[4] != 2) {
        return;
    }

    item = find_menu_items(MENU_ITEM_PAUSE);
    if (item == NULL) {
        return;
    }

    if ((gModeSelection == GRAND_PRIX && item->state == 32) ||
        (gModeSelection == VERSUS && item->state == 22)) {
        D_80150120 = 0;
        if (gModeSelection == GRAND_PRIX) {
            //@recomp Restore the starting positions.
            for (i = 0; i < NUM_PLAYERS; i++) {
                gGPCurrentRaceRankByPlayerId[i] = D_80165270[i];
            }
            if (gPlayerCountSelection1 == 1) {
                D_8016556E = 1;
            }
        } else {
            //@recomp Restore vs mode standngs to what they were.
            for (i = 0; i < 23; i++) {
                gNmiUnknown1[i] = vs_standings[i];
            }
        }
        item->state = 12;
    } else if ((gModeSelection == GRAND_PRIX && item->state == 33) ||
               (gModeSelection == VERSUS && item->state >= 23 && item->state <= 25)) {
        //@recomp Restore vanilla action states.
        item->state--;
    }
}
