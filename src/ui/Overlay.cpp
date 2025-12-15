#include "Overlay.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cstring>

void Overlay::Init() {
    m_mode = OverlayMode::Snippets;
    m_selectedIndex = -1;
    m_editingSnippetId = 0;
    m_requestSearchFocus = false;
    m_searchChanged = false;
    m_resetCreationFocus = false;
    
    memset(m_searchBuffer, 0, sizeof(m_searchBuffer));
    memset(m_titleBuffer, 0, sizeof(m_titleBuffer));
    memset(m_contentBuffer, 0, sizeof(m_contentBuffer));
    
    m_results.clear();
}

void Overlay::SetMode(OverlayMode mode) {
    m_mode = mode;
    
    // Clear search buffer
    memset(m_searchBuffer, 0, sizeof(m_searchBuffer));
    m_searchChanged = false;
    
    // Mode-specific initialization
    if (mode == OverlayMode::Creation) {
        m_resetCreationFocus = true;
        memset(m_titleBuffer, 0, sizeof(m_titleBuffer));
        memset(m_contentBuffer, 0, sizeof(m_contentBuffer));
        m_editingSnippetId = 0;
    } else if (mode == OverlayMode::Snippets || mode == OverlayMode::ClipboardHistory) {
        m_requestSearchFocus = true;
        
        // Load data
        if (mode == OverlayMode::ClipboardHistory) {
            m_results = Database::Get().GetClipboardHistory();
        } else {
            m_results = Database::Get().SearchSnippets("");
        }
        
        // Set initial selection - Start with NO selection (-1) so focus remains on search
        m_selectedIndex = -1;
    }
}

void Overlay::EditSnippet(int snippetId) {
    if (snippetId <= 0) return;
    
    Snippet s = Database::Get().GetSnippetById(snippetId);
    if (s.id == 0) return;
    
    m_mode = OverlayMode::Edit;
    m_editingSnippetId = snippetId;
    
    // Safe copy with null termination
    memset(m_titleBuffer, 0, sizeof(m_titleBuffer));
    memset(m_contentBuffer, 0, sizeof(m_contentBuffer));
    
    size_t titleLen = std::min(s.title.length(), sizeof(m_titleBuffer) - 1);
    size_t contentLen = std::min(s.content.length(), sizeof(m_contentBuffer) - 1);
    
    memcpy(m_titleBuffer, s.title.c_str(), titleLen);
    memcpy(m_contentBuffer, s.content.c_str(), contentLen);
    
    m_resetCreationFocus = true;
}

void Overlay::SetSearchFocus() {
    m_requestSearchFocus = true;
}

bool Overlay::HasValidSelection() const {
    return m_selectedIndex >= 0 && m_selectedIndex < (int)m_results.size();
}

void Overlay::ClampSelection() {
    if (m_results.empty()) {
        m_selectedIndex = -1;
    } else {
        // Allow -1 (no selection)
        if (m_selectedIndex < -1) m_selectedIndex = -1;
        if (m_selectedIndex >= (int)m_results.size()) m_selectedIndex = (int)m_results.size() - 1;
    }
}

void Overlay::Render(bool* p_open) {
    if (!p_open || !*p_open) return;
    if (m_mode == OverlayMode::Hidden) return;

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | 
                                    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f); 
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.12f, 0.12f, 0.98f));

    if (ImGui::Begin("Launcher", p_open, window_flags)) {
        
        // --- HEADER ---
        const char* headerText = nullptr;
        switch (m_mode) {
            case OverlayMode::Snippets:         headerText = "SuperSnippet (Snippets) - Drag header to move"; break;
            case OverlayMode::ClipboardHistory: headerText = "SuperSnippet (Clipboard) - Drag header to move"; break;
            case OverlayMode::Creation:         headerText = "SuperSnippet (New Snippet)"; break;
            case OverlayMode::Edit:             headerText = "SuperSnippet (Edit Snippet)"; break;
            default:                            headerText = "SuperSnippet"; break;
        }
        
        ImGui::TextDisabled("%s", headerText);
        ImGui::Separator();
        
        // --- RENDER CONTENT ---
        switch (m_mode) {
            case OverlayMode::Creation:
                HandleCreationInput(p_open);
                DrawCreation();
                break;
            case OverlayMode::Edit:
                HandleEditInput(p_open);
                DrawEdit();
                break;
            case OverlayMode::Snippets:
            case OverlayMode::ClipboardHistory:
                HandleListInput(p_open);
                DrawSearchBar();
                ImGui::Spacing();
                DrawResults();
                break;
            default:
                break;
        }
    }
    ImGui::End();
    
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

void Overlay::HandleListInput(bool* p_open) {
    // ESC - Close overlay
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        *p_open = false;
        return;
    }
    
    // Arrow keys - Navigate list (work even when typing)
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
        if (m_selectedIndex > 0) {
            m_selectedIndex--;
        } else if (m_selectedIndex == 0) {
            // Deselect when going up from first item
            m_selectedIndex = -1;
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
        if (m_results.empty()) {
            // Do nothing if empty
        } else if (m_selectedIndex < (int)m_results.size() - 1) {
            m_selectedIndex++;
        } 
        // If selection is -1 (none), Down Arrow selects 0 (first)
        else if (m_selectedIndex == -1 && !m_results.empty()) {
            m_selectedIndex = 0;
        }
    }
    
    ClampSelection();
    
    // Check if search box is focused (for conditional shortcuts)
    bool searchFocused = false;
    if (ImGuiInputTextState* state = ImGui::GetInputTextState(ImGui::GetID("##Search"))) {
        searchFocused = true;
    }
    
    // Enter - Paste selected item (not when Ctrl is held)
    if (!ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
        if (HasValidSelection() && m_onSelect) {
            m_onSelect(m_results[m_selectedIndex].content);
            return;
        }
    }
    
    // TAB - Create new snippet (only in Snippets mode)
    if (m_mode == OverlayMode::Snippets && ImGui::IsKeyPressed(ImGuiKey_Tab)) {
        SetMode(OverlayMode::Creation);
        return;
    }
    
    // E - Edit selected snippet (only when search is empty, Snippets mode)
    if (m_mode == OverlayMode::Snippets && strlen(m_searchBuffer) == 0) {
        if (ImGui::IsKeyPressed(ImGuiKey_E) && HasValidSelection()) {
            EditSnippet(m_results[m_selectedIndex].id);
            return;
        }
    }
    
    // Delete - Remove selected item
    if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        DeleteSelectedItem();
    }
}

void Overlay::HandleCreationInput(bool* p_open) {
    // ESC - Cancel and go back to snippets
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        SetMode(OverlayMode::Snippets);
    }
}

void Overlay::HandleEditInput(bool* p_open) {
    // ESC - Cancel and go back to snippets
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        SetMode(OverlayMode::Snippets);
    }
}

void Overlay::DeleteSelectedItem() {
    if (!HasValidSelection()) return;
    
    int id = m_results[m_selectedIndex].id;
    
    if (m_mode == OverlayMode::Snippets) {
        Database::Get().DeleteSnippet(id);
        m_results = Database::Get().SearchSnippets(m_searchBuffer);
    } else if (m_mode == OverlayMode::ClipboardHistory) {
        Database::Get().DeleteClipboardEntry(id);
        if (strlen(m_searchBuffer) == 0) {
            m_results = Database::Get().GetClipboardHistory();
        } else {
            m_results = Database::Get().SearchClipboardHistory(m_searchBuffer);
        }
    }
    
    ClampSelection();
}

void Overlay::DrawSearchBar() {
    ImGui::PushItemWidth(-1); 
    
    if (m_requestSearchFocus || m_selectedIndex == -1) {
        ImGui::SetKeyboardFocusHere();
        m_requestSearchFocus = false;
    }

    // Shorter placeholder that fits
    const char* placeholder = (m_mode == OverlayMode::Snippets) 
        ? "Search... (TAB:New  E:Edit  Del:Delete  Enter:Paste)" 
        : "Search... (Del:Delete  Enter:Paste)";

    if (ImGui::InputTextWithHint("##Search", placeholder, m_searchBuffer, IM_ARRAYSIZE(m_searchBuffer))) {
        m_searchChanged = true;
    }
    
    if (m_searchChanged) {
        if (m_mode == OverlayMode::Snippets) {
            m_results = Database::Get().SearchSnippets(m_searchBuffer);
        } else {
            if (strlen(m_searchBuffer) == 0) {
                m_results = Database::Get().GetClipboardHistory();
            } else {
                m_results = Database::Get().SearchClipboardHistory(m_searchBuffer);
            }
        }
        m_searchChanged = false;
        
        // Reset to NO selection on new search
        m_selectedIndex = -1;
    }

    ImGui::PopItemWidth();
}

void Overlay::DrawResults() {
    // Calculate heights - reserve space for action bar at bottom
    float totalHeight = ImGui::GetContentRegionAvail().y;
    float actionBarHeight = 60.0f;  // Height needed for buttons + separator + padding
    float contentHeight = totalHeight - actionBarHeight;
    
    // Ensure minimum content height
    if (contentHeight < 100.0f) contentHeight = 100.0f;
    
    // Create a child window to contain the table - this constrains its height
    // Added ImGuiWindowFlags_NoNav to prevent focus jumping from search bar to this child
    if (ImGui::BeginChild("ResultsArea", ImVec2(0, contentHeight), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoNav)) {
        
        // Table fills the child window
        if (ImGui::BeginTable("ResultsSplit", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable, ImVec2(0, -1))) {
            
            ImGui::TableSetupColumn("List", ImGuiTableColumnFlags_WidthStretch, 0.4f); 
            ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthStretch, 0.6f); 

            ImGui::TableNextRow();
            
            // --- COLUMN 1: LIST ---
            ImGui::TableSetColumnIndex(0);
            DrawListColumn();

            // --- COLUMN 2: PREVIEW ---
            ImGui::TableSetColumnIndex(1);
            DrawPreviewColumn();

            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
    
    // Action bar is rendered AFTER the child, always visible at the bottom
    DrawActionBar();
}

void Overlay::DrawListColumn() {
    // Use -1 for height to fill the available space in the table cell
    float cellHeight = ImGui::GetContentRegionAvail().y;
    // Added ImGuiWindowFlags_NoNav to keep focus on search bar
    ImGui::BeginChild("ListScroll", ImVec2(0, cellHeight), false, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav);
    
    if (m_results.empty()) {
        ImGui::TextDisabled("No items found");
    } else {
        // Disable Nav focus on items so the visual focus (orange border) remains on the Search Bar
        ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);

        for (int i = 0; i < (int)m_results.size(); i++) {
            const auto& item = m_results[i];
            bool isSelected = (i == m_selectedIndex);
            
            // Create truncated display label
            std::string displayLabel = item.title;
            
            // Remove newlines
            size_t firstNewLine = displayLabel.find_first_of("\n\r");
            if (firstNewLine != std::string::npos) {
                displayLabel = displayLabel.substr(0, firstNewLine);
                if (!displayLabel.empty()) displayLabel += "...";
            }
            
            // Truncate long labels
            if (displayLabel.length() > 40) {
                displayLabel = displayLabel.substr(0, 37) + "...";
            }
            
            // Handle empty labels
            if (displayLabel.empty()) {
                displayLabel = "<Empty>";
            }

            // Style selected item
            if (isSelected) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.9f, 0.3f, 1.0f)); 
            }
            
            // Create unique ID using index
            char selectableId[256];
            snprintf(selectableId, sizeof(selectableId), "%s##item%d", displayLabel.c_str(), i);
            
            if (ImGui::Selectable(selectableId, isSelected, ImGuiSelectableFlags_AllowDoubleClick)) {
                // Allow mouse selection to update the manual index
                m_selectedIndex = i;
                
                // Double-click to paste
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && m_onSelect) {
                    m_onSelect(item.content);
                }
            }
            
            if (isSelected) {
                ImGui::PopStyleColor();
                // Keep selected item visible
                if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                    ImGui::SetScrollHereY(0.5f);
                }
            }
        }
        ImGui::PopItemFlag();
    }
    
    ImGui::EndChild(); 
}

void Overlay::DrawPreviewColumn() {
    if (HasValidSelection()) {
        const auto& item = m_results[m_selectedIndex];
        
        ImGui::TextDisabled("Preview:");
        ImGui::Separator();
        
        // Use remaining height in the table cell
        float cellHeight = ImGui::GetContentRegionAvail().y;
        ImGui::BeginChild("PreviewScroll", ImVec2(0, cellHeight), false, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav);
        ImGui::TextWrapped("%s", item.content.c_str());
        ImGui::EndChild();
    } else {
        ImGui::TextDisabled("Select an item to preview");
    }
}

void Overlay::DrawActionBar() {
    // Minimal spacing - just a separator line
    ImGui::Separator();
    
    bool hasSelection = HasValidSelection();
    
    // Prevent keyboard navigation to buttons (mouse only)
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);

    // === PASTE BUTTON (Blue) ===
    if (!hasSelection) ImGui::BeginDisabled();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.4f, 0.6f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.5f, 0.7f, 1.0f));
    if (ImGui::Button("Paste", ImVec2(85, 26))) {
        if (hasSelection && m_onSelect) {
            m_onSelect(m_results[m_selectedIndex].content);
        }
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("Paste to active application (Enter)");
    }
    ImGui::PopStyleColor(2);
    if (!hasSelection) ImGui::EndDisabled();
    
    ImGui::SameLine();
    
    // === EDIT BUTTON (Snippets only) ===
    if (m_mode == OverlayMode::Snippets) {
        if (!hasSelection) ImGui::BeginDisabled();
        if (ImGui::Button("Edit", ImVec2(85, 26))) {
            if (hasSelection) {
                EditSnippet(m_results[m_selectedIndex].id);
            }
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("Edit snippet (E key when search empty)");
        }
        if (!hasSelection) ImGui::EndDisabled();
        ImGui::SameLine();
    }
    
    // === DELETE BUTTON (Red) ===
    if (!hasSelection) ImGui::BeginDisabled();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.3f, 0.3f, 1.0f));
    if (ImGui::Button("Delete", ImVec2(85, 26))) {
        DeleteSelectedItem();
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("Delete item (Delete key)");
    }
    ImGui::PopStyleColor(2);
    if (!hasSelection) ImGui::EndDisabled();
    
    // === NEW BUTTON (Snippets only, Green, Right-aligned) ===
    if (m_mode == OverlayMode::Snippets) {
        float buttonWidth = 95.0f;
        float rightMargin = 25.0f;
        ImGui::SameLine(ImGui::GetWindowWidth() - buttonWidth - rightMargin);
        
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
        if (ImGui::Button("+ New", ImVec2(buttonWidth, 26))) {
            SetMode(OverlayMode::Creation);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Create new snippet (Tab key)");
        }
        ImGui::PopStyleColor(2);
    }
    
    ImGui::PopItemFlag();
}

void Overlay::DrawCreation() {
    ImGui::Text("Create New Snippet");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Title field
    ImGui::Text("Title:");
    ImGui::PushItemWidth(-1);
    
    // Focus title field on first frame
    if (m_resetCreationFocus) { 
        ImGui::SetKeyboardFocusHere(); 
        m_resetCreationFocus = false; 
    }
    
    // Title input - Tab moves to Content
    bool titleActive = false;
    if (ImGui::InputText("##Title", m_titleBuffer, IM_ARRAYSIZE(m_titleBuffer), ImGuiInputTextFlags_EnterReturnsTrue)) {
        // Enter in title moves to content
        ImGui::SetKeyboardFocusHere();
    }
    titleActive = ImGui::IsItemActive();
    ImGui::PopItemWidth();
    
    // Check if Tab was pressed while in Title to move focus to Content
    if (titleActive && ImGui::IsKeyPressed(ImGuiKey_Tab) && !ImGui::GetIO().KeyShift) {
        ImGui::SetKeyboardFocusHere();
    }
    
    ImGui::Spacing();
    ImGui::Text("Content:");
    
    // Calculate content area height - leave room for buttons
    float contentHeight = ImGui::GetContentRegionAvail().y - 50.0f;
    contentHeight = std::max(contentHeight, 150.0f);
    
    // Content multiline - Tab inserts tab character
    ImGui::InputTextMultiline("##Content", m_contentBuffer, IM_ARRAYSIZE(m_contentBuffer), 
                               ImVec2(-1, contentHeight), ImGuiInputTextFlags_AllowTabInput);
    
    ImGui::Spacing();
    
    // === BUTTONS ===
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
    
    bool canSave = strlen(m_contentBuffer) > 0;
    if (!canSave) ImGui::BeginDisabled();
    
    bool saveClicked = ImGui::Button("Save Snippet", ImVec2(120, 26));
    bool ctrlEnter = ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Enter);
    
    if ((saveClicked || ctrlEnter) && canSave) {
        std::string title = (strlen(m_titleBuffer) > 0) ? m_titleBuffer : "Untitled";
        Database::Get().AddSnippet(title, m_contentBuffer);
        SetMode(OverlayMode::Snippets);
    }
    
    if (!canSave) ImGui::EndDisabled();
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    
    if (ImGui::Button("Cancel", ImVec2(90, 26))) {
        SetMode(OverlayMode::Snippets);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("Tab: Next field | Ctrl+Enter: Save | ESC: Cancel");
}

void Overlay::DrawEdit() {
    ImGui::Text("Edit Snippet");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Title field
    ImGui::Text("Title:");
    ImGui::PushItemWidth(-1);
    
    // Focus title field on first frame
    if (m_resetCreationFocus) { 
        ImGui::SetKeyboardFocusHere(); 
        m_resetCreationFocus = false; 
    }
    
    // Title input - Tab moves to Content
    bool titleActive = false;
    if (ImGui::InputText("##Title", m_titleBuffer, IM_ARRAYSIZE(m_titleBuffer), ImGuiInputTextFlags_EnterReturnsTrue)) {
        // Enter in title moves to content
        ImGui::SetKeyboardFocusHere();
    }
    titleActive = ImGui::IsItemActive();
    ImGui::PopItemWidth();
    
    // Check if Tab was pressed while in Title to move focus to Content
    if (titleActive && ImGui::IsKeyPressed(ImGuiKey_Tab) && !ImGui::GetIO().KeyShift) {
        ImGui::SetKeyboardFocusHere();
    }
    
    ImGui::Spacing();
    ImGui::Text("Content:");
    
    // Calculate content area height - leave room for buttons 
    float contentHeight = ImGui::GetContentRegionAvail().y - 50.0f;
    contentHeight = std::max(contentHeight, 150.0f);
    
    // Content multiline - Tab inserts tab character
    ImGui::InputTextMultiline("##Content", m_contentBuffer, IM_ARRAYSIZE(m_contentBuffer), 
                               ImVec2(-1, contentHeight), ImGuiInputTextFlags_AllowTabInput);
    
    ImGui::Spacing();
    
    // === BUTTONS ===
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
    
    bool canSave = strlen(m_contentBuffer) > 0 && m_editingSnippetId > 0;
    if (!canSave) ImGui::BeginDisabled();
    
    bool saveClicked = ImGui::Button("Save Changes", ImVec2(120, 26));
    bool ctrlEnter = ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Enter);
    
    if ((saveClicked || ctrlEnter) && canSave) {
        std::string title = (strlen(m_titleBuffer) > 0) ? m_titleBuffer : "Untitled";
        Database::Get().UpdateSnippet(m_editingSnippetId, title, m_contentBuffer);
        SetMode(OverlayMode::Snippets);
    }
    
    if (!canSave) ImGui::EndDisabled();
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    
    // Delete button (red)
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.3f, 0.3f, 1.0f));
    if (ImGui::Button("Delete", ImVec2(80, 26))) {
        if (m_editingSnippetId > 0) {
            Database::Get().DeleteSnippet(m_editingSnippetId);
            SetMode(OverlayMode::Snippets);
        }
    }
    ImGui::PopStyleColor(2);
    
    ImGui::SameLine();
    
    if (ImGui::Button("Cancel", ImVec2(80, 26))) {
        SetMode(OverlayMode::Snippets);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("Tab: Next field | Ctrl+Enter: Save");
}

