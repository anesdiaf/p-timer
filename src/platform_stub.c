/* Fallback platform code for systems without the Win32 or X11 backends. */
#include "app.h"

void setup_borderless(void *native, int width, int height) {
    (void)native;
    (void)width;
    (void)height;
    g_plain_window = true;
}
void platform_frame_input(cui_ctx *ui) { (void)ui; }
void platform_show_window(void *native) { (void)native; }
void platform_init(void *native, app_state *state) { (void)native; (void)state; }
void platform_hide_to_tray(void) { cui_app_minimize(NULL); }
void platform_cleanup(void) {}
void sound_start(const char *path, bool loop) { (void)path; (void)loop; }
void sound_stop(void) {}
bool sound_playing(void) { return false; }
