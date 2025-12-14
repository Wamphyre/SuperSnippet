#pragma once
#include <functional>
#include <map>
#include <string>

using NativeWindowHandle = void*;

class HotKeyManager {
public:
    static HotKeyManager& Get() {
        static HotKeyManager instance;
        return instance;
    }

    void Init(NativeWindowHandle hwnd);
    
    // Registra un atajo. 
    // fsModifiers: 1=Alt, 2=Control, 4=Shift, 8=Win (valores Win32)
    // vk: Código de tecla virtual (ej. '1', 'H', VK_F1)
    bool Register(int id, unsigned int fsModifiers, unsigned int vk, std::function<void()> callback);
    
    void Unregister(int id);
    
    // Procesa el mensaje WM_HOTKEY
    bool ProcessWin32Message(unsigned int uMsg, unsigned long long wParam, long long lParam);

private:
    HotKeyManager() = default;
    
    NativeWindowHandle m_hwnd = nullptr;
    std::map<int, std::function<void()>> m_callbacks;
};
