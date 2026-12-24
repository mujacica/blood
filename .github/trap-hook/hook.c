// Appends one record per fatal trap to $TRAP_REPORT, a file opened before main runs, then
// writes "hook ran" to stderr when there is one, so the log shows it after the backtrace.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { uint32_t size, kind; const char *kind_name, *message, *function, *location; } BloodTrapInfo;
typedef void (*BloodTrapHook)(const BloodTrapInfo *);

#ifdef _WIN32
#include <windows.h>
extern BloodTrapHook blood_trap_hook_set(BloodTrapHook);
static HANDLE report = INVALID_HANDLE_VALUE;
static void put(HANDLE h, const char *s, int n) { DWORD w; WriteFile(h, s, (DWORD)n, &w, NULL); }
static HANDLE std_err(void) {
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    return h == INVALID_HANDLE_VALUE ? NULL : h;
}
#define REPORT report
#define ERR std_err()
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
static int report = -1;
static void put(intptr_t fd, const char *s, int n) { (void)!write((int)fd, s, (size_t)n); }
#define REPORT report
#define ERR (fcntl(2, F_GETFD) == -1 ? 0 : 2)
#define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

static void on_trap(const BloodTrapInfo *t) {
    // Slow on purpose: a second thread that traps meanwhile must not end the process.
    SLEEP_MS(300);
    char line[1024];
    int n = snprintf(line, sizeof line, "kind=%u kind_name=%s function=%s location=%s stderr=%s message=%s\n",
                     t->kind, t->kind_name, t->function, t->location ? t->location : "-",
                     ERR ? "open" : "none", t->message);
    put(REPORT, line, n);
    if (ERR) put(ERR, "hook ran\n", 9);
}

__attribute__((constructor)) static void install(void) {
    const char *path = getenv("TRAP_REPORT");
    if (!path) return;
#ifdef _WIN32
    report = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (report == INVALID_HANDLE_VALUE) return;
    blood_trap_hook_set(on_trap);
#else
    report = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (report < 0) return;
    // Found at run time, as a reporter that is optional about Blood would.
    BloodTrapHook (*set)(BloodTrapHook) = (BloodTrapHook (*)(BloodTrapHook))dlsym(RTLD_DEFAULT, "blood_trap_hook_set");
    if (set) set(on_trap);
#endif
}
