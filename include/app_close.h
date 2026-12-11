#pragma once

/* Ends the screen that is in front of the user after the payload has started:
 * the browser card showing the autoloader page, or a running app. Returns 0
 * when the system accepted one of the requests. */
int installer_close_running_app(void);
