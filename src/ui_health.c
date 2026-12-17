/* Posture check and water reminder cards. */
#include "app.h"

/* --- posture card ------------------------------------------------------ */

void posture_card(cui_ctx *ui, app_state *s) {
    cui_card(ui, .width = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, CUI_ICON_USER, 18, CUI_COLOR_ACCENT);
            cui_text(ui, "Posture check", .font = CUI_FONT_MEDIUM, .size = 15);
        }

        cui_switch(ui, "Remind me##posture", &s->posture_on);

        if (s->posture_on) {
            if (s->posture_due) {
                cui_alert(ui, "Time for a posture check",
                          .description = "Sit tall, roll your shoulders back, and relax your jaw.",
                          .tone = CUI_TONE_WARNING, .icon = CUI_ICON_USER);
                cui_row(ui, .width = CUI_FILL, .gap = 8) {
                    if (cui_button(ui, "Done##posture", .variant = CUI_BUTTON_PRIMARY, .icon = CUI_ICON_CHECK)) {
                        s->posture_due = false;
                        s->posture_done++;
                        s->posture_left = posture_interval(s);
                        alarm_cancel(s, ALARM_POSTURE);
                    }
                    if (cui_button(ui, "Snooze 5 min##posture", .icon = CUI_ICON_CLOCK)) {
                        s->posture_due = false;
                        s->posture_left = SNOOZE_SECONDS;
                        alarm_cancel(s, ALARM_POSTURE);
                    }
                }
            } else {
                char buf[48], t[32];
                fmt_clock(t, sizeof t, s->posture_left, false);
                snprintf(buf, sizeof buf, "Next check in %s", t);
                cui_text(ui, buf, .font = CUI_FONT_MONO, .size = 14, .tabular = true);
            }

            if (cui_slider(ui, "Every##posture", &s->posture_min, 10, 60, .step = 5, .show_value = true,
                           .format = "%.0f min") && !s->posture_due) {
                s->posture_left = posture_interval(s);
            }

            char done[48];
            snprintf(done, sizeof done, "Checks done today: %d", s->posture_done);
            cui_muted(ui, done);
        }
    }
}

/* --- water card -------------------------------------------------------- */

void water_card(cui_ctx *ui, app_state *s) {
    cui_card(ui, .width = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, CUI_ICON_HEART, 18, CUI_COLOR_INFO);
            cui_text(ui, "Water reminder", .font = CUI_FONT_MEDIUM, .size = 15);
        }

        cui_switch(ui, "Remind me##water", &s->water_on);

        if (s->water_on) {
            if (s->water_due) {
                cui_alert(ui, "Time to drink water",
                          .description = "Drink a full glass now. Small sips count too.",
                          .tone = CUI_TONE_INFO, .icon = CUI_ICON_HEART);
                cui_row(ui, .width = CUI_FILL, .gap = 8, .wrap = true) {
                    if (cui_button(ui, "I drank a glass##water", .variant = CUI_BUTTON_PRIMARY, .icon = CUI_ICON_CHECK)) drink_glass(s);
                    if (cui_button(ui, "Snooze 5 min##water", .icon = CUI_ICON_CLOCK)) {
                        s->water_due = false;
                        s->water_left = SNOOZE_SECONDS;
                        alarm_cancel(s, ALARM_WATER);
                    }
                }
            } else {
                char buf[48], t[32];
                fmt_clock(t, sizeof t, s->water_left, false);
                snprintf(buf, sizeof buf, "Next glass in %s", t);
                cui_text(ui, buf, .font = CUI_FONT_MONO, .size = 14, .tabular = true);
            }

            float pct = s->water_goal > 0 ? (float)s->glasses / (float)s->water_goal : 0.0f;
            if (pct > 1) pct = 1;
            cui_progress(ui, pct, .label = "Hydration", .show_value = true, .tone = CUI_TONE_INFO);

            cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
                char buf[48];
                snprintf(buf, sizeof buf, "%d of %d glasses today", s->glasses, s->water_goal);
                cui_text(ui, buf, .size = 13, .color = CUI_COLOR_TEXT_SECONDARY);
                cui_spacer(ui);
                if (cui_icon_button(ui, CUI_ICON_MINUS, .tooltip = "Remove a glass", .disabled = s->glasses == 0)) s->glasses--;
                if (cui_icon_button(ui, CUI_ICON_PLUS, .tooltip = "Add a glass")) drink_glass(s);
            }

            if (cui_slider(ui, "Every##water", &s->water_min, 15, 120, .step = 5, .show_value = true,
                           .format = "%.0f min") && !s->water_due) {
                s->water_left = water_interval(s);
            }
        }
    }
}
