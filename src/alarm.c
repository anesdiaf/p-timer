/* Sound alarm controller: one sound at a time, highest priority first. */
#include "app.h"

/* Sound file for each ALARM_* value (index 0 is unused). */
static const char *const alarm_files[] = { "", "alarm.mp3", "alarm.mp3", "alarm.mp3", "hydrate.mp3", "posture.mp3" };
static char g_sound_paths[ALARM_COUNT][1024];

void alarm_init(void) {
    for (int k = 1; k < ALARM_COUNT; k++) {
        char path[1024];
        if (asset_path(path, sizeof path, alarm_files[k]))
            snprintf(g_sound_paths[k], sizeof g_sound_paths[k], "%s", path);
    }
}

static void alarm_begin(app_state *s, int kind) {
    s->alarm_pending &= ~(1u << kind);
    s->alarm_current = kind;
    s->alarm_age = 0;
    s->alarm_loop = kind <= ALARM_TIMER;   /* Pomodoro, stopwatch and timer repeat */
    s->alarm_left = s->alarm_loop ? (double)s->alarm_secs : 0;
    sound_start(g_sound_paths[kind], s->alarm_loop);
}

void alarm_request(app_state *s, int kind) {
    if (kind <= ALARM_NONE || kind >= ALARM_COUNT) return;
    if (!g_sound_paths[kind][0]) return;
    s->alarm_pending |= 1u << kind;
}

void alarm_cancel(app_state *s, int kind) {
    s->alarm_pending &= ~(1u << kind);
    if (s->alarm_current == kind) {
        sound_stop();
        s->alarm_current = ALARM_NONE;
    }
}

void alarm_stop(app_state *s) {
    s->alarm_pending = 0;
    sound_stop();
    s->alarm_current = ALARM_NONE;
}

/* Plays at most one sound. The highest-priority pending alarm starts first;
 * a higher-priority alarm interrupts a lower one, which waits its turn. */
void alarm_tick(app_state *s, double dt) {
    if (s->alarm_current != ALARM_NONE) {
        s->alarm_age += dt;
        bool done = false;
        if (s->alarm_loop) {
            s->alarm_left -= dt;
            if (s->alarm_left <= 0) done = true;
        } else if (s->alarm_age > 0.4 && !sound_playing()) {
            done = true;   /* the one-shot file reached its end */
        }
        if (done) {
            sound_stop();
            s->alarm_current = ALARM_NONE;
        }
    }

    int top = ALARM_NONE;
    for (int k = 1; k < ALARM_COUNT; k++) {
        if (s->alarm_pending & (1u << k)) { top = k; break; }
    }
    if (top != ALARM_NONE && (s->alarm_current == ALARM_NONE || top < s->alarm_current)) {
        if (s->alarm_current != ALARM_NONE) {
            s->alarm_pending |= 1u << s->alarm_current;
            sound_stop();
        }
        alarm_begin(s, top);
    }
}
