/* Standalone ELF that closes the browser card showing the autoloader page.
 *
 * The page runs inside the console's web browser, opened as a card over the
 * home screen. A web page cannot close its own card, and WebKit refuses
 * window.close() unless the page has a single history entry. When that
 * condition is not met (for example after a redirect), this ELF is sent to
 * elfldr: it asks the home screen to show itself again, which removes the
 * card in front, including the browser card.
 *
 * The call is the same one the shell uses for its own home action, served by
 * libSceShellUIUtil:
 *
 *   sceShellUIUtilLaunchByUri("pshomeui:navigateToHome?bootCondition=psButton")
 *
 * The library is not part of the SDK stubs, so it is loaded and resolved at
 * runtime. The process stays alive for a moment afterwards, because the home
 * screen handles the request on its own thread.
 */

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include <ps5/kernel.h>

int sceUserServiceGetForegroundUser(int *user_id);
int sceKernelLoadStartModule(const char *path, size_t args, const void *argp,
                             uint32_t flags, void *opt, int *res);

#define SHELLUI_UTIL_PATH "/system_ex/common_ex/lib/libSceShellUIUtil.sprx"
#define SHELLUI_HOME_URI "pshomeui:navigateToHome?bootCondition=psButton"

typedef struct shell_ui_uri_param {
    uint32_t size;
    uint32_t user_id;
} shell_ui_uri_param_t;

static void navigate_home(void) {
    int module = sceKernelLoadStartModule(SHELLUI_UTIL_PATH, 0, NULL, 0, NULL, NULL);
    if (module < 0)
        return;

    int (*initialize)(void) =
        (void *)kernel_dynlib_dlsym(-1, (uint32_t)module, "sceShellUIUtilInitialize");
    int (*launch_by_uri)(const char *, shell_ui_uri_param_t *) =
        (void *)kernel_dynlib_dlsym(-1, (uint32_t)module, "sceShellUIUtilLaunchByUri");
    if (!initialize || !launch_by_uri)
        return;

    initialize();

    shell_ui_uri_param_t param = {0};
    param.size = sizeof(param);
    int uid = -1;
    if (sceUserServiceGetForegroundUser(&uid) == 0)
        param.user_id = (uint32_t)uid;

    launch_by_uri(SHELLUI_HOME_URI, &param);
}

int main(void) {
    navigate_home();

    /* The home screen handles the request on its own thread. */
    sleep(2);
    return 0;
}
