/* Paths beside the executable and in the assets folder. */
#include "app.h"

#ifdef _WIN32
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

/* Folder of the running executable. Portability: files beside the binary. */
bool exe_dir(char *out, size_t cap) {
#ifdef _WIN32
    DWORD n = GetModuleFileNameA(NULL, out, (DWORD)cap);
    if (n == 0 || (size_t)n >= cap) return false;
#elif defined(__linux__)
    ssize_t n = readlink("/proc/self/exe", out, cap - 1);
    if (n <= 0 || (size_t)n >= cap - 1) return false;
    out[n] = 0;
#else
    (void)out; (void)cap;
    return false;
#endif
    char *slash = strrchr(out, '/');
#ifdef _WIN32
    char *bs = strrchr(out, '\\');
    if (bs && (!slash || bs > slash)) slash = bs;
#endif
    if (!slash) return false;
    *slash = 0;
    return true;
}

/* Find a file in assets/, near the working folder or beside the executable. */
bool asset_path(char *out, size_t cap, const char *name) {
    static const char *const dirs[] = { "assets", "../assets", "../../assets" };
    for (size_t d = 0; d < sizeof dirs / sizeof dirs[0]; d++) {
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dirs[d], name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        fclose(f);
        if (strlen(path) >= cap) return false;
        snprintf(out, cap, "%s", path);
        return true;
    }
    char exe[1024];
    if (!exe_dir(exe, sizeof exe)) return false;
    char path[1024];
#ifdef _WIN32
    snprintf(path, sizeof path, "%s\\assets\\%s", exe, name);
#else
    snprintf(path, sizeof path, "%s/assets/%s", exe, name);
#endif
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    if (strlen(path) >= cap) return false;
    snprintf(out, cap, "%s", path);
    return true;
}
