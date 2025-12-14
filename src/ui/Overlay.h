#pragma once
#include <string>
#include <vector>
#include <functional>
#include "../db/Database.h"

enum class OverlayMode {
    Hidden,
    Snippets,
    ClipboardHistory,
    Creation,
    Edit
};

class Overlay {
public:
    void Init();
    void Render(bool* p_open);

    void SetMode(OverlayMode mode);
    OverlayMode GetMode() const { return m_mode; }
    void SetSearchFocus();
    
    // Edit an existing snippet
    void EditSnippet(int snippetId);
    
    // Callback when user selects an item to paste
    void SetOnSelect(std::function<void(const std::string&)> callback) { m_onSelect = callback; }

private:
    // Input handling (split by mode)
    void HandleListInput(bool* p_open);
    void HandleCreationInput(bool* p_open);
    void HandleEditInput(bool* p_open);
    
    // UI Drawing
    void DrawSearchBar();
    void DrawResults();
    void DrawListColumn();
    void DrawPreviewColumn();
    void DrawActionBar();
    void DrawCreation();
    void DrawEdit();
    
    // Helpers
    void DeleteSelectedItem();
    bool HasValidSelection() const;
    void ClampSelection();

    // State
    OverlayMode m_mode = OverlayMode::Snippets;
    char m_searchBuffer[256] = "";
    char m_titleBuffer[256] = "";
    char m_contentBuffer[1024 * 16] = ""; 
    std::vector<Snippet> m_results;
    int m_selectedIndex = -1;
    int m_editingSnippetId = 0;
    
    // Callbacks
    std::function<void(const std::string&)> m_onSelect;
    
    // Flags
    bool m_requestSearchFocus = false;
    bool m_searchChanged = false;
    bool m_resetCreationFocus = false;
};
