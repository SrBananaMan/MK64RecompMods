#include "modding.h"
#include "recompconfig.h"

#include "common_structs.h"
#include "defines.h"
#include "mk64.h"
#include "main.h"
#include "code_800029B0.h"

RECOMP_HOOK("setup_race") void enable_mirrored_mode(void) {
    if (gGamestate == RACING && !gDemoMode &&
        (gModeSelection == GRAND_PRIX || gModeSelection == VERSUS)) {
        // gIsMirrorMode = 1;
        gIsMirrorMode = recomp_get_config_u32("mirrored_mode") || gCCSelection == CC_EXTRA;

        // @Recomp Reload when the course direction changes.
        if (gCourseDirection != (gIsMirrorMode ? -1.0f : 1.0f)) {
            gCurrentlyLoadedCourseId = COURSE_NULL;
        }
    }
}
