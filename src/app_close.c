/*
 * Closes the browser card that shows the autoloader page.
 *
 * The page runs inside the console's web browser, which the home screen opens
 * as a card (a mini app) over the home screen. A web page cannot close its own
 * card, and the card has no big-app id, so the app kill calls of 1.0.4 and the
 * mini-app calls of 1.0.5 found nothing to close.
 *
 * The card belongs to the home screen process (SceShellUI), so this file asks
 * the home screen itself to go home. The call is the same one the shell uses
 * for its own home action, served by libSceShellUIUtil:
 *
 *   sceShellUIUtilLaunchByUri("pshomeui:navigateToHome?bootCondition=psButton")
 *
 * The file manager payload uses it to leave its page and return home, and its
 * changelog reports that the browser closes. The library is not part of the
 * SDK stubs, so it is loaded and resolved at runtime, as that payload does.
 *
 * When that call is not available, the older requests are tried, since a game
 * in front is still closed by an app kill:
 *
 *   1. sceLncUtilKillApp then sceSystemServiceKillApp on a running big app.
 *   2. sceShellCoreUtilExitMiniApp, which ends the mini app in front.
 *   3. sceSystemServiceNavigateToGoBack, the shell's back action.
 *
 * The caller must keep the process alive for a moment after this returns: the
 * home screen handles the URI on its own thread.
 */

#include <stddef.h>
#include <stdint.h>

#include <ps5/kernel.h>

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
int sceUserServiceGetForegroundUser(int *user_id);
int sceKernelLoadStartModule(const char *path, size_t args, const void *argp,
                             uint32_t flags, void *opt, int *res);

#define SHELLUI_UTIL_PATH "/system_ex/common_ex/lib/libSceShellUIUtil.sprx"
#define SHELLUI_HOME_URI "pshomeui:navigateToHome?bootCondition=psButton"

/* Argument of sceShellUIUtilLaunchByUri, as the shell and the file manager
 * payload define it. */
typedef struct shell_ui_uri_param {
    uint32_t size;
    uint32_t user_id;
} shell_ui_uri_param_t;

/* Asks the home screen to show itself again. This removes the card in front,
 * including the browser card that shows the page. */
static int navigate_home(void) {
    int module = sceKernelLoadStartModule(SHELLUI_UTIL_PATH, 0, NULL, 0, NULL, NULL);
    if (module < 0) {
        installer_log(INSTALLER_LOG_PREFIX " load libSceShellUIUtil: 0x%08X\n",
                      (unsigned int)module);
        return module;
    }

    int (*initialize)(void) =
        (void *)kernel_dynlib_dlsym(-1, (uint32_t)module, "sceShellUIUtilInitialize");
    int (*launch_by_uri)(const char *, shell_ui_uri_param_t *) =
        (void *)kernel_dynlib_dlsym(-1, (uint32_t)module, "sceShellUIUtilLaunchByUri");
    if (!initialize || !launch_by_uri) {
        installer_log(INSTALLER_LOG_PREFIX " libSceShellUIUtil functions not found.\n");
        return -1;
    }

    int err = initialize();
    if (err)
        installer_log(INSTALLER_LOG_PREFIX " sceShellUIUtilInitialize: 0x%08X\n",
                      (unsigned int)err);

    shell_ui_uri_param_t param = {0};
    param.size = sizeof(param);
    int uid = -1;
    if (sceUserServiceGetForegroundUser(&uid) == 0)
        param.user_id = (uint32_t)uid;

    err = launch_by_uri(SHELLUI_HOME_URI, &param);
    installer_log(INSTALLER_LOG_PREFIX " sceShellUIUtilLaunchByUri: 0x%08X\n",
                  (unsigned int)err);
    return err;
}

int installer_close_running_app(void) {
    /* The card is owned by the home screen, so ask the home screen to come
     * back. This is the only request that reaches a card. */
    int err = navigate_home();
    if (err == 0)
        return 0;

    /* A game in front is a big app; the app calls close it. LncUtil answers
     * 0x80940004 to every call before it is initialized. */
    err = sceLncUtilInitialize();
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

    err = sceShellCoreUtilExitMiniApp();
    installer_log(INSTALLER_LOG_PREFIX " sceShellCoreUtilExitMiniApp: 0x%08X\n",
                  (unsigned int)err);
    if (err == 0)
        return 0;

    err = sceSystemServiceNavigateToGoBack();
    installer_log(INSTALLER_LOG_PREFIX " sceSystemServiceNavigateToGoBack: 0x%08X\n",
                  (unsigned int)err);
    return err;
}
