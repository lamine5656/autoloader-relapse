#pragma once

/* Writes the homescreen background pictures (sce_sys/pic0.dds and pic1.dds,
 * BC7 DDS) into the installed app and registers the title again, because the
 * home screen reads the pictures only at install time.
 * Returns 0 when the pictures are in place, non-zero on failure. */
int installer_apply_app_background(void);
