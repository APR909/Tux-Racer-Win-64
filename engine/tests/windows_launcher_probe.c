/* Launched instead of the game in CI: verify cwd and argument forwarding. */
#include <windows.h>
#include <wchar.h>
int wmain(int argc, wchar_t **argv)
{
    HANDLE file;
    DWORD written;
    const char ok[] = "launcher probe ok\n";
    if (argc != 2 || wcscmp(argv[1], L"hello spaced") != 0) return 2;
    file = CreateFileW(L"launcher-test.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 3;
    if (!WriteFile(file, ok, sizeof(ok)-1, &written, NULL) || written != sizeof(ok)-1) { CloseHandle(file); return 4; }
    CloseHandle(file);
    return 0;
}
