#include <winsock2.h>
#include <ws2tcpip.h>
#include "listeners.h"
#include <iphlpapi.h>
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>

#pragma comment (lib,"iphlpapi.lib")
#pragma comment (lib,"ws2_32.lib")
#pragma comment (lib,"tdh.lib")
#pragma comment (lib,"advapi32.lib")

static std::mutex g_logMutex;
static std::wofstream g_logFile;
static bool g_logToFile = false;

static void NetLog(const std::wstring& line) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    std::wcout << line << L"\n";
    if (g_logToFile && g_logFile.is_open()) {
        g_logFile << line << L"\n";
        g_logFile.flush();
    }
}

static std::wstring FormatIp(DWORD ip) {
    wchar_t buf[32];
    swprintf_s(buf, L"%u.%u.%u.%u",
        ip & 0xFF, (ip >> 8) & 0xFF, (ip >> 16) & 0xFF, (ip >> 24) & 0xFF);
    return std::wstring(buf);
}

static std::wstring FormatIpv6(const UCHAR* addr) {
    wchar_t buf[64];
    swprintf_s(buf, L"%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x",
        addr[0], addr[1], addr[2], addr[3], addr[4], addr[5], addr[6], addr[7],
        addr[8], addr[9], addr[10], addr[11], addr[12], addr[13], addr[14], addr[15]);
    return std::wstring(buf);
}

static std::wstring TcpStateToString(DWORD state) {
    switch (state) {
        case MIB_TCP_STATE_CLOSED:      return L"CLOSED";
        case MIB_TCP_STATE_LISTEN:      return L"LISTEN";
        case MIB_TCP_STATE_SYN_SENT:    return L"SYN_SENT";
        case MIB_TCP_STATE_SYN_RCVD:    return L"SYN_RCVD";
        case MIB_TCP_STATE_ESTAB:       return L"ESTABLISHED";
        case MIB_TCP_STATE_FIN_WAIT1:   return L"FIN_WAIT1";
        case MIB_TCP_STATE_FIN_WAIT2:   return L"FIN_WAIT2";
        case MIB_TCP_STATE_CLOSE_WAIT:  return L"CLOSE_WAIT";
        case MIB_TCP_STATE_CLOSING:     return L"CLOSING";
        case MIB_TCP_STATE_LAST_ACK:    return L"LAST_ACK";
        case MIB_TCP_STATE_TIME_WAIT:   return L"TIME_WAIT";
        case MIB_TCP_STATE_DELETE_TCB:  return L"DELETE_TCB";
        default: return L"UNKNOWN";
    }
}

static std::vector<std::wstring> SnapshotTcp() {
    std::vector<std::wstring> result;
    DWORD size = 0;
    if (GetExtendedTcpTable(NULL, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedTcpTable(buf.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            MIB_TCPTABLE_OWNER_PID* table = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_TCPROW_OWNER_PID& row = table->table[i];
                std::wstringstream ss;
                ss << L"TCP4 " << FormatIp(row.dwLocalAddr) << L":" << ntohs((u_short)row.dwLocalPort)
                   << L" -> " << FormatIp(row.dwRemoteAddr) << L":" << ntohs((u_short)row.dwRemotePort)
                   << L" [" << TcpStateToString(row.dwState) << L"] PID=" << row.dwOwningPid;
                result.push_back(ss.str());
            }
        }
    }
    size = 0;
    if (GetExtendedTcpTable(NULL, &size, FALSE, AF_INET6, TCP_TABLE_OWNER_PID_ALL, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedTcpTable(buf.data(), &size, FALSE, AF_INET6, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            MIB_TCP6TABLE_OWNER_PID* table = reinterpret_cast<MIB_TCP6TABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_TCP6ROW_OWNER_PID& row = table->table[i];
                std::wstringstream ss;
                ss << L"TCP6 [" << FormatIpv6(row.ucLocalAddr) << L"]:" << ntohs((u_short)row.dwLocalPort)
                   << L" -> [" << FormatIpv6(row.ucRemoteAddr) << L"]:" << ntohs((u_short)row.dwRemotePort)
                   << L" [" << TcpStateToString(row.dwState) << L"] PID=" << row.dwOwningPid;
                result.push_back(ss.str());
            }
        }
    }
    return result;
}

static std::vector<std::wstring> SnapshotUdp() {
    std::vector<std::wstring> result;
    DWORD size = 0;
    if (GetExtendedUdpTable(NULL, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedUdpTable(buf.data(), &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
            MIB_UDPTABLE_OWNER_PID* table = reinterpret_cast<MIB_UDPTABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_UDPROW_OWNER_PID& row = table->table[i];
                std::wstringstream ss;
                ss << L"UDP4 " << FormatIp(row.dwLocalAddr) << L":" << ntohs((u_short)row.dwLocalPort)
                   << L" PID=" << row.dwOwningPid;
                result.push_back(ss.str());
            }
        }
    }
    size = 0;
    if (GetExtendedUdpTable(NULL, &size, FALSE, AF_INET6, UDP_TABLE_OWNER_PID, 0) == ERROR_INSUFFICIENT_BUFFER) {
        std::vector<BYTE> buf(size);
        if (GetExtendedUdpTable(buf.data(), &size, FALSE, AF_INET6, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
            MIB_UDP6TABLE_OWNER_PID* table = reinterpret_cast<MIB_UDP6TABLE_OWNER_PID*>(buf.data());
            for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                const MIB_UDP6ROW_OWNER_PID& row = table->table[i];
                std::wstringstream ss;
                ss << L"UDP6 [" << FormatIpv6(row.ucLocalAddr) << L"]:" << ntohs((u_short)row.dwLocalPort)
                   << L" PID=" << row.dwOwningPid;
                result.push_back(ss.str());
            }
        }
    }
    return result;
}

static std::vector<std::wstring> SnapshotAdapters() {
    std::vector<std::wstring> result;
    ULONG size = 0;
    if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, NULL, &size) == ERROR_BUFFER_OVERFLOW) {
        std::vector<BYTE> buf(size);
        PIP_ADAPTER_ADDRESSES addrs = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buf.data());
        if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, addrs, &size) == NO_ERROR) {
            for (PIP_ADAPTER_ADDRESSES a = addrs; a; a = a->Next) {
                std::wstringstream ss;
                ss << L"NIC " << a->FriendlyName
                   << L" [" << (a->OperStatus == IfOperStatusUp ? L"UP" : L"DOWN") << L"]"
                   << L" Type=" << a->IfType
                   << L" MTU=" << a->Mtu
                   << L" Speed=" << (a->TransmitLinkSpeed / 1000000) << L"Mbps";
                result.push_back(ss.str());
            }
        }
    }
    return result;
}

static const GUID kKernelNetworkProviderGuid =
    { 0x7DD42A49, 0x5329, 0x4832, { 0x8D, 0xFD, 0x43, 0xD9, 0x79, 0x15, 0x3A, 0x88 } };

static void WINAPI EtwEventCallback(PEVENT_RECORD eventRecord) {
    if (!eventRecord) return;
    std::wstringstream ss;
    ss << L"[ETW] EventID=" << eventRecord->EventHeader.EventDescriptor.Id
       << L" Opcode=" << (int)eventRecord->EventHeader.EventDescriptor.Opcode
       << L" PID=" << eventRecord->EventHeader.ProcessId
       << L" Size=" << eventRecord->UserDataLength;
    if (eventRecord->UserData && eventRecord->UserDataLength >= 8) {
        ss << L" Data=";
        const BYTE* data = static_cast<const BYTE*>(eventRecord->UserData);
        DWORD preview = eventRecord->UserDataLength < 32 ? eventRecord->UserDataLength : 32;
        wchar_t hex[4];
        for (DWORD i = 0; i < preview; ++i) {
            swprintf_s(hex, L"%02x", data[i]);
            ss << hex;
        }
        if (eventRecord->UserDataLength > preview) ss << L"...";
    }
    NetLog(ss.str());
}

static void EtwThreadProc() {
    const wchar_t* sessionName = L"OpenFRK-NetworkTrace";
    ControlTraceW(0, sessionName, NULL, EVENT_TRACE_CONTROL_STOP);

    size_t propsSize = sizeof(EVENT_TRACE_PROPERTIES) + (wcslen(sessionName) + 1) * sizeof(wchar_t);
    EVENT_TRACE_PROPERTIES* props = (EVENT_TRACE_PROPERTIES*)malloc(propsSize);
    if (!props) return;
    ZeroMemory(props, propsSize);
    props->Wnode.BufferSize = (ULONG)propsSize;
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->Wnode.ClientContext = 1;
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

    TRACEHANDLE sessionHandle = 0;
    ULONG status = StartTraceW(&sessionHandle, sessionName, props);
    if (status != ERROR_SUCCESS && status != ERROR_ALREADY_EXISTS) {
        NetLog(L"<*> Failed to start ETW session. Error: " + std::to_wstring(status));
        free(props);
        return;
    }

    status = EnableTraceEx2(sessionHandle, &kKernelNetworkProviderGuid,
                            EVENT_CONTROL_CODE_ENABLE_PROVIDER, TRACE_LEVEL_INFORMATION,
                            0, 0, 0, NULL);
    if (status != ERROR_SUCCESS) {
        NetLog(L"<*> Failed to enable ETW provider. Error: " + std::to_wstring(status));
        ControlTraceW(sessionHandle, sessionName, props, EVENT_TRACE_CONTROL_STOP);
        free(props);
        return;
    }

    EVENT_TRACE_LOGFILEW logFile;
    ZeroMemory(&logFile, sizeof(logFile));
    logFile.LoggerName = const_cast<LPWSTR>(sessionName);
    logFile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logFile.EventRecordCallback = EtwEventCallback;

    TRACEHANDLE traceHandle = OpenTraceW(&logFile);
    if (traceHandle == INVALID_PROCESSTRACE_HANDLE) {
        NetLog(L"<*> Failed to open ETW trace. Error: " + std::to_wstring(GetLastError()));
        ControlTraceW(sessionHandle, sessionName, props, EVENT_TRACE_CONTROL_STOP);
        free(props);
        return;
    }

    NetLog(L"</> ETW real-time trace started.");
    ProcessTrace(&traceHandle, 1, NULL, NULL);
    CloseTrace(traceHandle);
    ControlTraceW(sessionHandle, sessionName, props, EVENT_TRACE_CONTROL_STOP);
    free(props);
    NetLog(L"<\\> ETW trace stopped.");
}

void RunNetworkListener(const std::wstring& logPath) {
    g_shouldStop = false;

    if (!logPath.empty()) {
      g_logFile.open(logPath.c_str(), std::ios::out | std::ios::trunc);
        g_logToFile = g_logFile.is_open();
        if (!g_logToFile) {
            std::wcout << L"<*> Failed to open log file: " << logPath << L"\n";
        }
    }

    g_stopHook = SetWindowsHookExW(WH_KEYBOARD_LL, StopKeyProc, GetModuleHandleW(NULL), 0);

    NetLog(L"</> Network listener (Hybrid Ultra) active. Press Ctrl+, to stop.");
    if (g_logToFile) NetLog(L"[*] Logging to: " + logPath);

    std::thread etwThread(EtwThreadProc);

    std::map<std::wstring, bool> knownTcp;
    std::map<std::wstring, bool> knownUdp;
    std::map<std::wstring, bool> knownNic;

    for (const auto& s : SnapshotTcp()) knownTcp[s] = true;
    for (const auto& s : SnapshotUdp()) knownUdp[s] = true;
    for (const auto& s : SnapshotAdapters()) knownNic[s] = true;

    while (!g_shouldStop) {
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

        auto curTcp = SnapshotTcp();
        for (const auto& s : curTcp) {
            if (!knownTcp.count(s)) {
                NetLog(L"[NET] " + s);
                knownTcp[s] = true;
            }
        }
        for (auto it = knownTcp.begin(); it != knownTcp.end(); ) {
            bool found = false;
            for (const auto& s : curTcp) { if (s == it->first) { found = true; break; } }
            if (!found) it = knownTcp.erase(it); else ++it;
        }

        auto curUdp = SnapshotUdp();
        for (const auto& s : curUdp) {
            if (!knownUdp.count(s)) {
                NetLog(L"[NET] " + s);
                knownUdp[s] = true;
            }
        }
        for (auto it = knownUdp.begin(); it != knownUdp.end(); ) {
            bool found = false;
            for (const auto& s : curUdp) { if (s == it->first) { found = true; break; } }
            if (!found) it = knownUdp.erase(it); else ++it;
        }

        auto curNic = SnapshotAdapters();
        for (const auto& s : curNic) {
            if (!knownNic.count(s)) {
                NetLog(L"[NET] " + s);
                knownNic[s] = true;
            }
        }
        for (auto it = knownNic.begin(); it != knownNic.end(); ) {
            bool found = false;
            for (const auto& s : curNic) { if (s == it->first) { found = true; break; } }
            if (!found) it = knownNic.erase(it); else ++it;
        }

        Sleep(100);
    }

    if (g_stopHook) {
        UnhookWindowsHookEx(g_stopHook);
        g_stopHook = NULL;
    }

    if (etwThread.joinable()) etwThread.join();

    if (g_logToFile) {
        g_logFile.close();
        g_logToFile = false;
    }

    NetLog(L"<\\> Network listener stopped.");
}
