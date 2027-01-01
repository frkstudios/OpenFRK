#include "listeners.h"
#include <iostream>
#include <string>

// key name lookup
static std::wstring GetKeyName(DWORD vkCode) {
    switch (vkCode) {
        case VK_LBUTTON:   return L"LBUTTON";
        case VK_RBUTTON:   return L"RBUTTON";
        case VK_MBUTTON:   return L"MBUTTON";
        case VK_XBUTTON1:  return L"XBUTTON1";
        case VK_XBUTTON2:  return L"XBUTTON2";
        case VK_BACK:      return L"BACK";
        case VK_TAB:       return L"TAB";
        case VK_RETURN:    return L"ENTER";
        case VK_SHIFT:     return L"SHIFT";
        case VK_CONTROL:   return L"CTRL";
        case VK_MENU:      return L"ALT";
        case VK_CAPITAL:   return L"CAPSLOCK";
        case VK_ESCAPE:    return L"ESC";
        case VK_SPACE:     return L"SPACE";
        case VK_PRIOR:     return L"PAGEUP";
        case VK_NEXT:      return L"PAGEDOWN";
        case VK_END:       return L"END";
        case VK_HOME:      return L"HOME";
        case VK_LEFT:      return L"LEFT";
        case VK_UP:        return L"UP";
        case VK_RIGHT:     return L"RIGHT";
        case VK_DOWN:      return L"DOWN";
        case VK_INSERT:    return L"INSERT";
        case VK_DELETE:    return L"DELETE";
        case VK_LWIN:      return L"LWIN";
        case VK_RWIN:      return L"RWIN";
        case VK_APPS:      return L"APPS";
        case VK_NUMPAD0:   return L"NUMPAD0";
        case VK_NUMPAD1:   return L"NUMPAD1";
        case VK_NUMPAD2:   return L"NUMPAD2";
        case VK_NUMPAD3:   return L"NUMPAD3";
        case VK_NUMPAD4:   return L"NUMPAD4";
        case VK_NUMPAD5:   return L"NUMPAD5";
        case VK_NUMPAD6:   return L"NUMPAD6";
        case VK_NUMPAD7:   return L"NUMPAD7";
        case VK_NUMPAD8:   return L"NUMPAD8";
        case VK_NUMPAD9:   return L"NUMPAD9";
        case VK_MULTIPLY:  return L"MULTIPLY";
        case VK_ADD:       return L"ADD";
        case VK_SUBTRACT:  return L"SUBTRACT";
        case VK_DECIMAL:   return L"DECIMAL";
        case VK_DIVIDE:    return L"DIVIDE";
        case VK_NUMLOCK:   return L"NUMLOCK";
        case VK_SCROLL:    return L"SCROLLLOCK";
        case VK_F1:  return L"F1";
        case VK_F2:  return L"F2";
        case VK_F3:  return L"F3";
        case VK_F4:  return L"F4";
        case VK_F5:  return L"F5";
        case VK_F6:  return L"F6";
        case VK_F7:  return L"F7";
        case VK_F8:  return L"F8";
        case VK_F9:  return L"F9";
        case VK_F10: return L"F10";
        case VK_F11: return L"F11";
        case VK_F12: return L"F12";
        default: break;
    }

    if (vkCode >= 0x41 && vkCode <= 0x5A) {
        wchar_t c = static_cast<wchar_t>(vkCode);
        return std::wstring(1, c);
    }
    if (vkCode >= 0x30 && vkCode <= 0x39) {
        wchar_t c = static_cast<wchar_t>(vkCode);
        return std::wstring(1, c);
    }
    switch (vkCode) {
        case VK_OEM_1:      return L"OEM_1";
        case VK_OEM_PLUS:   return L"OEM_PLUS";
        case VK_OEM_COMMA:  return L"OEM_COMMA";
        case VK_OEM_MINUS:  return L"OEM_MINUS";
        case VK_OEM_PERIOD: return L"OEM_PERIOD";
        case VK_OEM_2:      return L"OEM_2";
        case VK_OEM_3:      return L"OEM_3";
        case VK_OEM_4:      return L"OEM_4";
        case VK_OEM_5:      return L"OEM_5";
        case VK_OEM_6:      return L"OEM_6";
        case VK_OEM_7:      return L"OEM_7";
        case VK_OEM_8:      return L"OEM_8";
        case VK_OEM_102:    return L"OEM_102";
        default: break;
    }

    wchar_t buf[32];
    swprintf_s(buf, L"VK_0x%02X", vkCode);
    return std::wstring(buf);
}

static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT* pKb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        std::wstring keyName = GetKeyName(pKb->vkCode);

        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            if (pKb->vkCode == VK_OEM_COMMA && IsCtrlDown()) {
                std::wcout << L"\n[*] Ctrl+, detected. Stopping keyboard listener...\n";
                g_shouldStop = true;
                PostQuitMessage(0);
                return 1;
            }

            std::wcout << L"[KEY DOWN] " << keyName << L" (vk=0x"
                       << std::hex << pKb->vkCode << std::dec << L")\n";
        }
        else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
            std::wcout << L"[KEY UP]   " << keyName << L" (vk=0x"
                       << std::hex << pKb->vkCode << std::dec << L")\n";
        }
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void RunKeyboardListener() {
    g_shouldStop = false;
    HHOOK kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandleW(NULL), 0);
    if (!kbHook) {
        std::wcout << L"<*> Failed to install keyboard hook. Error: " << GetLastError() << L"\n";
        return;
    }

    std::wcout << L"</> Keyboard listener active. Press Ctrl+, to stop.\n";

    MSG msg;
    while (!g_shouldStop && GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    UnhookWindowsHookEx(kbHook);
    std::wcout << L"<\\> Keyboard listener stopped.\n";
}
