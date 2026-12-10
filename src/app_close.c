/*
 * Closes the app in front of the user.
 *
 * The autoloader page runs inside the console's browser app. That app stays
 * open after the exploit, and a web page cannot close its own app. The
 * payload, however, runs in elfldr as a separate process, so it can ask the
 * system to end the app that is in front: the browser. The home screen then
 * comes back by itself.
 *
 * Only the running big app is touched. If nothing is running, nothing happens.
 */

#include "installer_config.h"
#include "installer_support.h"
#include "app_close.h"

int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceKillApp(int app_id, int how, int reason, int core_dump);

int installer_close_running_app(void) {
    int app_id = sceSystemServiceGetAppIdOfRunningBigApp();
    if (app_id <= 0) {
        installer_log(INSTALLER_LOG_PREFIX " No running app to close (0x%08X).\n",
                      (unsigned int)app_id);
        return -1;
    }

    /* how = -1 asks the system for its normal shutdown, the same call the
     * console's own homebrew loader makes to close the running title. */
    int err = sceSystemServiceKillApp(app_id, -1, 0, 0);
    installer_log(INSTALLER_LOG_PREFIX " Closing app 0x%08X: 0x%08X\n",
                  (unsigned int)app_id, (unsigned int)err);
    return err;
}
