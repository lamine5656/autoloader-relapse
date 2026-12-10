#pragma once

/* Ends the app that is running in front of the user, which is the console's
 * browser showing the autoloader page. Used after the payload has started so
 * nothing stays on screen. Returns 0 when the system accepted the request. */
int installer_close_running_app(void);
