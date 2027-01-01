#include "listeners.h"
#include <windows.h>
#include <iostream>
#include <string>
#include <sstream>

static DWORD ReadRegDword(HKEY hKey, const wchar_t* valueName, DWORD defaultValue = 0) {
    DWORD val = defaultValue, size = sizeof(val);
    RegQueryValueExW(hKey, valueName, NULL, NULL, (LPBYTE)&val, &size);
    return val;
}

static std::wstring ReadRegString(HKEY hKey, const wchar_t* valueName, const wchar_t* defaultValue = L"") {
    wchar_t buf[256];
    DWORD size = sizeof(buf);
    if (RegQueryValueExW(hKey, valueName, NULL, NULL, (LPBYTE)buf, &size) == ERROR_SUCCESS) {
        return buf;
    }
    return defaultValue;
}

void RunUname() {
    HKEY hKey = nullptr;
    DWORD major = 10, minor = 0, build = 0, ubr = 0;
    std::wstring product = L"Windows 11";

    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        major = ReadRegDword(hKey, L"CurrentMajorVersionNumber", 10);
        minor = ReadRegDword(hKey, L"CurrentMinorVersionNumber", 0);
        std::wstring buildStr = ReadRegString(hKey, L"CurrentBuildNumber", L"0");
        build = _wtoi(buildStr.c_str());
        ubr = ReadRegDword(hKey, L"UBR", 0);
        RegCloseKey(hKey);
    }

    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    std::wstring arch = L"x86_64";
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_INTEL) arch = L"x86";
    else if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64) arch = L"aarch64";

    std::wcout << L"Windows NT " << major << L"." << minor << L"." << build << L"." << ubr
               << L" " << arch << L" - " << product << L"\n";
}
