#include "listeners.h"
#include <iostream>
#include <string>

static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        MSLLHOOKSTRUCT* pMs = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

        switch (wParam) {
            case WM_LBUTTONDOWN:
                std::wcout << L"[MOUSE] LEFT DOWN  @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_LBUTTONUP:
                std::wcout << L"[MOUSE] LEFT UP    @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_RBUTTONDOWN:
                std::wcout << L"[MOUSE] RIGHT DOWN @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_RBUTTONUP:
                std::wcout << L"[MOUSE] RIGHT UP   @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_MBUTTONDOWN:
                std::wcout << L"[MOUSE] MIDDLE DOWN @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_MBUTTONUP:
                std::wcout << L"[MOUSE] MIDDLE UP   @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                break;
            case WM_MOUSEWHEEL:
                {
                    short delta = HIWORD(pMs->mouseData);
                    std::wcout << L"[MOUSE] WHEEL " << (delta > 0 ? L"UP" : L"DOWN")
                               << L" (" << delta << L") @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                }
                break;
            case WM_XBUTTONDOWN:
            case WM_XBUTTONUP:
                {
                    WORD xButton = HIWORD(pMs->mouseData);
                    std::wcout << L"[MOUSE] XBUTTON " << (xButton == XBUTTON1 ? L"1" : L"2")
                               << (wParam == WM_XBUTTONDOWN ? L" DOWN" : L" UP")
                               << L" @ (" << pMs->pt.x << L", " << pMs->pt.y << L")\n";
                }
                break;
            case WM_MOUSEMOVE:
                break;
        }
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void RunMouseListener(const std::wstring& logPath) {
    (void)logPath;
    g_shouldStop = false;

    HHOOK mouseHook = SetWindowsHookExW(WH_MOUSE_LL, MouseProc, GetModuleHandleW(NULL), 0);
    if (!mouseHook) {
        std::wcout << L"<*> Failed to install mouse hook. Error: " << GetLastError() << L"\n";
        return;
    }

    g_stopHook = SetWindowsHookExW(WH_KEYBOARD_LL, StopKeyProc, GetModuleHandleW(NULL), 0);

    std::wcout << L"</> Mouse listener active. Press Ctrl+, to stop.\n";

    MSG msg;
    while (!g_shouldStop && GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_stopHook) {
        UnhookWindowsHookEx(g_stopHook);
        g_stopHook = NULL;
    }
    UnhookWindowsHookEx(mouseHook);
    std::wcout << L"<\\> Mouse listener stopped.\n";
}