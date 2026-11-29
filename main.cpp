// main.cpp: standalone entry point for Dynamic Island (no Windhawk required).
//
// Replaces Windhawk's tool-mod launcher. It starts the island, live-reloads
// settings.ini when you save it, and exits when you pick "Exit Dynamic Island"
// from the island's right-click menu.
#include <windows.h>

#include "windhawk_shim.h"

// The original mod's lifecycle callbacks, defined in dynamic_island_standalone.cpp.
BOOL WhTool_ModInit();
void WhTool_ModSettingsChanged();
void WhTool_ModUninit();

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    // Per-monitor DPI awareness, so the island renders crisp instead of being
    // bitmap-stretched by Windows on scaled (125%, 150%, 4K) displays.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // One copy at a time.
    HANDLE instance = CreateMutexW(nullptr, TRUE, L"Local\\DynamicIslandStandalone");
    if (instance && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(instance);
        return 0;
    }

    if (GetFileAttributesW(whshim::SettingsPath().c_str()) == INVALID_FILE_ATTRIBUTES) {
        const std::wstring msg =
            L"settings.ini was not found next to DynamicIsland.exe:\n\n" + whshim::SettingsPath();
        MessageBoxW(nullptr, msg.c_str(), L"Dynamic Island", MB_ICONERROR);
        if (instance) CloseHandle(instance);
        return 1;
    }

    // Create this thread's message queue now, so the "Exit" menu item's
    // PostThreadMessage(WM_QUIT) always has somewhere to land.
    MSG msg;
    PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    whshim::g_mainThreadId = GetCurrentThreadId();

    whshim::Init();
    if (!WhTool_ModInit()) {
        MessageBoxW(nullptr, L"Dynamic Island failed to start. Run Sysinternals DebugView to see the log.",
                    L"Dynamic Island", MB_ICONERROR);
        if (instance) CloseHandle(instance);
        return 1;
    }

    // Watch the .exe folder so edits to settings.ini apply without a restart.
    HANDLE change = FindFirstChangeNotificationW(
        whshim::ExeDir().c_str(), FALSE,
        FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME);
    const bool watching = change != INVALID_HANDLE_VALUE;
    FILETIME lastWrite = whshim::SettingsWriteTime();

    bool running = true;
    while (running) {
        const DWORD result = MsgWaitForMultipleObjects(watching ? 1 : 0, &change, FALSE,
                                                       INFINITE, QS_ALLINPUT);
        if (watching && result == WAIT_OBJECT_0) {
            FindNextChangeNotification(change);
            Sleep(150);  // let the editor finish writing
            const FILETIME now = whshim::SettingsWriteTime();
            if (CompareFileTime(&now, &lastWrite) != 0) {
                lastWrite = now;
                whshim::ReloadSettings();
                WhTool_ModSettingsChanged();
            }
            continue;
        }

        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (watching) {
        FindCloseChangeNotification(change);
    }
    WhTool_ModUninit();

    if (instance) {
        ReleaseMutex(instance);
        CloseHandle(instance);
    }
    return 0;
}
