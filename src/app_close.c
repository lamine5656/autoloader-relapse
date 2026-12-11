/*
 * Closes the browser card that shows the autoloader page.
 *
 * The page runs inside the console's web browser, which the home screen opens
 * as a card (a mini app) on top of the home screen. A web page cannot close its
 * own card, and the card is not a big app, so the big-app kill call used in
 * 1.0.4 always found nothing to close.
 *
 * This process runs in elfldr, so it asks the system itself. The calls are
 * tried in order and each answer is logged, because only a console run can tell
 * which one the firmware accepts:
 *
 *   1. sceLncUtilKillApp on the running big app (a game in front).
 *   2. sceSystemServiceKillApp on the same app.
 *   3. sceShellCoreUtilExitMiniApp, which ends the mini app in front: the
 *      browser card.
 *   4. sceSystemServiceNavigateToGoBack, the shell's back action, which leaves
 *      the card.
 *
 * Nothing happens when no app and no card answer.
 */

#include "installer_config.h"
#include "installer_support.h"
#include "app_close.h"

int sceLncUtilInitialize(void);
int sceLncUtilGetAppIdOfRunningBigApp(void);
int sceLncUtilKillApp(unsigned int app_id);
int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceKillApp(int app_id, int how, int reason, int core_dump);
int sceShellCoreUtilExitMiniApp(void);
int sceSystemServiceNavigateToGoBack(void);

int installer_close_running_app(void) {
    /* LncUtil answers 0x80940004 to every call before it is initialized. */
    int err = sceLncUtilInitialize();
    if (err)
        installer_log(INSTALLER_LOG_PREFIX " sceLncUtilInitialize: 0x%08X\n",
                      (unsigned int)err);

    int app_id = sceLncUtilGetAppIdOfRunningBigApp();
    if (app_id <= 0)
        app_id = sceSystemServiceGetAppIdOfRunningBigApp();
    installer_log(INSTALLER_LOG_PREFIX " Running app id: 0x%08X\n",
                  (unsigned int)app_id);

    if (app_id > 0) {
        err = sceLncUtilKillApp((unsigned int)app_id);
        installer_log(INSTALLER_LOG_PREFIX " sceLncUtilKillApp: 0x%08X\n",
                      (unsigned int)err);
        if (err == 0)
            return 0;

        /* how = -1 asks for the normal shutdown, as the console's own
         * homebrew loader does. */
        err = sceSystemServiceKillApp(app_id, -1, 0, 0);
        installer_log(INSTALLER_LOG_PREFIX " sceSystemServiceKillApp: 0x%08X\n",
                      (unsigned int)err);
        if (err == 0)
            return 0;
    }

    /* The browser card is a mini app owned by the shell, not a big app. */
    err = sceShellCoreUtilExitMiniApp();
    installer_log(INSTALLER_LOG_PREFIX " sceShellCoreUtilExitMiniApp: 0x%08X\n",
                  (unsigned int)err);
    if (err == 0)
        return 0;

    /* Last resort: the shell's back action, which leaves the card. */
    err = sceSystemServiceNavigateToGoBack();
    installer_log(INSTALLER_LOG_PREFIX " sceSystemServiceNavigateToGoBack: 0x%08X\n",
                  (unsigned int)err);
    return err;
}
