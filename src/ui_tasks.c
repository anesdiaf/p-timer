/* Tasks tab: current task and the finished task history. */
#include "app.h"

void tasks_card(cui_ctx *ui, app_state *s) {
    int history_count = task_history_count();
    bool active = s->task_title[0] != 0;
    cui_card(ui, .width = CUI_FILL, .height = CUI_FILL, .gap = 10) {
        cui_row(ui, .width = CUI_FILL, .gap = 8, .align = CUI_ALIGN_CENTER) {
            cui_badge(ui, "Tasks", .tone = CUI_TONE_VIOLET, .dot = true);
            cui_spacer(ui);
            char count[48];
            snprintf(count, sizeof count, "%d finished", history_count);
            cui_text(ui, count, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
        }

        if (active) {
            cui_text(ui, "Current task", .font = CUI_FONT_MEDIUM, .size = 13, .color = CUI_COLOR_TEXT_MUTED);
            cui_text(ui, s->task_title, .font = CUI_FONT_MEDIUM, .size = 20);
            char meta[TASK_TITLE_MAX + 96];
            snprintf(meta, sizeof meta, "Started %.16s  ·  %d sessions  ·  %d min focus",
                     s->task_created, s->task_sessions, (int)(s->task_focus_seconds / 60.0));
            cui_muted(ui, meta);
            cui_row(ui, .width = CUI_FILL, .gap = 8) {
                if (cui_button(ui, "Finish task##task", .variant = CUI_BUTTON_PRIMARY, .icon = CUI_ICON_CHECK)) {
                    task_finish(s);
                }
                if (cui_button(ui, "Drop##task", .variant = CUI_BUTTON_OUTLINE, .icon = CUI_ICON_X)) {
                    task_drop(s);
                }
            }
            cui_muted(ui, "Focus sessions count for this task. Finish it to add it to the history.");
        } else {
            cui_input(ui, "task-title", s->task_input, sizeof s->task_input,
                      .label = "Current task", .placeholder = "What are you working on?",
                      .icon = CUI_ICON_TARGET, .clearable = true, .width = CUI_FILL);
            char tmp[TASK_TITLE_MAX];
            bool has = trim_title(tmp, sizeof tmp, s->task_input);
            if (cui_button(ui, "Start task##task", .variant = CUI_BUTTON_PRIMARY, .icon = CUI_ICON_PLAY, .disabled = !has)) {
                task_start(s);
            }
            cui_muted(ui, "Work on one task at a time. Pomodoro focus sessions count for the current task.");
        }

        cui_separator(ui);
        cui_text(ui, "Task history", .font = CUI_FONT_MEDIUM, .size = 14);

        if (history_count == 0) {
            cui_muted(ui, "No finished tasks yet.");
        } else {
            cui_column(ui, .width = CUI_FILL, .height = CUI_PX(200), .scroll_y = true, .gap = 8) {
                for (int i = history_count - 1; i >= 0; i--) {
                    const task_record *r = task_history_get(i);
                    if (!r) continue;
                    char when[32], meta[256];
                    fmt_when(when, sizeof when, r->finished_at);
                    snprintf(meta, sizeof meta, "Finished %s  ·  %d sessions  ·  %d min focus",
                             when, r->sessions, (int)(r->focus_seconds / 60.0));
                    cui_column(ui, .width = CUI_FILL, .gap = 2) {
                        cui_text(ui, r->title, .font = CUI_FONT_MEDIUM, .size = 14);
                        cui_muted(ui, meta);
                    }
                }
            }
        }
    }
}
