// nostderr EXE ARGS...: runs EXE detached, with no console and no standard handles at all,
// waits for it, and exits with its exit code.
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(int argc, char **argv) {
    char cmd[4096] = "";
    for (int i = 1; i < argc; i++) {
        strcat_s(cmd, sizeof cmd, "\"");
        strcat_s(cmd, sizeof cmd, argv[i]);
        strcat_s(cmd, sizeof cmd, i + 1 < argc ? "\" " : "\"");
    }
    STARTUPINFOA si = { sizeof si };
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = si.hStdOutput = si.hStdError = NULL;
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "CreateProcess failed: %lu\n", GetLastError());
        return 2;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    printf("exit %lu\n", code);
    return (int)code;
}
