#pragma once

/* Ends the screen that is in front of the user after the payload has started:
 * the browser card showing the autoloader page, or a running app. Returns 0
 * when the system accepted one of the requests. The process must stay alive
 * for a moment after this call, because the home screen handles the request
 * on its own thread. */
int installer_close_running_app(void);
