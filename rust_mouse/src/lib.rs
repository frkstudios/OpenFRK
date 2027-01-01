use std::ptr;
use std::sync::atomic::{AtomicBool, Ordering};
use windows::Win32::Foundation::{HINSTANCE, HWND, LPARAM, LRESULT, WPARAM};
use windows::Win32::System::Console::{GetStdHandle, WriteConsoleW, STD_OUTPUT_HANDLE};
use windows::Win32::System::LibraryLoader::GetModuleHandleW;
use windows::Win32::UI::Input::KeyboardAndMouse::{GetAsyncKeyState, VK_CONTROL, VK_OEM_COMMA};
use windows::Win32::UI::WindowsAndMessaging::{
    CallNextHookEx, DispatchMessageW, GetMessageW, PostQuitMessage, SetWindowsHookExW,
    TranslateMessage, UnhookWindowsHookEx, HHOOK, KBDLLHOOKSTRUCT, MSG, MSLLHOOKSTRUCT,
    WH_KEYBOARD_LL, WH_MOUSE_LL, WM_KEYDOWN, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_MBUTTONDOWN,
    WM_MBUTTONUP, WM_MOUSEWHEEL, WM_RBUTTONDOWN, WM_RBUTTONUP, WM_SYSKEYDOWN, WM_XBUTTONDOWN,
    WM_XBUTTONUP,
};

static SHOULD_STOP: AtomicBool = AtomicBool::new(false);
static mut STOP_HOOK: HHOOK = HHOOK(ptr::null_mut());

unsafe fn write_console(msg: &str) {
    let handle = match GetStdHandle(STD_OUTPUT_HANDLE) {
        Ok(h) => h,
        Err(_) => return,
    };
    let wide: Vec<u16> = msg.encode_utf16().collect();
    let mut written = 0u32;
    let _ = WriteConsoleW(handle, &wide, Some(&mut written as *mut u32), None);
}

unsafe extern "system" fn stop_key_proc(n_code: i32, w_param: WPARAM, l_param: LPARAM) -> LRESULT {
    if n_code >= 0 {
        let kb = *(l_param.0 as *const KBDLLHOOKSTRUCT);
        if w_param.0 == WM_KEYDOWN as usize || w_param.0 == WM_SYSKEYDOWN as usize {
            let ctrl_down = (GetAsyncKeyState(VK_CONTROL.0 as i32) as u16 & 0x8000) != 0;
            if kb.vkCode == VK_OEM_COMMA.0 as u32 && ctrl_down {
                write_console("\n[*] Ctrl+, detected. Stopping rust mouse listener...\n");
                SHOULD_STOP.store(true, Ordering::SeqCst);
                PostQuitMessage(0);
                return LRESULT(1);
            }
        }
    }
    CallNextHookEx(STOP_HOOK, n_code, w_param, l_param)
}

unsafe extern "system" fn mouse_proc(n_code: i32, w_param: WPARAM, l_param: LPARAM) -> LRESULT {
    if n_code >= 0 {
        let ms = *(l_param.0 as *const MSLLHOOKSTRUCT);
        let msg = match w_param.0 as u32 {
            x if x == WM_LBUTTONDOWN => format!("[RUST MOUSE] LEFT DOWN  @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_LBUTTONUP => format!("[RUST MOUSE] LEFT UP    @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_RBUTTONDOWN => format!("[RUST MOUSE] RIGHT DOWN @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_RBUTTONUP => format!("[RUST MOUSE] RIGHT UP   @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_MBUTTONDOWN => format!("[RUST MOUSE] MIDDLE DOWN @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_MBUTTONUP => format!("[RUST MOUSE] MIDDLE UP   @ ({}, {})\n", ms.pt.x, ms.pt.y),
            x if x == WM_MOUSEWHEEL => {
                let delta = ((ms.mouseData >> 16) & 0xFFFF) as i16;
                format!("[RUST MOUSE] WHEEL {} ({}) @ ({}, {})\n",
                    if delta > 0 { "UP" } else { "DOWN" }, delta, ms.pt.x, ms.pt.y)
            }
            x if x == WM_XBUTTONDOWN || x == WM_XBUTTONUP => {
                let xb = (ms.mouseData >> 16) & 0xFFFF;
                format!("[RUST MOUSE] XBUTTON {} {} @ ({}, {})\n",
                    if xb == 1 { "1" } else { "2" },
                    if x == WM_XBUTTONDOWN { "DOWN" } else { "UP" },
                    ms.pt.x, ms.pt.y)
            }
            _ => String::new(),
        };

        if !msg.is_empty() {
            write_console(&msg);
        }
    }
    CallNextHookEx(HHOOK(ptr::null_mut()), n_code, w_param, l_param)
}

#[no_mangle]
pub extern "C" fn run_rust_mouse_listener() {
    SHOULD_STOP.store(false, Ordering::SeqCst);
    unsafe {
        let hmod = match GetModuleHandleW(None) {
            Ok(h) => h,
            Err(_) => return,
        };

        let mouse_hook = match SetWindowsHookExW(WH_MOUSE_LL, Some(mouse_proc), HINSTANCE(hmod.0), 0) {
            Ok(h) => h,
            Err(_) => return,
        };

        let stop_hook = match SetWindowsHookExW(WH_KEYBOARD_LL, Some(stop_key_proc), HINSTANCE(hmod.0), 0) {
            Ok(h) => h,
            Err(_) => {
                let _ = UnhookWindowsHookEx(mouse_hook);
                return;
            }
        };

        STOP_HOOK = stop_hook;
        write_console("</> Rust mouse listener active. Press Ctrl+, to stop.\n");

        let mut msg = MSG::default();
        while !SHOULD_STOP.load(Ordering::SeqCst) && GetMessageW(&mut msg, HWND(ptr::null_mut()), 0, 0).as_bool() {
            let _ = TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        let _ = UnhookWindowsHookEx(stop_hook);
        let _ = UnhookWindowsHookEx(mouse_hook);
        STOP_HOOK = HHOOK(ptr::null_mut());

        write_console("<\\> Rust mouse listener stopped.\n");
    }
}
