#include "ClipboardMgr.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
// Mock definitions for Linux syntax checking
#define WM_CLIPBOARDUPDATE 0x031D
#define HWND void*
#define HANDLE void*
#define GlobalAlloc(f, s) malloc(s)
#define GlobalLock(h) h
#define GlobalUnlock(h) 
#define OpenClipboard(h) true
#define EmptyClipboard() 
#define SetClipboardData(f, h) 
#define CloseClipboard() 
#define GetClipboardData(f) nullptr
#define GlobalSize(h) 0
#define CF_TEXT 1
#define GMEM_MOVEABLE 2
#define AddClipboardFormatListener(h) true
#endif

void ClipboardMgr::Init(NativeWindowHandle hwnd) {
    m_hwnd = hwnd;
#ifdef _WIN32
    if (AddClipboardFormatListener((HWND)m_hwnd)) {
        m_isObserving = true;
    } else {
        std::cerr << "Failed to add clipboard format listener. Error: " << GetLastError() << std::endl;
    }
#endif
}

bool ClipboardMgr::ProcessWin32Message(unsigned int uMsg, unsigned long long wParam, long long lParam) {
    if (uMsg == WM_CLIPBOARDUPDATE) {
        // Clipboard has changed
        std::string newText = GetClipboardText();
        if (!newText.empty() && m_onChange) {
            m_onChange(newText);
        }
        return true; 
    }
    return false;
}

void ClipboardMgr::SetClipboardText(const std::string& text) {
#ifdef _WIN32
    if (!OpenClipboard((HWND)m_hwnd)) return;
    
    EmptyClipboard();
    
    HGLOBAL hGlob = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
    if (hGlob) {
        memcpy(GlobalLock(hGlob), text.c_str(), text.size() + 1);
        GlobalUnlock(hGlob);
        SetClipboardData(CF_TEXT, hGlob);
    }
    
    CloseClipboard();
#endif
}

std::string ClipboardMgr::GetClipboardText() {
    std::string text = "";
#ifdef _WIN32
    if (!OpenClipboard((HWND)m_hwnd)) return "";
    
    HANDLE hData = GetClipboardData(CF_TEXT); // Use CF_UNICODETEXT for proper unicode support
    if (hData != nullptr) {
        char* pszText = static_cast<char*>(GlobalLock(hData));
        if (pszText != nullptr) {
            text = pszText;
            GlobalUnlock(hData);
        }
    }
    
    CloseClipboard();
#endif
    return text;
}

void ClipboardMgr::SetOnClipboardChange(std::function<void(const std::string&)> callback) {
    m_onChange = callback;
}
