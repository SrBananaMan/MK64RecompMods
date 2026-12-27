#include "modding.h"
#include "recompconfig.h"

#include "common_structs.h"
#include "defines.h"
#include "mk64.h"
#include "course.h"
#include "main.h"
#include "code_800029B0.h"
#include "code_80057C60.h"
#include "render_objects.h"
#include "update_objects.h"
#include "waypoints.h"
#include "audio/external.h"
#include "sounds.h"

// Textures needed for the hud. 
#define common_texture_hud_123 ((u8*) 0x0D00AB58)
// Use digits textures from race timer.
#define common_texture_hud_normal_digit ((u8*) 0x0D00C558)
#define D_0D008108 ((Gfx*) 0x0D008108)
#define D_0D007EF8 ((Gfx*) 0x0D007EF8)
#define D_0D007EB8 ((Gfx*) 0x0D007EB8)

extern s32 gLapCountByPlayerId[];
extern s32 gGPCurrentRaceRankByPlayerId[];
extern f32 gLapCompletionPercentByPlayerId[];
extern f32 gCourseCompletionPercentByPlayerId[];
extern void func_8004BA98(s32, s32, s32, s32, s32, s32, s32);

static s32 lap_count = 3;
// Offset the lap count negatively so it works with the 3 lap system.
static s32 lap_offset;
static s32 completed_laps[4];
static s32 hud_player_id;
// Keep track of values.
static s32 ai_player_id = -1;
static s32 ai_saved_lap;
static s32 simplified_lap_player = -1;
static s32 timer_player = -1;
static s16 saved_split_x[3];
static s32 afterimage_player = -1;
static u8 saved_afterimage1;
static u8 saved_afterimage2;

// Reset configuration.
RECOMP_HOOK("setup_race") void reset_lap_count(void) {
    lap_count = 3;
    lap_offset = 0;
}

// Apply lap count selection.
RECOMP_HOOK_RETURN("setup_race") void select_lap_count(void) {
    s32 i;

    lap_count = 3;
    if (gGamestate == RACING && !gDemoMode && (gModeSelection == GRAND_PRIX || gModeSelection == VERSUS)) {
        lap_count = (s32) recomp_get_config_u32("lap_count");

        if (lap_count < 1 || lap_count > 9) {
            lap_count = 3;
        }
    }

    //@recomp Keep the original finish lap at 3.
    lap_offset = 3 - lap_count;
    for (i = 0; i < NUM_PLAYERS; i++) {
        gLapCountByPlayerId[i] += lap_offset;
        gPlayers[i].lapCount += lap_offset;
    }
    for (i = 0; i < 4; i++) {
        completed_laps[i] = 0;
    }
}

RECOMP_PATCH void func_80008F38(s32 playerId) {
    f32 temp_f0;
    //@recomp Calculate progress from the actual lap.
    s32 lap = gLapCountByPlayerId[playerId] - (gGamestate == RACING ? lap_offset : 0);

    // D_80164450[playerId] = (gLapCountByPlayerId[playerId] * gWaypointCountByPathIndex[0]) + sSomeNearestWaypoint;
    D_80164450[playerId] = (lap * gWaypointCountByPathIndex[0]) + sSomeNearestWaypoint;
    temp_f0 =
        (f32) gNearestWaypointByPlayerId[playerId] / (f32) gWaypointCountByPathIndex[gPathIndexByPlayerId[playerId]];
    gLapCompletionPercentByPlayerId[playerId] = temp_f0;
    gCourseCompletionPercentByPlayerId[playerId] = temp_f0;
    // gCourseCompletionPercentByPlayerId[playerId] += gLapCountByPlayerId[playerId];
    gCourseCompletionPercentByPlayerId[playerId] += lap;
}

//@recomp Keep cpu speed checks valid before the last three laps.
RECOMP_HOOK("func_80008424") void adjust_ai_lap(s32 playerId) {
    if (gGamestate == RACING && lap_offset != 0) {
        s32 lap = gLapCountByPlayerId[playerId];
        s32 actual = lap - lap_offset;
        ai_player_id = playerId;
        ai_saved_lap = lap;

        if (actual < 0) {
            gLapCountByPlayerId[playerId] = -1;
        } else if (lap < 0) {
            gLapCountByPlayerId[playerId] = 0;
        }
    }
}

RECOMP_HOOK_RETURN("func_80008424") void restore_ai_lap(void) {
    if (ai_player_id >= 0) {
        gLapCountByPlayerId[ai_player_id] = ai_saved_lap;
        ai_player_id = -1;
    }
}

RECOMP_PATCH void func_8005D0FC(s32 playerId) {
    if (gModeSelection != BATTLE) {
        //@recomp Track real laps while retaining the three-slot HUD.
        if (gGamestate == RACING && lap_count != 3 && playerId >= 0 && playerId < 4) {
            hud_player* hud = &playerHUD[playerId];
            s32 lap = gLapCountByPlayerId[playerId] - lap_offset;
            u32 previousTime = hud->timeLastTouchedFinishLine;

            if (!hud->raceCompleteBool && lap > completed_laps[playerId]) {
                completed_laps[playerId] = lap;

                if (lap >= lap_count) {
                    completed_laps[playerId] = lap_count;
                    hud->lapCount = 2;
                    hud->alsoLapCount = 2;
                    hud->lapCompletionTimes[1] = previousTime;
                    func_8005CB60(playerId, 3);
                    return;
                }

                if (lap == lap_count - 1) {
                    hud->lapCount = 1;
                    hud->alsoLapCount = 1;
                    hud->lapCompletionTimes[0] = previousTime;
                    func_8005CB60(playerId, 2);
                    return;
                }

                if (lap == 1) {
                    func_8005CB60(playerId, 1);
                    return;
                }

                hud->timeLastTouchedFinishLine = gTimePlayerLastTouchedFinishLine[playerId] * 100.0f;
                hud->someTimer1 = hud->timeLastTouchedFinishLine - previousTime;
                hud->blinkTimer = 0x003C;
                func_800C9060(playerId, SOUND_ARG_LOAD(0x19, 0x00, 0xF0, 0x15));
            }

            func_8005CB60(playerId, hud->alsoLapCount);
            return;
        }

        switch (playerId) {
            case PLAYER_ONE:
                func_8005CB60(playerId, gLapCountByPlayerId[PLAYER_ONE]);
                break;
            case PLAYER_TWO:
                func_8005CB60(playerId, gLapCountByPlayerId[PLAYER_TWO]);
                break;
            case PLAYER_THREE:
                func_8005CB60(playerId, gLapCountByPlayerId[PLAYER_THREE]);
                break;
            case PLAYER_FOUR:
                func_8005CB60(playerId, gLapCountByPlayerId[PLAYER_FOUR]);
                break;
        }
    }
}

RECOMP_HOOK("render_hud_2p_horizontal_player_two_horizontal_player_one") void select_lap_hud_one(void) {
    hud_player_id = PLAYER_ONE;
}

RECOMP_HOOK("render_hud_2p_horizontal_player_two") void select_lap_hud_two(void) {
    hud_player_id = PLAYER_TWO;
}

RECOMP_HOOK("render_hud_lap_3p_4p") void select_lap_hud_multi(s32 playerId) {
    hud_player_id = playerId;
}

RECOMP_PATCH void draw_lap_count(s16 lapX, s16 lapY, s8 lap) {
    gSPDisplayList(gDisplayListHead++, D_0D008108);
    gSPDisplayList(gDisplayListHead++, D_0D007EF8);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_THRESHOLD);

    //@recomp Draw the selected total and current lap.
    if (gGamestate == RACING && lap_count != 3) {
        s32 current = completed_laps[hud_player_id] + 1;
        if (current > lap_count) {
            current = lap_count;
        }
        load_texture_block_rgba16_mirror(common_texture_hud_normal_digit, 104, 16);
        func_8004BA98(lapX, lapY - 4, 8, 16, current * 8, 0, 0);
        func_8004BA98(lapX + 16, lapY - 4, 8, 16, lap_count * 8, 0, 0);
        load_texture_block_rgba16_mirror(common_texture_hud_123, 32, 8);
        func_8004BA98(lapX + 8, lapY, 8, 8, 24, 0, 0);
    } else {
        load_texture_block_rgba16_mirror(common_texture_hud_123, 32, 8);
        func_8004BA98(lapX, lapY, 8, 8, lap * 8, 0, 0);
        func_8004BA98(lapX + 8, lapY, 8, 8, 24, 0, 0);
        func_8004BA98(lapX + 16, lapY, 8, 8, 16, 0, 0);
    }
    gSPDisplayList(gDisplayListHead++, D_0D007EB8);
}

RECOMP_HOOK("draw_simplified_lap_count") void select_simplified_lap_hud(s32 playerId) {
    if (gGamestate == RACING && lap_count != 3) {
        simplified_lap_player = playerId;
    }
}

RECOMP_HOOK_RETURN("draw_simplified_lap_count") void clear_simplified_lap_hud(void) {
    simplified_lap_player = -1;
}

RECOMP_PATCH void draw_hud_2d_texture_32x16(s32 x, s32 y, u8* texture) {
    //@recomp Draw custom laps.
    if (simplified_lap_player >= 0 &&
        texture == (u8*) gHudLapTextures[playerHUD[simplified_lap_player].alsoLapCount]) {
        hud_player_id = simplified_lap_player;
        draw_lap_count(x, y + 4, 0);
        return;
    }
    draw_hud_2d_texture(x, y, 32, 16, texture);
}

RECOMP_HOOK("render_hud_timer") void hide_custom_lap_splits(s32 playerId) {
    s32 i;

    //@recomp Hide the three fixed lap hud.
    if (gGamestate == RACING && lap_count != 3) {
        timer_player = playerId;
        for (i = 0; i < 3; i++) {
            saved_split_x[i] = playerHUD[playerId].lapCompletionTimeXs[i];
            playerHUD[playerId].lapCompletionTimeXs[i] = -1000;
        }
    }
}

RECOMP_HOOK_RETURN("render_hud_timer") void restore_lap_splits(void) {
    s32 i;

    if (timer_player >= 0) {
        for (i = 0; i < 3; i++) {
            playerHUD[timer_player].lapCompletionTimeXs[i] = saved_split_x[i];
        }
        timer_player = -1;
    }
}

RECOMP_PATCH s32 func_80050644(u16 arg0, s32* arg1, s32* arg2) {
    s32 var_v0 = 0;
    s32 thing = 0;
    s32 test = gLapCountByPlayerId[arg0];

    //@recomp Use the actual start lap for progress.
    s32 startLap = gGamestate == RACING ? lap_offset : 0;

    if (test < 3) {
        if (gPlayerCountSelection1 == 1) {
            // if (test >= 0) {
            if (test >= startLap) {
                thing = (s32) (gLapCompletionPercentByPlayerId[arg0] * 928);
            }
            if (thing < 0x104) {
                *arg1 = thing;
                *arg2 = 0;
                var_v0 = 1;
            } else if (thing < 0x1D0) {
                *arg1 = 0x00000104;
                *arg2 = thing - 0x104;
                var_v0 = 2;
            } else if (thing < 0x2D4) {
                *arg1 = 0x2D4 - thing;
                *arg2 = 0x000000CC;
                var_v0 = 3;
            } else {
                *arg1 = 0;
                *arg2 = 0x3A0 - thing;
                var_v0 = 4;
            }
        } else {
            // if (test >= 0) {
            if (test >= startLap) {
                thing = (s32) (gLapCompletionPercentByPlayerId[arg0] * 260);
            }
            *arg1 = thing;
            *arg2 = 0;
        }
    } else if (gPlayerCountSelection1 == 1) {
        *arg1 = 0x00000020;
        *arg2 = (gGPCurrentRaceRankByPlayerId[arg0] * 0x14) + 0x20;
    } else {
        thing = (s32) (gLapCompletionPercentByPlayerId[arg0] * 260);
        *arg1 = thing;
        *arg2 = 0;
    }
    return var_v0;
}

RECOMP_HOOK("func_8004EB38") void hide_lap_afterimages(s32 playerId) {
    //@recomp Hide the original opaque afterimages.
    //@todo Support custom lap counts in HUD after images.
    if (gGamestate == RACING && lap_count != 3) {
        afterimage_player = playerId;
        saved_afterimage1 = playerHUD[playerId].unk_7E;
        saved_afterimage2 = playerHUD[playerId].unk_7F;
        playerHUD[playerId].unk_7E = 0;
        playerHUD[playerId].unk_7F = 0;
    }
}

RECOMP_HOOK_RETURN("func_8004EB38") void restore_lap_afterimages(void) {
    if (afterimage_player >= 0) {
        playerHUD[afterimage_player].unk_7E = saved_afterimage1;
        playerHUD[afterimage_player].unk_7F = saved_afterimage2;
        afterimage_player = -1;
    }
}
