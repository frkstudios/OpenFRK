#include "listeners.h"
#include <iostream>
#include <string>

typedef void (*RunRustMouseFn)();

void RunMouseListener(const std::wstring& logPath) {
    (void)logPath;

    HMODULE hMod = LoadLibraryW(L"rust_mouse.dll");
    if (!hMod) {
        std::wcout << L"<*> Failed to load rust_mouse.dll. Error: " << GetLastError() << L"\n";
        return;
    }

    RunRustMouseFn runFn = reinterpret_cast<RunRustMouseFn>(
        GetProcAddress(hMod, "run_rust_mouse_listener")
    );

    if (!runFn) {
        std::wcout << L"<*> Failed to find run_rust_mouse_listener in rust_mouse.dll.\n";
        FreeLibrary(hMod);
        return;
    }

    runFn();

    FreeLibrary(hMod);
}
