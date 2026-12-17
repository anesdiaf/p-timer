/* Saved settings: plain key=value text file beside the executable. */
#include "app.h"

static char g_cfg_path[1024];

static float clamp_range(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* The settings file sits beside the executable, so the app folder is portable. */
void settings_path_init(void) {
    char dir[1024];
    if (!exe_dir(dir, sizeof dir)) {
        snprintf(g_cfg_path, sizeof g_cfg_path, "settings.txt");
        return;
    }
#ifdef _WIN32
    snprintf(g_cfg_path, sizeof g_cfg_path, "%s\\settings.txt", dir);
#else
    snprintf(g_cfg_path, sizeof g_cfg_path, "%s/settings.txt", dir);
#endif
}

void settings_serialize(const app_state *s, char *buf, size_t cap) {
    snprintf(buf, cap,
        "focus_min=%.0f\nshort_min=%.0f\nlong_min=%.0f\nauto_next=%d\n"
        "timer_min=%.0f\nalarm_secs=%.0f\n"
        "posture_on=%d\nposture_min=%.0f\nposture_done=%d\n"
        "water_on=%d\nwater_min=%.0f\nwater_goal=%d\nglasses=%d\n"
        "day=%04d-%02d-%02d\n"
        "current_task=%s\ntask_created=%s\ntask_sessions=%d\ntask_focus=%.0f\n",
        s->focus_min, s->short_min, s->long_min, s->auto_next ? 1 : 0,
        s->timer_min, s->alarm_secs,
        s->posture_on ? 1 : 0, s->posture_min, s->posture_done,
        s->water_on ? 1 : 0, s->water_min, s->water_goal, s->glasses,
        s->day.year, s->day.month, s->day.day,
        s->task_title, s->task_created, s->task_sessions, s->task_focus_seconds);
}

void settings_save(const char *data) {
    if (!g_cfg_path[0]) return;
    FILE *f = fopen(g_cfg_path, "w");
    if (!f) return;
    fputs(data, f);
    fclose(f);
}

void settings_load(app_state *s) {
    cui_date today = cui_date_today();
    s->day = today;
    FILE *f = g_cfg_path[0] ? fopen(g_cfg_path, "r") : NULL;
    if (f) {
        char line[128];
        while (fgets(line, sizeof line, f)) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            char *val = eq + 1;
            char *nl = strpbrk(val, "\r\n");
            if (nl) *nl = 0;
            if (!strcmp(line, "focus_min")) s->focus_min = clamp_range((float)atof(val), 5, 60);
            else if (!strcmp(line, "short_min")) s->short_min = clamp_range((float)atof(val), 1, 20);
            else if (!strcmp(line, "long_min")) s->long_min = clamp_range((float)atof(val), 5, 40);
            else if (!strcmp(line, "auto_next")) s->auto_next = atoi(val) != 0;
            else if (!strcmp(line, "timer_min")) s->timer_min = clamp_range((float)atof(val), 1, 120);
            else if (!strcmp(line, "alarm_secs")) s->alarm_secs = clamp_range((float)atof(val), 5, 120);
            else if (!strcmp(line, "posture_on")) s->posture_on = atoi(val) != 0;
            else if (!strcmp(line, "posture_min")) s->posture_min = clamp_range((float)atof(val), 10, 60);
            else if (!strcmp(line, "posture_done")) { int v = atoi(val); if (v > 0) s->posture_done = v; }
            else if (!strcmp(line, "water_on")) s->water_on = atoi(val) != 0;
            else if (!strcmp(line, "water_min")) s->water_min = clamp_range((float)atof(val), 15, 120);
            else if (!strcmp(line, "water_goal")) { int v = atoi(val); if (v > 0) s->water_goal = v; }
            else if (!strcmp(line, "glasses")) { int v = atoi(val); if (v > 0) s->glasses = v; }
            else if (!strcmp(line, "day")) {
                int y = 0, m = 0, d = 0;
                if (sscanf(val, "%d-%d-%d", &y, &m, &d) == 3 && y > 0) {
                    s->day.year = y; s->day.month = m; s->day.day = d;
                }
            }
            else if (!strcmp(line, "current_task")) snprintf(s->task_title, sizeof s->task_title, "%s", val);
            else if (!strcmp(line, "task_created")) snprintf(s->task_created, sizeof s->task_created, "%s", val);
            else if (!strcmp(line, "task_sessions")) { int v = atoi(val); if (v > 0) s->task_sessions = v; }
            else if (!strcmp(line, "task_focus")) { double v = atof(val); if (v > 0) s->task_focus_seconds = v; }
        }
        fclose(f);
    }
    /* A new day starts with fresh daily counters. */
    if (s->day.year != today.year || s->day.month != today.month || s->day.day != today.day) {
        s->day = today;
        s->glasses = 0;
        s->posture_done = 0;
    }
    s->remaining = phase_seconds(s);
    s->timer_total = (double)s->timer_min * 60.0;
    s->timer_remaining = s->timer_total;
    s->posture_left = posture_interval(s);
    s->water_left = water_interval(s);
}
