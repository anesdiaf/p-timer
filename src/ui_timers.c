/* Pomodoro, stopwatch, and timer tab cards. */
#include "app.h"

/* --- pomodoro tab ------------------------------------------------------ */

void pomodoro_card(cui_ctx *ui, app_state *s) {
    double total = phase_seconds(s);
    float progress = total > 0 ? (float)(1.0 - s->remaining / total) : 0.0f;
    if (progress < 0) progress = 0;
    if (progress > 1) progress = 1;
    const char *phase_label = phase_names[s->phase];
    cui_tone tone = phase_tones[s->phase];

    cui_card(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_badge(ui, phase_label, .tone = tone, .dot = true);
            cui_spacer(ui);
            char sessions[48];
            snprintf(sessions, sizeof sessions, "%d sessions done", s->completed);
            cui_text(ui, sessions, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
        }

        cui_column(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_progress_ring(ui, phase_label, progress, 150);
            char clock[32];
            fmt_clock(clock, sizeof clock, s->remaining, false);
            cui_text(ui, clock, .font = CUI_FONT_MONO, .size = 44, .tabular = true, .align = CUI_TEXT_CENTER, .width = CUI_FILL);
            cui_muted(ui, s->running ? "Running" : "Paused");
            if (s->task_title[0]) {
                char line[TASK_TITLE_MAX + 16];
                snprintf(line, sizeof line, "Task: %s", s->task_title);
                cui_text(ui, line, .size = 12, .color = CUI_COLOR_TEXT_MUTED, .align = CUI_TEXT_CENTER, .width = CUI_FILL);
            }
        }

        cui_row(ui, .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_CENTER, .align = CUI_ALIGN_CENTER) {
            if (cui_button(ui, s->running ? "Pause" : "Start", .variant = CUI_BUTTON_PRIMARY, .size = CUI_SIZE_MD,
                           .icon = s->running ? CUI_ICON_PAUSE : CUI_ICON_PLAY)) {
                s->running = !s->running;
            }
            if (cui_button(ui, "Reset", .size = CUI_SIZE_MD, .icon = CUI_ICON_ROTATE_CCW)) reset_phase(s);
            if (cui_button(ui, "Skip", .size = CUI_SIZE_MD, .icon = CUI_ICON_SKIP_FORWARD)) {
                if (s->phase == PHASE_FOCUS) {
                    s->phase = (s->completed + 1) % SESSIONS_PER_CYCLE == 0 ? PHASE_LONG_BREAK : PHASE_SHORT_BREAK;
                } else {
                    s->phase = PHASE_FOCUS;
                }
                s->remaining = phase_seconds(s);
            }
        }

        cui_separator(ui);

        cui_accordion(ui, "Timer settings", &s->show_settings) {
            bool changed = false;
            changed |= cui_slider(ui, "Focus##pomo", &s->focus_min, 5, 60, .step = 5, .show_value = true, .format = "%.0f min");
            changed |= cui_slider(ui, "Short break##pomo", &s->short_min, 1, 20, .step = 1, .show_value = true, .format = "%.0f min");
            changed |= cui_slider(ui, "Long break##pomo", &s->long_min, 5, 40, .step = 5, .show_value = true, .format = "%.0f min");
            cui_switch(ui, "Auto-start next phase", &s->auto_next);
            if (changed && !s->running) s->remaining = phase_seconds(s);
            cui_muted(ui, "A long break comes after every 4 focus sessions.");
        }
    }
}

/* --- stopwatch tab ----------------------------------------------------- */

void stopwatch_card(cui_ctx *ui, app_state *s) {
    double now = s->sw_elapsed;
    char clock[32];
    fmt_clock(clock, sizeof clock, now, true);

    cui_card(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_badge(ui, "Stopwatch", .tone = CUI_TONE_NEUTRAL, .dot = true);
            cui_spacer(ui);
            char laps[48];
            snprintf(laps, sizeof laps, "%d laps", s->lap_count);
            cui_text(ui, laps, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
        }

        cui_column(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_text(ui, clock, .font = CUI_FONT_MONO, .size = 40, .tabular = true, .align = CUI_TEXT_CENTER, .width = CUI_FILL);
            cui_muted(ui, s->sw_running ? "Running" : "Paused");
        }

        cui_row(ui, .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_CENTER, .align = CUI_ALIGN_CENTER) {
            if (cui_button(ui, s->sw_running ? "Pause" : "Start", .variant = CUI_BUTTON_PRIMARY, .size = CUI_SIZE_MD,
                           .icon = s->sw_running ? CUI_ICON_PAUSE : CUI_ICON_PLAY)) {
                s->sw_running = !s->sw_running;
            }
            if (cui_button(ui, "Lap", .size = CUI_SIZE_MD, .icon = CUI_ICON_FLAG,
                           .disabled = !s->sw_running || s->lap_count >= TIMER_MAX_LAPS)) {
                s->laps[s->lap_count++] = s->sw_elapsed;
            }
            if (cui_button(ui, "Reset", .size = CUI_SIZE_MD, .icon = CUI_ICON_ROTATE_CCW)) {
                s->sw_running = false;
                s->sw_elapsed = 0;
                s->lap_count = 0;
            }
        }

        cui_separator(ui);

        if (s->lap_count == 0) {
            cui_muted(ui, "Press Lap while running to record a split.");
        } else {
            cui_column(ui, .width = CUI_FILL, .height = CUI_PX(150), .scroll_y = true, .gap = 6) {
                for (int i = s->lap_count - 1; i >= 0; i--) {
                    double split = s->laps[i] - (i > 0 ? s->laps[i - 1] : 0.0);
                    char a[32], b[32], idx[16];
                    fmt_clock(a, sizeof a, s->laps[i], true);
                    fmt_clock(b, sizeof b, split, true);
                    snprintf(idx, sizeof idx, "#%d", i + 1);
                    cui_row(ui, .width = CUI_FILL, .gap = 10, .align = CUI_ALIGN_CENTER) {
                        cui_text(ui, idx, .font = CUI_FONT_MONO, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
                        cui_spacer(ui);
                        cui_text(ui, a, .font = CUI_FONT_MONO, .size = 14, .tabular = true);
                        cui_text(ui, b, .font = CUI_FONT_MONO, .size = 13, .color = CUI_COLOR_TEXT_MUTED, .tabular = true);
                    }
                }
            }
        }
    }
}

/* --- timer tab --------------------------------------------------------- */

static void timer_set_duration(app_state *s, double secs) {
    s->timer_total = secs;
    s->timer_remaining = secs;
    s->timer_running = false;
}

void timer_card(cui_ctx *ui, app_state *s) {
    double total = s->timer_total > 0 ? s->timer_total : 1;
    float progress = (float)(1.0 - s->timer_remaining / total);
    if (progress < 0) progress = 0;
    if (progress > 1) progress = 1;
    static const int presets[] = { 1, 5, 10, 15, 30, 60 };

    cui_card(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_badge(ui, "Timer", .tone = CUI_TONE_TEAL, .dot = true);
            cui_spacer(ui);
            char mins[32];
            snprintf(mins, sizeof mins, "%d min", (int)s->timer_min);
            cui_text(ui, mins, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
        }

        cui_column(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_progress_ring(ui, "Timer", progress, 150);
            char clock[32];
            fmt_clock(clock, sizeof clock, s->timer_remaining, false);
            cui_text(ui, clock, .font = CUI_FONT_MONO, .size = 44, .tabular = true, .align = CUI_TEXT_CENTER, .width = CUI_FILL);
            cui_muted(ui, s->timer_running ? "Running" : (s->timer_remaining <= 0 ? "Finished" : "Paused"));
        }

        cui_row(ui, .width = CUI_FILL, .gap = 8, .justify = CUI_JUSTIFY_CENTER, .align = CUI_ALIGN_CENTER) {
            if (cui_button(ui, s->timer_running ? "Pause" : "Start", .variant = CUI_BUTTON_PRIMARY, .size = CUI_SIZE_MD,
                           .icon = s->timer_running ? CUI_ICON_PAUSE : CUI_ICON_PLAY,
                           .disabled = !s->timer_running && s->timer_remaining <= 0)) {
                if (s->timer_remaining <= 0) timer_set_duration(s, s->timer_total);
                s->timer_running = !s->timer_running;
            }
            if (cui_button(ui, "Reset", .size = CUI_SIZE_MD, .icon = CUI_ICON_ROTATE_CCW)) {
                timer_set_duration(s, s->timer_total);
            }
        }

        cui_separator(ui);

        cui_text(ui, "Set duration", .font = CUI_FONT_MEDIUM, .size = 14);
        cui_row(ui, .width = CUI_FILL, .gap = 8, .wrap = true) {
            for (size_t i = 0; i < sizeof presets / sizeof presets[0]; i++) {
                char label[16];
                snprintf(label, sizeof label, "%d min", presets[i]);
                if (cui_button(ui, label, .size = CUI_SIZE_SM, .disabled = s->timer_running,
                               .selected = (int)(s->timer_min + 0.5f) == presets[i])) {
                    s->timer_min = (float)presets[i];
                    timer_set_duration(s, presets[i] * 60.0);
                }
            }
        }
        if (cui_slider(ui, "Minutes##timer", &s->timer_min, 1, 120, .step = 1, .show_value = true,
                       .format = "%.0f min", .disabled = s->timer_running) && !s->timer_running) {
            timer_set_duration(s, (double)s->timer_min * 60.0);
        }
    }
}
