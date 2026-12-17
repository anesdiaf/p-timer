/* p-timer: shared types, constants, and the interface between modules. */
#ifndef P_TIMER_APP_H
#define P_TIMER_APP_H

#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <cui/cui.h>
#include <cui/cui_app.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define APP_NAME            "p-timer"
#define TIMER_MAX_LAPS      50
#define SESSIONS_PER_CYCLE  4
#define SNOOZE_SECONDS      (5 * 60)
#define TASK_TITLE_MAX      160
#define TASK_HISTORY_MAX    300

/* Custom title bar: height in points, and the right part kept for its buttons. */
#define TITLEBAR_H           40.0f
#define TITLEBAR_BTN_RESERVE 100.0f

enum { TAB_POMODORO, TAB_STOPWATCH, TAB_TIMER, TAB_TASKS, TAB_SETTINGS };
enum { PHASE_FOCUS, PHASE_SHORT_BREAK, PHASE_LONG_BREAK };
/* Sound alarms, from highest to lowest priority. */
enum { ALARM_NONE = 0, ALARM_POMODORO, ALARM_STOPWATCH, ALARM_TIMER, ALARM_WATER, ALARM_POSTURE, ALARM_COUNT };

extern const char *const alarm_names[];
extern const char *const tab_names[];
extern const char *const phase_names[];
extern const cui_tone phase_tones[];

/* True when no borderless setup ran: keep the OS frame. Set by the platform code. */
extern bool g_plain_window;

typedef struct {
    int tab;
    /* Pomodoro */
    int phase;
    bool running;
    double remaining;
    int completed;
    float focus_min, short_min, long_min;
    bool auto_next;
    bool show_settings;
    /* Stopwatch */
    bool sw_running;
    double sw_elapsed;
    double laps[TIMER_MAX_LAPS];
    int lap_count;
    /* Timer */
    bool timer_running;
    float timer_min;
    double timer_total;
    double timer_remaining;
    /* Posture check */
    bool posture_on, posture_due;
    float posture_min;
    double posture_left;
    int posture_done;
    /* Water reminder */
    bool water_on, water_due;
    float water_min;
    int water_goal, glasses;
    double water_left;
    cui_date day;
    /* Sound alarm controller */
    int alarm_current;        /* ALARM_* that is playing now, or ALARM_NONE */
    bool alarm_loop;          /* true: repeats until stopped or the time limit ends */
    double alarm_age;         /* seconds since the current sound started */
    double alarm_left;        /* seconds left for a looping alarm */
    unsigned alarm_pending;   /* bit mask of ALARM_* requests waiting to play */
    float alarm_secs;         /* user setting: how long a repeating alarm plays */
    /* Current task */
    char task_title[TASK_TITLE_MAX];   /* active task title; empty = none */
    char task_input[TASK_TITLE_MAX];   /* text box draft */
    char task_created[24];             /* ISO local time when the task started */
    int task_sessions;                 /* focus sessions done on this task */
    double task_focus_seconds;
    /* Last settings written to disk (to save only on a change) */
    char cfg_saved[800];
    /* Window title cache */
    char title[96];
} app_state;

/* --- app.c: timers, reminders, and daily counters ---------------------- */

void fmt_clock(char *out, size_t cap, double secs, bool centis);
double phase_seconds(const app_state *s);
double posture_interval(const app_state *s);
double water_interval(const app_state *s);
void reset_phase(app_state *s);
void drink_glass(app_state *s);
void tick(cui_ctx *ui, app_state *s, double dt);

/* --- alarm.c: sound alarm controller ----------------------------------- */

void alarm_init(void);
void alarm_request(app_state *s, int kind);
void alarm_cancel(app_state *s, int kind);
void alarm_stop(app_state *s);
void alarm_tick(app_state *s, double dt);

/* --- settings.c: key=value settings file beside the executable -------- */

void settings_path_init(void);
void settings_serialize(const app_state *s, char *buf, size_t cap);
void settings_save(const char *data);
void settings_load(app_state *s);

/* --- tasks.c: current task and tasks-history.json ---------------------- */

typedef struct {
    char title[TASK_TITLE_MAX];
    char created_at[24];
    char finished_at[24];
    int sessions;
    double focus_seconds;
} task_record;

void history_path_init(void);
void history_load(void);
int task_history_count(void);
const task_record *task_history_get(int index);
void task_start(app_state *s);
void task_finish(app_state *s);
void task_drop(app_state *s);
bool trim_title(char *dst, size_t cap, const char *src);
void fmt_when(char *out, size_t cap, const char *iso);

/* --- paths.c: files beside the executable and asset files -------------- */

bool exe_dir(char *out, size_t cap);
bool asset_path(char *out, size_t cap, const char *name);

/* --- platform_*.c: borderless window, tray, icon, and sound ------------ */

void setup_borderless(void *native, int width, int height);
void platform_frame_input(cui_ctx *ui);
void platform_show_window(void *native);
void platform_init(void *native, app_state *state);
void platform_hide_to_tray(void);
void platform_cleanup(void);
void sound_start(const char *path, bool loop);
void sound_stop(void);
bool sound_playing(void);

/* --- ui*.c: window content --------------------------------------------- */

void pomodoro_card(cui_ctx *ui, app_state *s);
void stopwatch_card(cui_ctx *ui, app_state *s);
void timer_card(cui_ctx *ui, app_state *s);
void posture_card(cui_ctx *ui, app_state *s);
void water_card(cui_ctx *ui, app_state *s);
void tasks_card(cui_ctx *ui, app_state *s);
void settings_card(cui_ctx *ui, app_state *s);
void frame(cui_ctx *ui, void *user);

#endif /* P_TIMER_APP_H */
