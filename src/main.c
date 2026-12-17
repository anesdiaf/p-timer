/* p-timer: app startup and main loop. */
#include "app.h"

int main(void) {
    app_state s = {
        .tab = TAB_POMODORO,
        .phase = PHASE_FOCUS,
        .remaining = 25 * 60,
        .focus_min = 25, .short_min = 5, .long_min = 15,
        .posture_on = true, .posture_min = 30, .posture_left = 30 * 60,
        .water_on = true, .water_min = 45, .water_left = 45 * 60, .water_goal = 8,
        .timer_min = 5, .timer_total = 5 * 60, .timer_remaining = 5 * 60,
        .alarm_secs = 20,
    };
    alarm_init();
    settings_path_init();
    history_path_init();
    settings_load(&s);
    history_load();

    /* Start hidden so the OS frame can be replaced before the window shows. */
    cui_app_desc desc = { .title = APP_NAME, .width = 920, .height = 720,
                          .min_width = 860, .min_height = 560,
                          .theme = CUI_THEME_DARK, .hidden = true };
    cui_app *app = cui_app_create(&desc);
    if (!app) return 1;

    const char *backend = cui_app_backend(app);
    void *native = cui_app_native_window(app);
    if (native && (strcmp(backend, "win32") == 0 || strcmp(backend, "x11") == 0)) {
        setup_borderless(native, desc.width, desc.height);
    } else {
        g_plain_window = true;
        if (native) platform_show_window(native);
    }
    platform_init(native, &s);

    while (cui_app_frame(app)) {
        cui_ctx *ui = cui_app_ui(app);
        frame(ui, &s);
    }
    platform_cleanup();
    cui_app_destroy(app);
    return 0;
}
