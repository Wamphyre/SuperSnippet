#include "HotKeyManager.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#define WM_HOTKEY 0x0312
#define RegisterHotKey(h, id, m, k) true
#define UnregisterHotKey(h, id) true
#define HWND void*
#endif

void HotKeyManager::Init(NativeWindowHandle hwnd) {
    m_hwnd = hwnd;
}

bool HotKeyManager::Register(int id, unsigned int fsModifiers, unsigned int vk, std::function<void()> callback) {
#ifdef _WIN32
    if (RegisterHotKey((HWND)m_hwnd, id, fsModifiers, vk)) {
        m_callbacks[id] = callback;
        return true;
    }
    std::cerr << "Failed to register hotkey ID " << id << ". Error: " << GetLastError() << std::endl;
    return false;
#else
    // Mock success for non-Windows platforms
    m_callbacks[id] = callback;
    return true;
#endif
}

void HotKeyManager::Unregister(int id) {
#ifdef _WIN32
    UnregisterHotKey((HWND)m_hwnd, id);
#endif
    m_callbacks.erase(id);
}

bool HotKeyManager::ProcessWin32Message(unsigned int uMsg, unsigned long long wParam, long long lParam) {
    if (uMsg == WM_HOTKEY) {
        int id = (int)wParam;
        if (m_callbacks.contains(id)) {
            m_callbacks[id](); // Execute the associated action
            return true;
        }
    }
    return false;
}
