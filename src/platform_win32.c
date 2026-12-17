/* Windows: borderless window, tray icon, app icon, and MCI sound. */
#include "app.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <mmsystem.h>

#define WM_APP_TRAY (WM_APP + 1)
#define TRAY_ID     1

static WNDPROC g_prev_wndproc;
static HWND g_hwnd;
static HICON g_icon_big, g_icon_small;
static bool g_tray_added;
static app_state *g_app_state;

static void tray_remove(void) {
    if (g_tray_added && g_hwnd) {
        NOTIFYICONDATAW nid;
        memset(&nid, 0, sizeof nid);
        nid.cbSize = sizeof nid;
        nid.hWnd = g_hwnd;
        nid.uID = TRAY_ID;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        g_tray_added = false;
    }
}

static void tray_add(void) {
    if (g_tray_added || !g_hwnd) return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof nid);
    nid.cbSize = sizeof nid;
    nid.hWnd = g_hwnd;
    nid.uID = TRAY_ID;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_APP_TRAY;
    nid.hIcon = g_icon_small ? g_icon_small : LoadIconA(NULL, IDI_APPLICATION);
    wcscpy_s(nid.szTip, 128, L"p-timer");
    if (Shell_NotifyIconW(NIM_ADD, &nid)) g_tray_added = true;
}

static void tray_show_window(void) {
    if (!g_hwnd) return;
    ShowWindow(g_hwnd, IsIconic(g_hwnd) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(g_hwnd);
}

static void tray_menu(void) {
    if (!g_hwnd) return;
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    bool alarm_on = g_app_state && (g_app_state->alarm_current != ALARM_NONE || g_app_state->alarm_pending);
    AppendMenuW(menu, MF_STRING, 1, L"Show p-timer");
    AppendMenuW(menu, MF_STRING | (alarm_on ? 0 : MF_GRAYED), 2, L"Stop alarm");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, 3, L"Exit");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_hwnd);
    UINT cmd = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                    pt.x, pt.y, 0, g_hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
    if (cmd == 1) tray_show_window();
    else if (cmd == 2) { if (g_app_state) alarm_stop(g_app_state); }
    else if (cmd == 3) { tray_remove(); cui_app_quit(NULL); }
}

static float win_dpi_scale(HWND hwnd) {
    typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
    static GetDpiForWindowFn getdpi;
    static bool tried;
    if (!tried) {
        tried = true;
        HMODULE u = GetModuleHandleW(L"user32.dll");
        if (u) getdpi = (GetDpiForWindowFn)(void *)GetProcAddress(u, "GetDpiForWindow");
    }
    UINT dpi = 96;
    if (getdpi && hwnd) dpi = getdpi(hwnd);
    return dpi > 0 ? (float)dpi / 96.0f : 1.0f;
}

/* Handles what the OS frame would do: no non-client area, resize on the
 * border, drag on the custom title bar, and a maximized window that stops
 * at the work area instead of covering the taskbar. */
static LRESULT CALLBACK frame_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCALCSIZE:
        if (wp) return 0;
        break;
    case WM_NCHITTEST: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        RECT wr;
        if (!GetWindowRect(hwnd, &wr)) break;
        int x = pt.x - wr.left, y = pt.y - wr.top;
        int w = wr.right - wr.left, h = wr.bottom - wr.top;
        float sc = win_dpi_scale(hwnd);
        int border = (int)(7.0f * sc);
        if (!IsZoomed(hwnd) && !IsIconic(hwnd)) {
            bool left = x < border, right = x >= w - border;
            bool top = y < border, bottom = y >= h - border;
            if (top && left) return HTTOPLEFT;
            if (top && right) return HTTOPRIGHT;
            if (bottom && left) return HTBOTTOMLEFT;
            if (bottom && right) return HTBOTTOMRIGHT;
            if (left) return HTLEFT;
            if (right) return HTRIGHT;
            if (top) return HTTOP;
            if (bottom) return HTBOTTOM;
        }
        int tb = (int)(TITLEBAR_H * sc);
        int reserve = (int)(TITLEBAR_BTN_RESERVE * sc);
        if (y < tb && x < w - reserve) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_GETMINMAXINFO: {
        LRESULT res = CallWindowProcW(g_prev_wndproc, hwnd, msg, wp, lp);
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi;
        mi.cbSize = sizeof mi;
        if (GetMonitorInfoW(mon, &mi)) {
            mm->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
            mm->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
            mm->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
            mm->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
        }
        return res;
    }
    case WM_APP_TRAY: {
        UINT ev = (UINT)lp;
        if (ev == WM_LBUTTONUP || ev == WM_LBUTTONDBLCLK) tray_show_window();
        else if (ev == WM_RBUTTONUP || ev == WM_CONTEXTMENU) tray_menu();
        return 0;
    }
    default:
        break;
    }
    return CallWindowProcW(g_prev_wndproc, hwnd, msg, wp, lp);
}

void setup_borderless(void *native, int width, int height) {
    HWND hwnd = (HWND)native;
    g_prev_wndproc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)frame_proc);
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~(WS_CAPTION | WS_BORDER | WS_DLGFRAME | WS_THICKFRAME);
    style |= WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    float sc = win_dpi_scale(hwnd);
    SetWindowPos(hwnd, NULL, 0, 0, (int)(width * sc), (int)(height * sc),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}

/* No extra input handling needed on Windows: WM_NCHITTEST does the work. */
void platform_frame_input(cui_ctx *ui) { (void)ui; }

void platform_show_window(void *native) {
    HWND hwnd = (HWND)native;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}

/* Window icon from assets/icon.ico, then the tray icon. */
void platform_init(void *native, app_state *state) {
    g_hwnd = (HWND)native;
    g_app_state = state;
    if (!g_hwnd) return;
    char path[1024];
    if (asset_path(path, sizeof path, "icon.ico")) {
        g_icon_small = (HICON)LoadImageA(NULL, path, IMAGE_ICON,
                                         GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_LOADFROMFILE);
        g_icon_big = (HICON)LoadImageA(NULL, path, IMAGE_ICON,
                                       GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_LOADFROMFILE);
    }
    if (g_icon_small) SendMessageW(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icon_small);
    if (g_icon_big) SendMessageW(g_hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_icon_big);
    tray_add();
}

/* Hide the window; the tray icon keeps the app running in the background. */
void platform_hide_to_tray(void) {
    if (!g_hwnd) return;
    tray_add();
    ShowWindow(g_hwnd, SW_HIDE);
}

void platform_cleanup(void) {
    tray_remove();
    if (g_icon_small) DestroyIcon(g_icon_small);
    if (g_icon_big) DestroyIcon(g_icon_big);
    g_icon_small = g_icon_big = NULL;
    g_hwnd = NULL;
}

/* One MCI alias, so only one alarm sound can play at a time. */
void sound_start(const char *path, bool loop) {
    if (!path || !path[0]) return;
    char full[MAX_PATH];
    DWORD n = GetFullPathNameA(path, (DWORD)sizeof full, full, NULL);
    if (n == 0 || n >= sizeof full) return;
    for (char *p = full; *p; p++) if (*p == '/') *p = '\\';
    mciSendStringA("stop alarm", NULL, 0, NULL);
    mciSendStringA("close alarm", NULL, 0, NULL);
    char cmd[600];
    snprintf(cmd, sizeof cmd, "open \"%s\" type mpegvideo alias alarm", full);
    if (mciSendStringA(cmd, NULL, 0, NULL) == 0)
        mciSendStringA(loop ? "play alarm repeat" : "play alarm", NULL, 0, NULL);
}

void sound_stop(void) {
    mciSendStringA("stop alarm", NULL, 0, NULL);
    mciSendStringA("close alarm", NULL, 0, NULL);
}

bool sound_playing(void) {
    char mode[32] = { 0 };
    if (mciSendStringA("status alarm mode", mode, (UINT)sizeof mode, NULL) != 0) return false;
    return _stricmp(mode, "playing") == 0;
}

#endif /* _WIN32 */
