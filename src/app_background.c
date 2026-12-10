/*
 * Homescreen background of the installed app.
 *
 * The home screen shows the pictures at sce_sys/pic0.dds (behind the focused
 * tile) and sce_sys/pic1.dds (while the title starts) of the title, and it
 * reads them only when the title is installed. They must be DDS files with a
 * DX10 header in BC7: a PNG with the same name is ignored. So the files are
 * written first, then the title directory is installed again.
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

INCASSET(pic0_dds, INSTALLER_BACKGROUND_DDS);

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

/* Writes one pictures file; 0 when it is in place, 1 when it was written,
 * -1 on failure. */
static int place_picture(const char *name) {
    char path[256];
    snprintf(path, sizeof(path), "/user/app/%s/sce_sys/%s", WKAL_TITLE_ID, name);

    if (same_content(path, pic0_dds, pic0_dds_size))
        return 0;

    if (write_file(path, pic0_dds, pic0_dds_size) != 0) {
        installer_log(INSTALLER_LOG_PREFIX " Failed to write %s (errno: %d)\n",
                      name, errno);
        return -1;
    }
    installer_log(INSTALLER_LOG_PREFIX " Wrote %s (%u bytes).\n",
                  name, (unsigned int)pic0_dds_size);
    return 1;
}

int installer_apply_app_background(void) {
    char base_dir[256];
    struct stat st;

    snprintf(base_dir, sizeof(base_dir), "/user/app/%s", WKAL_TITLE_ID);
    if (stat(base_dir, &st) != 0) {
        installer_log(INSTALLER_LOG_PREFIX " App not installed yet, skipping background.\n");
        return -1;
    }

    /* pic0.dds is the tile background, pic1.dds the launch one. The system
     * expects both or neither, so both get the same picture. */
    int wrote = 0;
    int rc0 = place_picture("pic0.dds");
    int rc1 = place_picture("pic1.dds");
    if (rc0 < 0 || rc1 < 0)
        return -1;
    wrote = rc0 > 0 || rc1 > 0;

    if (!wrote) {
        installer_log(INSTALLER_LOG_PREFIX " Background pictures already in place.\n");
        return 0;
    }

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

    installer_log(INSTALLER_LOG_PREFIX " Background pictures registered.\n");
    return 0;
}
