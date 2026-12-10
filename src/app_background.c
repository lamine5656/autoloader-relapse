/*
 * Homescreen background for the installed app.
 *
 * The home screen shows the picture at sce_sys/pic0.png of the title, and it
 * reads that picture only when the title is installed. So the file is written
 * first, then the title directory is installed again.
 *
 * The shared installer helper (remote-loader) only writes param.json and
 * icon0.png, so this step is done here, after it.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <ps5/kernel.h>

#include "wkali.h"
#include "installer_config.h"
#include "app_background.h"

#define INCASSET(name, file)                                                  \
  __asm__(".section .rodata\n"                                                \
          ".global " #name "\n"                                               \
          ".global " #name "_end\n"                                           \
          ".global " #name "_size\n"                                          \
          ".align 16\n" #name ":\n"                                           \
          ".incbin \"" file "\"\n" #name "_end:\n" #name "_size:\n"           \
          ".quad " #name "_end - " #name "\n"                                 \
          ".previous\n");                                                     \
  extern const uint8_t name[];                                                \
  extern const size_t name##_size;

INCASSET(pic0_png, INSTALLER_BACKGROUND_PNG);

int sceAppInstUtilInitialize(void);
int sceAppInstUtilTerminate(void);

/* NID of sceAppInstUtilAppInstallTitleDir on libSceAppInstUtil.sprx. */
#define INSTALL_TITLE_DIR_NID "Wudg3Xe3heE"

static int same_content(const char *path, const uint8_t *data, size_t size) {
    struct stat st;
    if (stat(path, &st) != 0 || (size_t)st.st_size != size)
        return 0;

    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;

    uint8_t *buf = malloc(size);
    if (!buf) {
        fclose(f);
        return 0;
    }

    size_t got = fread(buf, 1, size, f);
    fclose(f);
    int same = got == size && memcmp(buf, data, size) == 0;
    free(buf);
    return same;
}

static int write_file(const char *path, const uint8_t *data, size_t size) {
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    size_t wrote = fwrite(data, 1, size, f);
    fclose(f);
    return wrote == size ? 0 : -1;
}

int installer_apply_app_background(void) {
    char base_dir[256];
    char pic_path[256];
    struct stat st;

    snprintf(base_dir, sizeof(base_dir), "/user/app/%s", WKAL_TITLE_ID);
    if (stat(base_dir, &st) != 0) {
        installer_log(INSTALLER_LOG_PREFIX " App not installed yet, skipping background.\n");
        return -1;
    }

    snprintf(pic_path, sizeof(pic_path), "/user/app/%s/sce_sys/pic0.png", WKAL_TITLE_ID);
    if (same_content(pic_path, pic0_png, pic0_png_size)) {
        installer_log(INSTALLER_LOG_PREFIX " Background picture already in place.\n");
        return 0;
    }

    if (write_file(pic_path, pic0_png, pic0_png_size) != 0) {
        installer_log(INSTALLER_LOG_PREFIX " Failed to write pic0.png (errno: %d)\n", errno);
        return -1;
    }
    installer_log(INSTALLER_LOG_PREFIX " Background picture written (%u bytes).\n",
                  (unsigned int)pic0_png_size);

    int (*install_title_dir)(const char *, const char *, void *) = 0;
    uint32_t handle;
    if (!kernel_dynlib_handle(-1, "libSceAppInstUtil.sprx", &handle))
        install_title_dir = (void *)kernel_dynlib_resolve(-1, handle, INSTALL_TITLE_DIR_NID);
    if (!install_title_dir) {
        installer_log(INSTALLER_LOG_PREFIX " sceAppInstUtilAppInstallTitleDir not found.\n");
        return -1;
    }

    int err = sceAppInstUtilInitialize();
    if (err) {
        installer_log(INSTALLER_LOG_PREFIX " sceAppInstUtilInitialize: error 0x%08X\n", err);
        return -1;
    }
    err = install_title_dir(WKAL_TITLE_ID, "/user/app/", 0);
    sceAppInstUtilTerminate();
    if (err) {
        installer_log(INSTALLER_LOG_PREFIX " Re-install for the background: error 0x%08X\n", err);
        return -1;
    }

    installer_log(INSTALLER_LOG_PREFIX " Background picture registered.\n");
    return 0;
}
