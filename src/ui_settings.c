/* Settings tab: alarm sound card. */
#include "app.h"

static void alarm_card(cui_ctx *ui, app_state *s) {
    cui_card(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_icon(ui, CUI_ICON_VOLUME_2, 18, CUI_COLOR_WARNING);
            cui_text(ui, "Alarm sound", .font = CUI_FONT_MEDIUM, .size = 15);
        }
        cui_slider(ui, "Play for##alarm", &s->alarm_secs, 5, 120, .step = 5, .show_value = true,
                   .format = "%.0f s");
        cui_muted(ui, "Pomodoro and timer alarms repeat for this time, or until you stop them. Hydration and posture sounds play once.");
    }
}

/* --- settings tab ------------------------------------------------------ */

void settings_card(cui_ctx *ui, app_state *s) {
    cui_column(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 12) {
        alarm_card(ui, s);
    }
}
