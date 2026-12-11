/* Standalone ELF to dismiss the browser card after the payload transfer.
 *
 * HyperHEN has already been completely transferred to elfldr before this ELF
 * is dispatched. Keep this helper independent: never kill a running big app.
 * Try the Shell home URI first, then the mini-app exit and shell back actions.
 */

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <ps5/kernel.h>

int sceUserServiceGetForegroundUser(int *user_id);
int sceKernelLoadStartModule(const char *path, size_t args, const void *argp,
                             uint32_t flags, void *opt, int *res);

#define SHELLUI_UTIL_PATH "/system_ex/common_ex/lib/libSceShellUIUtil.sprx"
#define SHELLCORE_UTIL_PATH "/system_ex/common_ex/lib/libSceShellCoreUtil.sprx"
#define SYSTEM_SERVICE_PATH "/system_ex/common_ex/lib/libSceSystemService.sprx"
#define SHELLUI_HOME_URI "pshomeui:navigateToHome?bootCondition=psButton"

typedef struct shell_ui_uri_param {
    uint32_t size;
    uint32_t user_id;
} shell_ui_uri_param_t;

static int load_symbol(const char *path, const char *name, void **out) {
    int module = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
    if (module < 0)
        return module;
    *out = (void *)kernel_dynlib_dlsym(-1, (uint32_t)module, name);
    return *out ? 0 : -1;
}

static int navigate_home(void) {
    void *initialize_ptr = NULL;
    void *launch_ptr = NULL;
    if (load_symbol(SHELLUI_UTIL_PATH, "sceShellUIUtilInitialize", &initialize_ptr) < 0 ||
        load_symbol(SHELLUI_UTIL_PATH, "sceShellUIUtilLaunchByUri", &launch_ptr) < 0)
        return -1;

    int (*initialize)(void) = (int (*)(void))initialize_ptr;
    int (*launch_by_uri)(const char *, shell_ui_uri_param_t *) =
        (int (*)(const char *, shell_ui_uri_param_t *))launch_ptr;

    int err = initialize();
    if (err != 0)
        return err;

    shell_ui_uri_param_t param = {0};
    param.size = sizeof(param);
    int uid = -1;
    if (sceUserServiceGetForegroundUser(&uid) == 0)
        param.user_id = (uint32_t)uid;

    return launch_by_uri(SHELLUI_HOME_URI, &param);
}

static int exit_mini_app(void) {
    void *symbol = NULL;
    if (load_symbol(SHELLCORE_UTIL_PATH, "sceShellCoreUtilExitMiniApp", &symbol) < 0)
        return -1;
    return ((int (*)(void))symbol)();
}

static int navigate_back(void) {
    void *symbol = NULL;
    if (load_symbol(SYSTEM_SERVICE_PATH, "sceSystemServiceNavigateToGoBack", &symbol) < 0)
        return -1;
    return ((int (*)(void))symbol)();
}

int main(void) {
    int result = navigate_home();

    /* Only try fallbacks if the home request itself reports failure. */
    if (result != 0)
        result = exit_mini_app();
    if (result != 0)
        result = navigate_back();

    /* Let the shell process its asynchronous navigation request. */
    sleep(2);
    return result == 0 ? 0 : 1;
}
