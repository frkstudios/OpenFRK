#pragma once
#include <windows.h>
#include <atomic>
#include <string>

extern std::atomic<bool> g_shouldStop;
extern HHOOK g_stopHook;

bool IsCtrlDown();
LRESULT CALLBACK StopKeyProc(int nCode, WPARAM wParam, LPARAM lParam);

void RunKeyboardListener();
void RunMouseListener(const std::wstring& logPath);
void RunNetworkListener(const std::wstring& logPath);
void RunMatrix();
void RunUname();
