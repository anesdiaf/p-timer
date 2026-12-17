/* Timer, reminder, and daily counter logic. */
#include "app.h"

const char *const alarm_names[] = { "", "Pomodoro", "Stopwatch", "Timer", "Hydration", "Posture" };
const char *const tab_names[] = { "Pomodoro", "Stopwatch", "Timer", "Tasks", "Settings" };
const char *const phase_names[] = { "Focus", "Short break", "Long break" };
const cui_tone phase_tones[] = { CUI_TONE_ACCENT, CUI_TONE_TEAL, CUI_TONE_VIOLET };

bool g_plain_window;   /* true when no borderless setup ran: keep the OS frame */

void fmt_clock(char *out, size_t cap, double secs, bool centis) {
    if (secs < 0) secs = 0;
    int total = (int)secs;
    int mm = total / 60, ss = total % 60;
    if (centis) {
        int cs = (int)((secs - total) * 100.0);
        snprintf(out, cap, "%02d:%02d.%02d", mm, ss, cs);
    } else {
        snprintf(out, cap, "%02d:%02d", mm, ss);
    }
}

double phase_seconds(const app_state *s) {
    float mins = s->phase == PHASE_FOCUS ? s->focus_min
               : s->phase == PHASE_SHORT_BREAK ? s->short_min : s->long_min;
    return (double)mins * 60.0;
}

double posture_interval(const app_state *s) { return (double)s->posture_min * 60.0; }
double water_interval(const app_state *s)   { return (double)s->water_min * 60.0; }

void reset_phase(app_state *s) {
    s->remaining = phase_seconds(s);
    s->running = false;
}

void drink_glass(app_state *s) {
    s->glasses++;
    s->water_due = false;
    s->water_left = water_interval(s);
    alarm_cancel(s, ALARM_WATER);
}

static void finish_phase(cui_ctx *ui, app_state *s) {
    if (s->phase == PHASE_FOCUS && s->task_title[0]) {
        s->task_sessions++;
        s->task_focus_seconds += phase_seconds(s);
    }
    if (s->phase == PHASE_FOCUS) {
        s->completed++;
        if (s->completed % SESSIONS_PER_CYCLE == 0) {
            s->phase = PHASE_LONG_BREAK;
            cui_toast(ui, "Focus session done", .description = "You earned a long break. Stand up and walk a little.", .tone = CUI_TONE_SUCCESS);
            alarm_request(s, ALARM_POMODORO);
        } else {
            s->phase = PHASE_SHORT_BREAK;
            cui_toast(ui, "Focus session done", .description = "Take a short break. Look away from the screen.", .tone = CUI_TONE_SUCCESS);
            alarm_request(s, ALARM_POMODORO);
        }
    } else {
        s->phase = PHASE_FOCUS;
        cui_toast(ui, "Break over", .description = "Ready for the next focus session?", .tone = CUI_TONE_INFO);
        alarm_request(s, ALARM_POMODORO);
    }
    s->remaining = phase_seconds(s);
    if (!s->auto_next) s->running = false;
}

/* Advance timers and reset the daily counters when the date changes. */
void tick(cui_ctx *ui, app_state *s, double dt) {
    cui_date today = cui_date_today();
    if (s->day.year == 0) {
        s->day = today;
    } else if (today.year != s->day.year || today.month != s->day.month || today.day != s->day.day) {
        s->day = today;
        s->glasses = 0;
        s->posture_done = 0;
        s->water_due = false;
        s->posture_due = false;
        s->water_left = water_interval(s);
        s->posture_left = posture_interval(s);
    }

    if (s->running) {
        s->remaining -= dt;
        if (s->remaining <= 0) {
            s->remaining = 0;
            finish_phase(ui, s);
        }
    }
    if (s->sw_running) s->sw_elapsed += dt;

    if (s->timer_running) {
        s->timer_remaining -= dt;
        if (s->timer_remaining <= 0) {
            s->timer_remaining = 0;
            s->timer_running = false;
            cui_toast(ui, "Timer finished", .description = "Time is up.", .tone = CUI_TONE_SUCCESS);
            alarm_request(s, ALARM_TIMER);
        }
    }

    if (s->posture_on) {
        if (!s->posture_due) {
            s->posture_left -= dt;
            if (s->posture_left <= 0) {
                s->posture_due = true;
                s->posture_left = posture_interval(s);
                cui_toast(ui, "Posture check", .description = "Sit tall, drop your shoulders, and relax your jaw.", .tone = CUI_TONE_WARNING, .duration = 6);
                alarm_request(s, ALARM_POSTURE);
            }
        }
    } else {
        s->posture_due = false;
    }

    if (s->water_on) {
        if (!s->water_due) {
            s->water_left -= dt;
            if (s->water_left <= 0) {
                s->water_due = true;
                s->water_left = water_interval(s);
                cui_toast(ui, "Water reminder", .description = "Time to drink a glass of water.", .tone = CUI_TONE_INFO, .duration = 6);
                alarm_request(s, ALARM_WATER);
            }
        }
    } else {
        s->water_due = false;
    }

    alarm_tick(s, dt);
}
