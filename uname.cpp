#include "listeners.h"
#include <windows.h>
#include <iostream>
#include <string>
#include <sstream>
#include <sysinfoapi.h>

// get windows build number (registry)
static std::wstring GetBuildNumber() {
    HKEY hKey;
    std::wstring result = L"";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[256];
        DWORD size = sizeof(buf);
        if (RegQueryValueExW(hKey, L"CurrentBuildNumber", NULL, NULL,
                (LPBYTE)buf, &size) == ERROR_SUCCESS) {
            result = buf;
        }
        RegCloseKey(hKey);
    }
    return result;
}

// get ub
static std::wstring GetUBR() {
    HKEY hKey;
    DWORD ubr = 0;
    DWORD size = sizeof(ubr);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExW(hKey, L"UBR", NULL, NULL, (LPBYTE)&ubr, &size);
        RegCloseKey(hKey);
    }
    return std::to_wstring(ubr);
}

// get product name
static std::wstring GetProductName() {
    HKEY hKey;
    std::wstring result = L"Windows";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[256];
        DWORD size = sizeof(buf);
        if (RegQueryValueExW(hKey, L"ProductName", NULL, NULL,
                (LPBYTE)buf, &size) == ERROR_SUCCESS) {
            result = buf;
        }
        RegCloseKey(hKey);
    }
    return result;
}

void RunUname() {
    OSVERSIONINFOEXW osvi;
    ZeroMemory(&osvi, sizeof(osvi));
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    GetVersionExW((OSVERSIONINFOW*)&osvi);

    // build + ubr
    std::wstring build = GetBuildNumber();
    std::wstring ubr = GetUBR();
    std::wstring product = GetProductName();

    // architecture
    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    std::wstring arch;
    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: arch = L"x86_64"; break;
        case PROCESSOR_ARCHITECTURE_ARM64: arch = L"aarch64"; break;
        case PROCESSOR_ARCHITECTURE_INTEL: arch = L"x86"; break;
        case PROCESSOR_ARCHITECTURE_ARM:   arch = L"arm"; break;
        default: arch = L"unknown"; break;
    }

    // kernel version string
    std::wstringstream ss;
    ss << L"Windows NT " << osvi.dwMajorVersion << L"." << osvi.dwMinorVersion;
    if (!build.empty()) {
        ss << L"." << build;
        if (!ubr.empty() && ubr != L"0") ss << L"." << ubr;
    }
    ss << L" " << arch << L" — " << product;

    std::wcout << ss.str() << L"\n";
}