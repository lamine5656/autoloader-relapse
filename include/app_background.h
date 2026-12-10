#pragma once

/* Writes the homescreen background picture (sce_sys/pic0.png) into the
 * installed app and registers the title again, because the home screen reads
 * the picture only at install time.
 * Returns 0 when the picture is in place, non-zero on failure. */
int installer_apply_app_background(void);
