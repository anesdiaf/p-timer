/* Linux/X11: borderless window, resize and move, and sound playback. */
#include "app.h"

#ifdef __linux__

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t g_sound_pid = -1;
static Display *g_xdpy;
static Window g_xwin;
static Atom g_x_move_resize;
static bool g_prev_left_down;

static void x11_move_resize(int dir) {
    if (!g_xdpy || !g_xwin || !g_x_move_resize) return;
    Window root_ret, child_ret;
    int rx = 0, ry = 0, wx = 0, wy = 0;
    unsigned int mask = 0;
    XQueryPointer(g_xdpy, g_xwin, &root_ret, &child_ret, &rx, &ry, &wx, &wy, &mask);
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xclient.type = ClientMessage;
    ev.xclient.window = g_xwin;
    ev.xclient.message_type = g_x_move_resize;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = rx;
    ev.xclient.data.l[1] = ry;
    ev.xclient.data.l[2] = dir;     /* EWMH _NET_WM_MOVERESIZE direction */
    ev.xclient.data.l[3] = 1;       /* source: normal application */
    ev.xclient.data.l[4] = 1;       /* button */
    XSendEvent(g_xdpy, DefaultRootWindow(g_xdpy), False,
               SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XFlush(g_xdpy);
}

void setup_borderless(void *native, int width, int height) {
    (void)width;
    (void)height;
    g_xwin = (Window)(uintptr_t)native;
    g_xdpy = XOpenDisplay(NULL);
    if (!g_xdpy) return;
    /* _MOTIF_WM_HINTS: flags 2 = decorations, decorations 0 = no frame */
    Atom motif = XInternAtom(g_xdpy, "_MOTIF_WM_HINTS", False);
    struct {
        unsigned long flags, functions, decorations;
        long input_mode;
        unsigned long status;
    } hints = { 2, 0, 0, 0, 0 };
    XChangeProperty(g_xdpy, g_xwin, motif, motif, 32, PropModeReplace, (unsigned char *)&hints, 5);
    g_x_move_resize = XInternAtom(g_xdpy, "_NET_WM_MOVERESIZE", False);
    XMapWindow(g_xdpy, g_xwin);
    XFlush(g_xdpy);
}

/* No hit-test on X11: a press on the border or the title bar asks the window
 * manager to start a resize or a move, as a decorated window would. */
void platform_frame_input(cui_ctx *ui) {
    bool down = cui_mouse_down(ui, CUI_MOUSE_LEFT);
    if (down && !g_prev_left_down && g_xdpy && g_xwin) {
        cui_vec2 m = cui_mouse_pos(ui);
        cui_vec2 vp = cui_viewport_size(ui);
        const float b = 7.0f;
        bool left = m.x < b, right = m.x > vp.x - b;
        bool top = m.y < b, bottom = m.y > vp.y - b;
        int dir = -1;
        if (top && left) dir = 0;
        else if (top && right) dir = 2;
        else if (bottom && left) dir = 5;
        else if (bottom && right) dir = 6;
        else if (top) dir = 1;
        else if (right) dir = 3;
        else if (bottom) dir = 4;
        else if (left) dir = 7;
        else if (m.y < TITLEBAR_H && m.x < vp.x - TITLEBAR_BTN_RESERVE) dir = 8;
        if (dir >= 0) x11_move_resize(dir);
    }
    g_prev_left_down = down;
}

/* Spawn one player process; killing it stops the sound. */
void sound_start(const char *path, bool loop) {
    sound_stop();
    if (!path || !path[0]) return;
    static const char *const progs[] = { "mpv", "ffplay", "mpg123", "cvlc" };
    static const char *const checks[] = {
        "command -v mpv >/dev/null 2>&1", "command -v ffplay >/dev/null 2>&1",
        "command -v mpg123 >/dev/null 2>&1", "command -v cvlc >/dev/null 2>&1",
    };
    int pick = -1;
    for (int i = 0; i < 4; i++) {
        if (system(checks[i]) == 0) { pick = i; break; }
    }
    if (pick < 0) return;
    pid_t pid = fork();
    if (pid != 0) return;
    int dv = open("/dev/null", O_WRONLY);
    if (dv >= 0) { dup2(dv, 1); dup2(dv, 2); close(dv); }
    if (pick == 0) {
        if (loop) execlp("mpv", "mpv", "--no-video", "--really-quiet", "--loop=inf", path, (char *)NULL);
        else execlp("mpv", "mpv", "--no-video", "--really-quiet", path, (char *)NULL);
    } else if (pick == 1) {
        if (loop) execlp("ffplay", "ffplay", "-nodisp", "-loglevel", "quiet", "-loop", "0", path, (char *)NULL);
        else execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet", path, (char *)NULL);
    } else if (pick == 2) {
        if (loop) execlp("mpg123", "mpg123", "-q", "--loop", "-1", path, (char *)NULL);
        else execlp("mpg123", "mpg123", "-q", path, (char *)NULL);
    } else {
        if (loop) execlp("cvlc", "cvlc", "--intf", "dummy", "--loop", path, (char *)NULL);
        else execlp("cvlc", "cvlc", "--play-and-exit", "--intf", "dummy", path, (char *)NULL);
    }
    _exit(127);
}

void sound_stop(void) {
    if (g_sound_pid > 0) {
        kill(g_sound_pid, SIGTERM);
        waitpid(g_sound_pid, NULL, 0);
        g_sound_pid = -1;
    }
}

bool sound_playing(void) {
    if (g_sound_pid <= 0) return false;
    int st;
    if (waitpid(g_sound_pid, &st, WNOHANG) == 0) return true;
    g_sound_pid = -1;
    return false;
}

void platform_show_window(void *native) { (void)native; }
void platform_init(void *native, app_state *state) { (void)native; (void)state; }
void platform_hide_to_tray(void) { cui_app_minimize(NULL); }
void platform_cleanup(void) {}

#endif /* __linux__ */

