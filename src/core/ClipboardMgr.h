#pragma once
#include <string>
#include <vector>
#include <functional>

// Forward declaration para evitar incluir windows.h en el header si es posible,
// pero para HWND a veces es inevitable o se usa void*. Usaremos void* para limpieza.
using NativeWindowHandle = void*;

class ClipboardMgr {
public:
    static ClipboardMgr& Get() {
        static ClipboardMgr instance;
        return instance;
    }

    // Inicializa el listener del portapapeles
    void Init(NativeWindowHandle hwnd);
    
    // Procesa mensajes de Windows (necesario para detectar cambios si usamos el loop principal)
    // Retorna true si el mensaje fue manejado
    bool ProcessWin32Message(unsigned int uMsg, unsigned long long wParam, long long lParam);

    // Acciones
    void SetClipboardText(const std::string& text);
    std::string GetClipboardText();
    
    // Callback cuando el portapapeles cambia (para guardar en BD)
    void SetOnClipboardChange(std::function<void(const std::string&)> callback);

private:
    ClipboardMgr() = default;
    
    NativeWindowHandle m_hwnd = nullptr;
    bool m_isObserving = false;
    std::function<void(const std::string&)> m_onChange;
};
