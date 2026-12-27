#include "modding.h"

#include "common_structs.h"
#include "defines.h"
#include "camera.h"
#include "main.h"
#include "code_800029B0.h"
#include "racing/collision.h"

static Camera saved_cameras[4];
static u8 rearview_active[4];

RECOMP_HOOK("func_80022744") void apply_rearview(void) {
    s32 i;

    if (gGamestate != RACING || gDemoMode || gIsGamePaused) {
        return;
    }

    for (i = 0; i < gPlayerCountSelection1 && i < 4; i++) {
        Camera* camera = &cameras[i];
        Player* player = &gPlayers[i];

        if (!(gControllers[i].button & L_CBUTTONS) ||
            !(player->type & PLAYER_EXISTS) || !(player->type & PLAYER_HUMAN) ||
            (player->type & (PLAYER_CINEMATIC_MODE | PLAYER_KART_AI | PLAYER_START_SEQUENCE)) ||
            (D_80152300[i] != 1 && D_80152300[i] != 9)) {
            continue;
        }

        // @Recomp Reverse the camera while C-Left is held.
        saved_cameras[i] = *camera;
        rearview_active[i] = 1;

        camera->pos[0] = 2.0f * player->pos[0] - camera->pos[0];
        camera->pos[2] = 2.0f * player->pos[2] - camera->pos[2];
        camera->lookAt[0] = 2.0f * player->pos[0] - camera->lookAt[0];
        camera->lookAt[2] = 2.0f * player->pos[2] - camera->lookAt[2];
        camera->up[0] = -camera->up[0];
        camera->up[2] = -camera->up[2];
        camera->rot[1] += 0x8000;
        camera->collision = player->collision;
        check_bounding_collision(&camera->collision, 3.0f, camera->pos[0], camera->pos[1], camera->pos[2]);
    }
}

RECOMP_HOOK_RETURN("race_logic_loop") void restore_rearview(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (rearview_active[i]) {
            Camera* camera = &cameras[i];
            Camera* saved = &saved_cameras[i];

            // @Recomp Restore the normal camera after rendering.
            camera->pos[0] = saved->pos[0];
            camera->pos[2] = saved->pos[2];
            camera->lookAt[0] = saved->lookAt[0];
            camera->lookAt[2] = saved->lookAt[2];
            camera->up[0] = saved->up[0];
            camera->up[2] = saved->up[2];
            camera->rot[1] = saved->rot[1];
            camera->collision = saved->collision;
            rearview_active[i] = 0;
        }
    }
}
