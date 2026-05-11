// Tiny Win32 launcher — has no Qt dependencies, no C++ runtime, ~10 KB.
// Locates dll/ShopManager-app.exe (relative to itself) and starts it,
// passing the working directory so its Qt DLLs (in the same dll/ folder)
// load normally. The launcher exits as soon as the app is spawned.

#include <windows.h>

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int nShow)
{
    (void)hInst; (void)hPrev; (void)cmdLine; (void)nShow;

    wchar_t exePath[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exePath, MAX_PATH))
        return 1;

    // Truncate at the last slash to get the launcher's directory
    wchar_t* lastSlash = exePath;
    for (wchar_t* p = exePath; *p; ++p) {
        if (*p == L'\\' || *p == L'/') lastSlash = p;
    }
    *lastSlash = 0;

    wchar_t appExe[MAX_PATH * 2];
    wchar_t workDir[MAX_PATH * 2];
    wchar_t cmdBuf[MAX_PATH * 2 + 4];
    wsprintfW(appExe,  L"%s\\dll\\ShopManager-app.exe", exePath);
    wsprintfW(workDir, L"%s\\dll", exePath);
    wsprintfW(cmdBuf,  L"\"%s\"", appExe);

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    BOOL ok = CreateProcessW(
        appExe,    // explicit application path
        cmdBuf,    // command line (writable buffer)
        NULL, NULL,
        FALSE,     // do not inherit handles
        0,         // no special creation flags
        NULL,      // inherit environment
        workDir,   // working directory = dll/, so Qt DLLs resolve
        &si, &pi);

    if (!ok) {
        wchar_t msg[1024];
        wsprintfW(msg,
            L"Failed to launch:\n%s\n\nError code: %lu\n\n"
            L"Make sure the dll/ folder is present next to ShopManager.exe.",
            appExe, GetLastError());
        MessageBoxW(NULL, msg, L"ShopManager", MB_ICONERROR);
        return 1;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}
