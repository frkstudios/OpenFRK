#include <windows.h>
#include <gdiplus.h>
#include <wincrypt.h>
#include <wtsapi32.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <winver.h>
#include <iphlpapi.h>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <atomic>
#include <ctime>

#include "listeners.h"

#pragma comment (lib,"Gdiplus.lib")
#pragma comment (lib,"Version.lib")
#pragma comment (lib,"Psapi.lib")
#pragma comment (lib,"Advapi32.lib")
#pragma comment (lib,"iphlpapi.lib")
#pragma comment (lib,"ws2_32.lib")
#pragma comment (lib,"Wtsapi32.lib")

using namespace Gdiplus;
namespace fs = std::filesystem;

ULONG_PTR gdiplusToken;

std::atomic<bool> g_shouldStop(false);
HHOOK g_stopHook = NULL;

// initialize gdi+
void InitGDIPlus() {
    GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
}

// shutdown gdi+
void ShutdownGDIPlus() {
    GdiplusShutdown(gdiplusToken);
}

// check if ctrl is down
bool IsCtrlDown() {
    return (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
}

// silent hook for ctrl+,
LRESULT CALLBACK StopKeyProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT* pKb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            if (pKb->vkCode == VK_OEM_COMMA && IsCtrlDown()) {
                std::wcout << L"\n[*] Ctrl+, detected. Stopping listener...\n";
                g_shouldStop = true;
                PostQuitMessage(0);
                return 1;
            }
        }
    }
    return CallNextHookEx(g_stopHook, nCode, wParam, lParam);
}

// ctrl+c fallback stop handler
BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_BREAK_EVENT || ctrlType == CTRL_CLOSE_EVENT) {
        g_shouldStop = true;
        PostQuitMessage(0);
        return TRUE;
    }
    return FALSE;
}

// save icon as png
bool SaveIconToPng(HICON hIcon, const std::wstring& filePath) {
    Bitmap* bmp = Bitmap::FromHICON(hIcon);
    if (!bmp) return false;

    CLSID pngClsid;
    CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &pngClsid);

    Status status = bmp->Save(filePath.c_str(), &pngClsid, NULL);
    delete bmp;
    return status == Ok;
}

// extract icons from file
void ExtractIconsFromFile(const std::wstring& filePath, const std::wstring& outputDir, int& totalExtracted) {
    int iconCount = ExtractIconExW(filePath.c_str(), -1, NULL, NULL, 0);
    if (iconCount <= 0) return;

    std::wstring baseName = fs::path(filePath).stem().wstring();

    for (int i = 0; i < iconCount; ++i) {
        HICON largeIcon = NULL;
        ExtractIconExW(filePath.c_str(), i, &largeIcon, NULL, 1);

        if (largeIcon) {
            std::wstring fileName = outputDir + L"\\" + baseName + L"_icon_" + std::to_wstring(i) + L".png";
            if (SaveIconToPng(largeIcon, fileName)) {
                totalExtracted++;
            }
            DestroyIcon(largeIcon);
        }
    }
}

// run embedded base64 script
void GenerateHtmlBase64(const std::wstring& imagePath, const std::wstring& txtPath) {
    HRSRC hRes = FindResourceW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(2), MAKEINTRESOURCEW(10));
    if (!hRes) {
        std::wcout << L"<*> Embedded PowerShell script not found.\n";
        return;
    }

    HGLOBAL hResData = LoadResource(NULL, hRes);
    if (!hResData) return;

    DWORD size = SizeofResource(NULL, hRes);
    void* pData = LockResource(hResData);

    wchar_t tempPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    std::wstring tempScriptPath = std::wstring(tempPath) + L"openfrk_temp.ps1";

    std::ofstream outFile(std::filesystem::path(tempScriptPath), std::ios::binary);
    outFile.write(static_cast<char*>(pData), size);
    outFile.close();

    std::wstring psCommand = L"powershell -NoProfile -ExecutionPolicy Bypass -File \"" + tempScriptPath + L"\" -ImagePath \"" + imagePath + L"\" -TxtPath \"" + txtPath + L"\"";
    _wsystem(psCommand.c_str());

    DeleteFileW(tempScriptPath.c_str());
}

// run embedded godmode script
void RunGodMode(const std::wstring& outputDir) {
    HRSRC hRes = FindResourceW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(3), MAKEINTRESOURCEW(10));
    if (!hRes) {
        std::wcout << L"<*> GodMode script not found.\n";
        return;
    }

    HGLOBAL hResData = LoadResource(NULL, hRes);
    DWORD size = SizeofResource(NULL, hRes);
    void* pData = LockResource(hResData);

    wchar_t tempPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    std::wstring tempScriptPath = std::wstring(tempPath) + L"openfrk_temp_two.ps1";

    std::ofstream outFile(std::filesystem::path(tempScriptPath), std::ios::binary);
    outFile.write(static_cast<char*>(pData), size);
    outFile.close();

    std::wstring psCommand = L"powershell -NoProfile -ExecutionPolicy Bypass -File \"" + tempScriptPath + L"\" -OutputDir \"" + outputDir + L"\" -VerboseOutput";

    std::wcout << L"</> Extracting GodMode shortcuts...\n";
    _wsystem(psCommand.c_str());

    DeleteFileW(tempScriptPath.c_str());
}

// print embedded project info
void PrintProjectInfo() {
    HRSRC hRes = FindResourceW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(4), MAKEINTRESOURCEW(10));
    if (!hRes) {
        std::wcout << L"<*> Project info resource not found.\n";
        return;
    }

    HGLOBAL hResData = LoadResource(NULL, hRes);
    if (!hResData) return;

    DWORD size = SizeofResource(NULL, hRes);
    const char* pData = static_cast<const char*>(LockResource(hResData));

    std::string info(pData, size);
    std::wcout << std::wstring(info.begin(), info.end()) << L"\n";
}

// whatisopenfrk command
void ShowWhatIsOpenFRK() {
    PrintProjectInfo();
}

// get file version info string
std::wstring GetVersionInfoString(const std::wstring& filePath, const std::wstring& key) {
    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeW(filePath.c_str(), &handle);
    if (size == 0) return L"";

    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(filePath.c_str(), handle, size, data.data())) return L"";

    struct LANGANDCODEPAGE {
        WORD wLanguage;
        WORD wCodePage;
    } *lpTranslate;

    UINT cbTranslate = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", (LPVOID*)&lpTranslate, &cbTranslate))
        return L"";

    for (UINT i = 0; i < (cbTranslate / sizeof(struct LANGANDCODEPAGE)); i++) {
        wchar_t subBlock[256];
        swprintf_s(subBlock, L"\\StringFileInfo\\%04x%04x\\%s",
            lpTranslate[i].wLanguage, lpTranslate[i].wCodePage, key.c_str());

        LPVOID value = nullptr;
        UINT valueLen = 0;
        if (VerQueryValueW(data.data(), subBlock, &value, &valueLen) && valueLen > 0) {
            return std::wstring(static_cast<wchar_t*>(value));
        }
    }
    return L"";
}

// format file time
std::wstring FormatFileTime(const FILETIME& ft) {
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);
    wchar_t buf[64];
    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return std::wstring(buf);
}

// compute sha256 hash of file
std::wstring ComputeFileSha256(const std::wstring& filePath) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    std::wstring result;

    if (!CryptAcquireContextW(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return L"";
    if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return L"";
    }

    hFile = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return L"";
    }

    BYTE buffer[8192];
    DWORD bytesRead = 0;
    while (ReadFile(hFile, buffer, sizeof(buffer), &bytesRead, NULL) && bytesRead > 0) {
        if (!CryptHashData(hHash, buffer, bytesRead, 0)) break;
    }

    BYTE hash[32];
    DWORD hashLen = sizeof(hash);
    if (CryptGetHashParam(hHash, HP_HASHVAL, hash, &hashLen, 0)) {
        std::wstringstream ss;
        for (DWORD i = 0; i < hashLen; ++i) {
            ss << std::hex << std::setw(2) << std::setfill(L'0') << (int)hash[i];
        }
        result = ss.str();
    }

    CloseHandle(hFile);
    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);
    return result;
}

// find pid by exe name
DWORD FindPidByExeName(const std::wstring& exeName) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;

    if (Process32FirstW(hSnap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName.c_str()) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(hSnap, &pe));
    }
    CloseHandle(hSnap);
    return pid;
}

// list modules of process
void PrintProcessModules(DWORD pid) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap == INVALID_HANDLE_VALUE) {
        std::wcout << L"  <*> Failed to enumerate modules.\n";
        return;
    }

    MODULEENTRY32W me;
    me.dwSize = sizeof(me);
    int count = 0;
    if (Module32FirstW(hSnap, &me)) {
        do {
            count++;
            std::wcout << L"  [" << count << L"] " << me.szModule
                       << L" (" << me.szExePath << L")\n";
        } while (Module32NextW(hSnap, &me));
    }
    CloseHandle(hSnap);
    if (count == 0) std::wcout << L"  (no modules)\n";
}

// list network connections for pid
void PrintProcessNetwork(DWORD pid) {
    DWORD size = 0;
    int found = 0;

    if (GetExtendedTcpTable(NULL, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedTcpTable(buf.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            MIB_TCPTABLE_OWNER_PID* table = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_TCPROW_OWNER_PID& row = table->table[i];
                if (row.dwOwningPid != pid) continue;
                found++;
                std::wcout << L"  TCP4 " << (row.dwLocalAddr & 0xFF) << L"." << ((row.dwLocalAddr >> 8) & 0xFF)
                           << L"." << ((row.dwLocalAddr >> 16) & 0xFF) << L"." << ((row.dwLocalAddr >> 24) & 0xFF)
                           << L":" << ntohs((u_short)row.dwLocalPort)
                           << L" -> " << (row.dwRemoteAddr & 0xFF) << L"." << ((row.dwRemoteAddr >> 8) & 0xFF)
                           << L"." << ((row.dwRemoteAddr >> 16) & 0xFF) << L"." << ((row.dwRemoteAddr >> 24) & 0xFF)
                           << L":" << ntohs((u_short)row.dwRemotePort)
                           << L" [state=" << row.dwState << L"]\n";
            }
        }
    }

    if (GetExtendedUdpTable(NULL, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedUdpTable(buf.data(), &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
            MIB_UDPTABLE_OWNER_PID* table = reinterpret_cast<MIB_UDPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_UDPROW_OWNER_PID& row = table->table[i];
                if (row.dwOwningPid != pid) continue;
                found++;
                std::wcout << L"  UDP4 " << (row.dwLocalAddr & 0xFF) << L"." << ((row.dwLocalAddr >> 8) & 0xFF)
                           << L"." << ((row.dwLocalAddr >> 16) & 0xFF) << L"." << ((row.dwLocalAddr >> 24) & 0xFF)
                           << L":" << ntohs((u_short)row.dwLocalPort) << L"\n";
            }
        }
    }

    if (found == 0) std::wcout << L"  (no connections)\n";
}

// main data collector command
void RunDataOfInfoAndProcess(const std::wstring& target) {
    std::wstring fullPath = target;
    if (!fs::exists(fullPath)) {
        wchar_t resolved[MAX_PATH];
        if (SearchPathW(NULL, target.c_str(), L".exe", MAX_PATH, resolved, NULL)) {
            fullPath = resolved;
        } else {
            std::wcout << L"<*> Target not found: " << target << L"\n";
            return;
        }
    }

    std::error_code ec;
    auto fileSize = fs::file_size(fullPath, ec);

    std::wcout << L"=========================================\n";
    std::wcout << L"  OpenFRK - Data of Info and Process\n";
    std::wcout << L"=========================================\n";
    std::wcout << L"\n[File Info]\n";
    std::wcout << L"  Path        : " << fullPath << L"\n";
    std::wcout << L"  Name        : " << fs::path(fullPath).filename().wstring() << L"\n";
    std::wcout << L"  Size        : " << (ec ? L"?" : std::to_wstring(fileSize) + L" bytes") << L"\n";

    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (GetFileAttributesExW(fullPath.c_str(), GetFileExInfoStandard, &fad)) {
        std::wcout << L"  Created     : " << FormatFileTime(fad.ftCreationTime) << L"\n";
        std::wcout << L"  Modified    : " << FormatFileTime(fad.ftLastWriteTime) << L"\n";
        std::wcout << L"  Accessed    : " << FormatFileTime(fad.ftLastAccessTime) << L"\n";
    }

    std::wcout << L"\n[Version Info]\n";
    std::wcout << L"  CompanyName       : " << GetVersionInfoString(fullPath, L"CompanyName") << L"\n";
    std::wcout << L"  ProductName       : " << GetVersionInfoString(fullPath, L"ProductName") << L"\n";
    std::wcout << L"  FileDescription   : " << GetVersionInfoString(fullPath, L"FileDescription") << L"\n";
    std::wcout << L"  FileVersion       : " << GetVersionInfoString(fullPath, L"FileVersion") << L"\n";
    std::wcout << L"  ProductVersion    : " << GetVersionInfoString(fullPath, L"ProductVersion") << L"\n";
    std::wcout << L"  OriginalFilename  : " << GetVersionInfoString(fullPath, L"OriginalFilename") << L"\n";
    std::wcout << L"  InternalName      : " << GetVersionInfoString(fullPath, L"InternalName") << L"\n";
    std::wcout << L"  LegalCopyright    : " << GetVersionInfoString(fullPath, L"LegalCopyright") << L"\n";

    std::wcout << L"\n[Hash]\n";
    std::wcout << L"  SHA-256 : " << ComputeFileSha256(fullPath) << L"\n";

    std::wcout << L"\n[Process Info]\n";
    std::wstring exeName = fs::path(fullPath).filename().wstring();
    DWORD pid = FindPidByExeName(exeName);

    if (pid == 0) {
        std::wcout << L"  Status : not running\n";
        std::wcout << L"\n=========================================\n";
        return;
    }

    std::wcout << L"  PID         : " << pid << L"\n";

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (hProc) {
        WCHAR imagePath[MAX_PATH];
        DWORD pathLen = MAX_PATH;
        if (QueryFullProcessImageNameW(hProc, 0, imagePath, &pathLen)) {
            std::wcout << L"  ImagePath   : " << imagePath << L"\n";
        }

        DWORD parentPid = 0;
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W pe;
            pe.dwSize = sizeof(pe);
            if (Process32FirstW(hSnap, &pe)) {
                do {
                    if (pe.th32ProcessID == pid) {
                        parentPid = pe.th32ParentProcessID;
                        break;
                    }
                } while (Process32NextW(hSnap, &pe));
            }
            CloseHandle(hSnap);
        }
        std::wcout << L"  ParentPID   : " << parentPid << L"\n";

        FILETIME createTimeFt, exitTimeFt, kernelTimeFt, userTimeFt;
        if (GetProcessTimes(hProc, &createTimeFt, &exitTimeFt, &kernelTimeFt, &userTimeFt)) {
            std::wcout << L"  Started     : " << FormatFileTime(createTimeFt) << L"\n";
            ULARGE_INTEGER kt, ut;
            kt.LowPart = kernelTimeFt.dwLowDateTime;
            kt.HighPart = kernelTimeFt.dwHighDateTime;
            ut.LowPart = userTimeFt.dwLowDateTime;
            ut.HighPart = userTimeFt.dwHighDateTime;
            std::wcout << L"  CPU Time    : kernel=" << (kt.QuadPart / 10000) << L"ms user=" << (ut.QuadPart / 10000) << L"ms\n";
        }

        DWORD priorityClass = GetPriorityClass(hProc);
        std::wcout << L"  Priority    : " << priorityClass << L"\n";

        PROCESS_MEMORY_COUNTERS_EX pmc;
        pmc.cb = sizeof(pmc);
        if (GetProcessMemoryInfo(hProc, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
            std::wcout << L"  WorkingSet  : " << (pmc.WorkingSetSize / 1024 / 1024) << L" MB\n";
            std::wcout << L"  PrivateBytes: " << (pmc.PrivateUsage / 1024 / 1024) << L" MB\n";
        }

        CloseHandle(hProc);
    } else {
        std::wcout << L"  <*> Access denied or process not accessible.\n";
    }

    std::wcout << L"\n[Modules]\n";
    PrintProcessModules(pid);

    std::wcout << L"\n[Network]\n";
    PrintProcessNetwork(pid);

    std::wcout << L"\n=========================================\n";
}

int wmain(int argc, wchar_t* argv[]) {
    InitGDIPlus();
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    if (argc < 2) {
        std::wcout << L"Usage:\n";
        std::wcout << L"  openfrk run --app <exe_path>\n";
        std::wcout << L"  openfrk run --godmode <Output_Directory>\n";
        std::wcout << L"  openfrk run --keyboardlistener\n";
        std::wcout << L"  openfrk run --mouselistener [--log <file>]\n";
        std::wcout << L"  openfrk run --networklistener [--log <file>]\n";
        std::wcout << L"  openfrk run --matrix\n";
        std::wcout << L"  openfrk run --\"uname -a\"\n";
        std::wcout << L"  openfrk get --icos <Output_Directory>\n";
        std::wcout << L"  openfrk get --appicon <Output_Dir> <exe_name> [--htmllang <txt_path>]\n";
        std::wcout << L"  openfrk get --dataofinfoandproccess <app_or_program_path>\n";
        std::wcout << L"  openfrk whatisopenfrk\n";
        ShutdownGDIPlus();
        return 1;
    }

    std::wstring command = argv[1];

    if (command == L"whatisopenfrk") {
        ShowWhatIsOpenFRK();
    }
    else if (command == L"run") {
        if (argc >= 4 && std::wstring(argv[2]) == L"--app") {
            ShellExecuteW(NULL, L"open", argv[3], NULL, NULL, SW_SHOWNORMAL);
        }
        else if (argc >= 4 && std::wstring(argv[2]) == L"--godmode") {
            RunGodMode(argv[3]);
        }
        else if (argc >= 3 && std::wstring(argv[2]) == L"--keyboardlistener") {
            RunKeyboardListener();
        }
        else if (argc >= 3 && std::wstring(argv[2]) == L"--mouselistener") {
            std::wstring logPath;
            if (argc >= 5 && std::wstring(argv[3]) == L"--log") logPath = argv[4];
            RunMouseListener(logPath);
        }
        else if (argc >= 3 && std::wstring(argv[2]) == L"--networklistener") {
            std::wstring logPath;
            if (argc >= 5 && std::wstring(argv[3]) == L"--log") logPath = argv[4];
            RunNetworkListener(logPath);
        }
        else if (argc >= 3 && std::wstring(argv[2]) == L"--matrix") {
            RunMatrix();
        }
        else if (argc >= 3 && std::wstring(argv[2]) == L"--uname -a") {
            RunUname();
        }
        else {
            std::wcout << L"<*> Invalid run arguments. Use \"openfrk\" for usage.\n";
        }
    }
    else if (command == L"get") {
        if (argc >= 4 && std::wstring(argv[2]) == L"--icos") {
            std::wstring outDir = argv[3];
            fs::create_directories(outDir);
            std::wstring sys32Path = L"C:\\Windows\\System32";

            int total = 0;
            std::wcout << L"</> Scanning DLLs in " << sys32Path << L". This may take a while...\n";

            for (const auto& entry : fs::directory_iterator(sys32Path)) {
                if (entry.path().extension() == L".dll") {
                    ExtractIconsFromFile(entry.path().wstring(), outDir, total);
                }
            }
            std::wcout << L"<\\> Successfully extracted " << total << L" icons to: " << outDir << L"\n";
        }
        else if (argc >= 5 && std::wstring(argv[2]) == L"--appicon") {
            std::wstring outDir = argv[3];
            std::wstring exeName = argv[4];
            fs::create_directories(outDir);

            wchar_t exePath[MAX_PATH];
            if (SearchPathW(NULL, exeName.c_str(), L".exe", MAX_PATH, exePath, NULL)) {
                int total = 0;
                ExtractIconsFromFile(exePath, outDir, total);
                std::wcout << L"<\\> Extracted icons for " << exeName << L"\n";

                if (argc >= 7 && std::wstring(argv[5]) == L"--htmllang") {
                    std::wstring firstIcon = outDir + L"\\" + fs::path(exePath).stem().wstring() + L"_icon_0.png";
                    GenerateHtmlBase64(firstIcon, argv[6]);
                }
            } else {
                std::wcout << L"<*> Application not found: " << exeName << L"\n";
            }
        }
        else if (argc >= 4 && std::wstring(argv[2]) == L"--dataofinfoandproccess") {
            RunDataOfInfoAndProcess(argv[3]);
        }
        else {
            std::wcout << L"<*> Invalid get arguments. Use \"openfrk\" for usage.\n";
        }
    }
    else {
        std::wcout << L"<*> Unknown command. Use \"openfrk\" for usage.\n";
    }

    ShutdownGDIPlus();
    return 0;
}
