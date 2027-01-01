#include "listeners.h"
#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <chrono>

// matrix character pool
static const std::wstring kMatrixChars =
    L"0123456789"
    L"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    L"abcdefghijklmnopqrstuvwxyz"
    L"<>|=+-*%^~#@&$";

// enable ansi escape if available
static bool EnableAnsi() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) return false;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    return SetConsoleMode(hOut, mode) != 0;
}

// hide/show cursor
static void SetCursorVisible(bool visible) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci;
    if (GetConsoleCursorInfo(hOut, &ci)) {
        ci.bVisible = visible;
        SetConsoleCursorInfo(hOut, &ci);
    }
}

struct Column {
    int y;      // current head position
    int speed;  // how many cells per tick
    int length; // trail length
};

void RunMatrix() {
    g_shouldStop = false;

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(hOut, &info)) return;

    int width = info.srWindow.Right - info.srWindow.Left + 1;
    int height = info.srWindow.Bottom - info.srWindow.Top + 1;
    if (width <= 0 || height <= 0) return;

    bool ansi = EnableAnsi();

    // clear screen
    std::wcout << (ansi ? L"\x1b[2J\x1b[H" : L"");
    SetCursorVisible(false);

    // stop hook (ctrl+,)
    g_stopHook = SetWindowsHookExW(WH_KEYBOARD_LL, StopKeyProc, GetModuleHandleW(NULL), 0);

    std::wcout << L"</> Matrix stream active. Press Ctrl+, to stop.\n";
    Sleep(800);
    std::wcout << (ansi ? L"\x1b[2J\x1b[H" : L"");

    std::mt19937 rng(static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<int> charDist(0, (int)kMatrixChars.size() - 1);
    std::uniform_int_distribution<int> speedDist(1, 2);
    std::uniform_int_distribution<int> lenDist(6, 18);
    std::uniform_int_distribution<int> startDist(-height, 0);

    std::vector<Column> cols(width);
    for (int i = 0; i < width; ++i) {
        cols[i].y = startDist(rng);
        cols[i].speed = speedDist(rng);
        cols[i].length = lenDist(rng);
    }

    auto lastTick = std::chrono::steady_clock::now();

    while (!g_shouldStop) {
        // pump messages for stop hook
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                g_shouldStop = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (g_shouldStop) break;

        // timing: ~25 fps
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count() < 40) {
            Sleep(5);
            continue;
        }
        lastTick = now;

        for (int x = 0; x < width; ++x) {
            Column& c = cols[x];

            // draw head (bright green)
            if (c.y >= 0 && c.y < height) {
                wchar_t ch = kMatrixChars[charDist(rng)];
                if (ansi) {
                    std::wcout << L"\x1b[" << (c.y + 1) << L";" << (x + 1) << L"H"
                               << L"\x1b[1;92m" << ch << L"\x1b[0m";
                } else {
                    std::wcout << L"\x1b[" << (c.y + 1) << L";" << (x + 1) << L"H" << ch;
                }
            }

            // draw trail (dark green)
            for (int t = 1; t <= c.length; ++t) {
                int ty = c.y - t;
                if (ty >= 0 && ty < height) {
                    wchar_t ch = kMatrixChars[charDist(rng)];
                    if (ansi) {
                        std::wcout << L"\x1b[" << (ty + 1) << L";" << (x + 1) << L"H"
                                   << L"\x1b[2;32m" << ch << L"\x1b[0m";
                    } else {
                        std::wcout << L"\x1b[" << (ty + 1) << L";" << (x + 1) << L"H" << ch;
                    }
                }
            }

            // erase cell behind trail
            int eraseY = c.y - c.length - 1;
            if (eraseY >= 0 && eraseY < height) {
                if (ansi) {
                    std::wcout << L"\x1b[" << (eraseY + 1) << L";" << (x + 1) << L"H \x1b[0m";
                } else {
                    std::wcout << L"\x1b[" << (eraseY + 1) << L";" << (x + 1) << L"H ";
                }
            }

            // advance head
            c.y += c.speed;
            if (c.y - c.length > height) {
                c.y = startDist(rng);
                c.speed = speedDist(rng);
                c.length = lenDist(rng);
            }
        }

        std::wcout.flush();
        Sleep(20);
    }

    // cleanup
    if (g_stopHook) {
        UnhookWindowsHookEx(g_stopHook);
        g_stopHook = NULL;
    }

    std::wcout << (ansi ? L"\x1b[0m\x1b[2J\x1b[H" : L"");
    SetCursorVisible(true);
    std::wcout << L"<\\> Matrix stream stopped.\n";
}
