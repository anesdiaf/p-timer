/* Window frame: title bar, header, tab content, alarm banner. */
#include "app.h"

static void alarm_banner(cui_ctx *ui, app_state *s) {
    if (s->alarm_current == ALARM_NONE) return;
    char title[64], desc[128], t[32];
    snprintf(title, sizeof title, "%s alarm is playing", alarm_names[s->alarm_current]);
    if (s->alarm_loop) {
        fmt_clock(t, sizeof t, s->alarm_left, false);
        snprintf(desc, sizeof desc, "Repeats until you stop it. Stops by itself in %s.", t);
    } else {
        snprintf(desc, sizeof desc, "Plays once.");
    }
    cui_card(ui, .width = CUI_FILL, .gap = 10, .selected = true) {
        cui_row(ui, .width = CUI_FILL, .gap = 10, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, CUI_ICON_BELL, 18, CUI_COLOR_WARNING);
            cui_column(ui, .width = CUI_GROW(1), .gap = 2) {
                cui_text(ui, title, .font = CUI_FONT_MEDIUM, .size = 14);
                cui_muted(ui, desc);
            }
            if (cui_button(ui, "Stop alarm##banner", .variant = CUI_BUTTON_PRIMARY, .icon = CUI_ICON_VOLUME_X)) {
                alarm_stop(s);
            }
        }
    }
}

/* --- frame ------------------------------------------------------------- */

static void update_title(app_state *s) {
    char buf[96], t[32];
    if (s->tab == TAB_POMODORO) {
        if (!s->running) return;
        fmt_clock(t, sizeof t, s->remaining, false);
        snprintf(buf, sizeof buf, "%s %s - %s", t, phase_names[s->phase], APP_NAME);
    } else if (s->tab == TAB_STOPWATCH) {
        if (!s->sw_running) return;
        fmt_clock(t, sizeof t, s->sw_elapsed, false);
        snprintf(buf, sizeof buf, "Stopwatch %s - %s", t, APP_NAME);
    } else if (s->tab == TAB_TIMER) {
        if (!s->timer_running) return;
        fmt_clock(t, sizeof t, s->timer_remaining, false);
        snprintf(buf, sizeof buf, "Timer %s - %s", t, APP_NAME);
    } else {
        return;
    }
    if (strcmp(buf, s->title) != 0) {
        snprintf(s->title, sizeof s->title, "%s", buf);
        cui_app_set_title(NULL, s->title);
    }
}

/* The app's own title bar, shown in place of the OS frame. The right part
 * holds the window buttons; the rest drags the window (see the platform
 * window code above). */
static cui_texture g_logo;
static bool g_logo_tried;

static void title_bar(cui_ctx *ui) {
    if (!g_logo_tried) {
        g_logo_tried = true;
        char path[1024];
        if (asset_path(path, sizeof path, "logo.png")) {
            int w = 0, h = 0;
            g_logo = cui_image_load(ui, path, &w, &h);
        }
    }
    cui_row(ui, .width = CUI_FILL, .height = CUI_PX(TITLEBAR_H), .pad_x = 12, .gap = 8,
            .align = CUI_ALIGN_CENTER, .bg = CUI_COLOR_SURFACE) {
        if (g_logo) cui_image(ui, g_logo, .width = CUI_PX(24), .height = CUI_PX(24), .radius = 5.0f);
        else cui_icon(ui, CUI_ICON_CLOCK, 16, CUI_COLOR_ACCENT);
        cui_text(ui, APP_NAME, .font = CUI_FONT_MEDIUM, .size = 13);
        cui_spacer(ui);
        if (!g_plain_window) {
            if (cui_icon_button(ui, CUI_ICON_CHEVRON_DOWN, .size = CUI_SIZE_SM, .tooltip = "Minimize to tray")) platform_hide_to_tray();
            if (cui_icon_button(ui, CUI_ICON_MINUS, .size = CUI_SIZE_SM, .tooltip = "Minimize")) cui_app_minimize(NULL);
            if (cui_icon_button(ui, CUI_ICON_X, .size = CUI_SIZE_SM, .tooltip = "Close")) cui_app_quit(NULL);
        }
    }
}

void frame(cui_ctx *ui, void *user) {
    app_state *s = user;
    double dt = (double)cui_delta_time(ui);
    if (dt < 0) dt = 0;

    tick(ui, s, dt);
    platform_frame_input(ui);

    cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .bg = CUI_COLOR_BACKGROUND) {
    title_bar(ui);
    cui_scroll(ui, .id = "root", .width = CUI_FILL, .height = CUI_FILL) {
        /* Center the whole content block in the window. */
        cui_row(ui, .width = CUI_FILL, .height = CUI_FILL, .pad = 16,
                .align = CUI_ALIGN_CENTER, .justify = CUI_JUSTIFY_CENTER) {
        cui_column(ui, .width = CUI_FILL, .max_width = 800, .gap = 12) {
            cui_row(ui, .width = CUI_FILL, .gap = 12, .align = CUI_ALIGN_CENTER) {
                cui_icon(ui, CUI_ICON_CLOCK, 22, CUI_COLOR_ACCENT);
                cui_heading(ui, APP_NAME, 2);
                cui_text(ui, "Focus, stopwatch, posture and water", .size = 13, .color = CUI_COLOR_TEXT_MUTED);
                cui_spacer(ui);
                bool dark = cui_get_theme_mode(ui) == CUI_THEME_DARK;
                if (cui_icon_button(ui, dark ? CUI_ICON_SUN : CUI_ICON_MOON,
                                    .tooltip = dark ? "Switch to light" : "Switch to dark")) {
                    cui_set_theme(ui, dark ? CUI_THEME_LIGHT : CUI_THEME_DARK);
                }
            }

            cui_segmented(ui, "mode", tab_names, 5, &s->tab);

            alarm_banner(ui, s);

            /* Stretch: the tab card gets the same height as posture + water. */
            cui_row(ui, .width = CUI_FILL, .gap = 16, .align = CUI_ALIGN_STRETCH) {
                cui_column(ui, .width = CUI_GROW(1), .min_width = 340) {
                    if (s->tab == TAB_POMODORO) pomodoro_card(ui, s);
                    else if (s->tab == TAB_STOPWATCH) stopwatch_card(ui, s);
                    else if (s->tab == TAB_TIMER) timer_card(ui, s);
                    else if (s->tab == TAB_TASKS) tasks_card(ui, s);
                    else settings_card(ui, s);
                }
                cui_column(ui, .width = CUI_PX(330), .gap = 12) {
                    posture_card(ui, s);
                    water_card(ui, s);
                }
            }
        }
        }
    }
    }

    update_title(s);

    /* Save settings to disk only when one of them changed. */
    char cfg_now[800];
    settings_serialize(s, cfg_now, sizeof cfg_now);
    if (strcmp(cfg_now, s->cfg_saved) != 0) {
        settings_save(cfg_now);
        snprintf(s->cfg_saved, sizeof s->cfg_saved, "%s", cfg_now);
    }

    /* Wake up only as often as the visible timers need. */
    float wake = 0;
    if (s->sw_running) wake = 0.03f;
    else if (s->alarm_current != ALARM_NONE || s->alarm_pending) wake = 0.1f;
    else if (s->running || s->timer_running || (s->posture_on && !s->posture_due) || (s->water_on && !s->water_due)) wake = 0.25f;
    if (wake > 0) cui_request_wakeup(ui, wake);
}
