/* Current task and task history, saved in tasks-history.json. */
#include "app.h"

static task_record g_history[TASK_HISTORY_MAX];
static int g_history_count;
static char g_history_path[1024];

int task_history_count(void) { return g_history_count; }

const task_record *task_history_get(int index) {
    if (index < 0 || index >= g_history_count) return NULL;
    return &g_history[index];
}

void history_path_init(void) {
    char dir[1024];
    if (!exe_dir(dir, sizeof dir)) {
        snprintf(g_history_path, sizeof g_history_path, "tasks-history.json");
        return;
    }
#ifdef _WIN32
    snprintf(g_history_path, sizeof g_history_path, "%s\\tasks-history.json", dir);
#else
    snprintf(g_history_path, sizeof g_history_path, "%s/tasks-history.json", dir);
#endif
}

static void now_iso(char *out, size_t cap) {
    time_t t = time(NULL);
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    if (strftime(out, cap, "%Y-%m-%dT%H:%M:%S", &tmv) == 0 && cap) out[0] = 0;
}

/* Copy a non-empty title with leading and trailing spaces removed. */
bool trim_title(char *dst, size_t cap, const char *src) {
    while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n') src++;
    size_t n = strlen(src);
    while (n > 0 && (src[n - 1] == ' ' || src[n - 1] == '\t' || src[n - 1] == '\r' || src[n - 1] == '\n')) n--;
    if (n == 0) return false;
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
    return true;
}

static void json_write_str(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { fputc('\\', f); fputc(*s, f); }
        else if (*s == '\n') fputs("\\n", f);
        else if (*s == '\r') fputs("\\r", f);
        else if (*s == '\t') fputs("\\t", f);
        else fputc(*s, f);
    }
    fputc('"', f);
}

static void history_save(void) {
    if (!g_history_path[0]) return;
    FILE *f = fopen(g_history_path, "w");
    if (!f) return;
    fputs("[\n", f);
    for (int i = 0; i < g_history_count; i++) {
        const task_record *r = &g_history[i];
        fputs("  {\"title\":", f);
        json_write_str(f, r->title);
        fputs(",\"created_at\":", f);
        json_write_str(f, r->created_at);
        fputs(",\"finished_at\":", f);
        json_write_str(f, r->finished_at);
        fprintf(f, ",\"sessions\":%d,\"focus_seconds\":%.0f}", r->sessions, r->focus_seconds);
        fputs(i + 1 < g_history_count ? ",\n" : "\n", f);
    }
    fputs("]\n", f);
    fclose(f);
}

/* Read a JSON string value for a key from one line of the history file. */
static bool json_get_str(const char *p, const char *end, const char *key, char *out, size_t cap) {
    char pat[48];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *q = strstr(p, pat);
    if (!q || q >= end) return false;
    q += strlen(pat);
    while (q < end && *q != ':') q++;
    if (q >= end) return false;
    while (q < end && *q != '"') q++;
    if (q >= end) return false;
    q++;
    size_t n = 0;
    while (q < end && *q != '"') {
        char c = *q++;
        if (c == '\\' && q < end) {
            char e = *q++;
            c = e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e;
        }
        if (n + 1 < cap) out[n++] = c;
    }
    if (cap) out[n] = 0;
    return true;
}

static bool json_get_num(const char *p, const char *end, const char *key, double *out) {
    char pat[48];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *q = strstr(p, pat);
    if (!q || q >= end) return false;
    q += strlen(pat);
    while (q < end && *q != ':') q++;
    if (q >= end) return false;
    *out = strtod(q + 1, NULL);
    return true;
}

void history_load(void) {
    g_history_count = 0;
    if (!g_history_path[0]) return;
    FILE *f = fopen(g_history_path, "r");
    if (!f) return;
    char line[2048];
    while (fgets(line, sizeof line, f) && g_history_count < TASK_HISTORY_MAX) {
        const char *open = strchr(line, '{');
        if (!open) continue;
        const char *end = strrchr(line, '}');
        if (!end || end <= open) continue;
        task_record *r = &g_history[g_history_count];
        memset(r, 0, sizeof *r);
        if (!json_get_str(open, end, "title", r->title, sizeof r->title) || !r->title[0]) continue;
        json_get_str(open, end, "created_at", r->created_at, sizeof r->created_at);
        json_get_str(open, end, "finished_at", r->finished_at, sizeof r->finished_at);
        double v = 0;
        if (json_get_num(open, end, "sessions", &v) && v > 0) r->sessions = (int)v;
        if (json_get_num(open, end, "focus_seconds", &v) && v > 0) r->focus_seconds = v;
        g_history_count++;
    }
    fclose(f);
}

void task_start(app_state *s) {
    char title[TASK_TITLE_MAX];
    if (!trim_title(title, sizeof title, s->task_input)) return;
    snprintf(s->task_title, sizeof s->task_title, "%s", title);
    now_iso(s->task_created, sizeof s->task_created);
    s->task_sessions = 0;
    s->task_focus_seconds = 0;
    s->task_input[0] = 0;
}

/* Move the current task to the history file. */
void task_finish(app_state *s) {
    if (!s->task_title[0]) return;
    if (g_history_count >= TASK_HISTORY_MAX) {
        memmove(&g_history[0], &g_history[1], sizeof(g_history[0]) * (size_t)(TASK_HISTORY_MAX - 1));
        g_history_count = TASK_HISTORY_MAX - 1;
    }
    task_record *r = &g_history[g_history_count++];
    memset(r, 0, sizeof *r);
    snprintf(r->title, sizeof r->title, "%s", s->task_title);
    snprintf(r->created_at, sizeof r->created_at, "%s", s->task_created);
    now_iso(r->finished_at, sizeof r->finished_at);
    r->sessions = s->task_sessions;
    r->focus_seconds = s->task_focus_seconds;
    history_save();
    s->task_title[0] = 0;
    s->task_created[0] = 0;
    s->task_sessions = 0;
    s->task_focus_seconds = 0;
}

void task_drop(app_state *s) {
    s->task_title[0] = 0;
    s->task_created[0] = 0;
    s->task_sessions = 0;
    s->task_focus_seconds = 0;
}

/* "2026-12-17T12:05:00" -> "2026-12-17 12:05" */
void fmt_when(char *out, size_t cap, const char *iso) {
    snprintf(out, cap, "%.16s", iso);
    for (char *p = out; *p; p++) if (*p == 'T') *p = ' ';
}
