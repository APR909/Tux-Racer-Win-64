/* Portable launcher: the game and DLLs live together under runtime/, while
 * data and player settings stay beside this launcher. No PATH changes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

#define PATH_CAPACITY 32768
static wchar_t root[PATH_CAPACITY], game[PATH_CAPACITY], command[PATH_CAPACITY];

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR unused, int show)
{
    DWORD length, exit_code = 1;
    wchar_t *slash;
    const wchar_t *args, *raw = GetCommandLineW();
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    (void)instance; (void)previous; (void)unused; (void)show;
    length = GetModuleFileNameW(NULL, root, PATH_CAPACITY);
    if (!length || length >= PATH_CAPACITY || !(slash = wcsrchr(root, L'\\'))) goto error;
    if (slash == root + 2 && root[1] == L':') slash[1] = L'\0';
    else *slash = L'\0';
    if (wcslen(root) + wcslen(L"\\runtime\\TuxRacerWin.exe") + 1 >= PATH_CAPACITY) goto error;
    wcscpy(game, root);
    wcscat(game, L"\\runtime\\TuxRacerWin.exe");

    /* Preserve original command-line arguments, including their quoting. */
    args = raw;
    if (*args == L'"') { ++args; while (*args && *args != L'"') ++args; if (*args) ++args; }
    else { while (*args && *args != L' ' && *args != L'\t') ++args; }
    while (*args == L' ' || *args == L'\t') ++args;
    if (wcslen(game) + wcslen(args) + 5 >= PATH_CAPACITY) goto error;
    wcscpy(command, L"\""); wcscat(command, game); wcscat(command, L"\"");
    if (*args) { wcscat(command, L" "); wcscat(command, args); }
    ZeroMemory(&startup, sizeof(startup)); startup.cb = sizeof(startup);
    ZeroMemory(&process, sizeof(process));
    if (!CreateProcessW(game, command, NULL, NULL, FALSE, 0, NULL, root, &startup, &process)) goto error;
    CloseHandle(process.hThread);
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hProcess);
    return (int)exit_code;
error:
    MessageBoxW(NULL, L"Cannot start Tux Racer. Extract the entire ZIP and keep the runtime and data folders next to TuxRacerWin.exe.",
                L"Tux Racer Win", MB_OK | MB_ICONERROR);
    return 1;
}
