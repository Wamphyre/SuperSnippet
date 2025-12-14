#pragma once
#include <string>
#include <vector>
#include <sqlite3.h>

struct Snippet {
    int id = 0;
    std::string title;
    std::string content;
    std::string type; // "text", "image_path", etc.
};

class Database {
public:
    static Database& Get() {
        static Database instance;
        return instance;
    }

    // Initialize DB. Uses "supersnippet.db" in the executable directory.
    bool Init(const std::string& dbName = "supersnippet.db");
    void Close();

    // Snippet Management
    bool AddSnippet(const std::string& title, const std::string& content);
    bool UpdateSnippet(int id, const std::string& title, const std::string& content);
    bool DeleteSnippet(int id);
    std::vector<Snippet> SearchSnippets(const std::string& query);
    Snippet GetSnippetById(int id);
    
    // Clipboard History Management (Limited to 50 entries)
    void AddClipboardEntry(const std::string& content);
    std::vector<Snippet> GetClipboardHistory();
    std::vector<Snippet> SearchClipboardHistory(const std::string& query);
    bool DeleteClipboardEntry(int id);

private:
    Database() = default;
    ~Database();
    
    void CreateTables();
    std::string GetExecutablePath();

    sqlite3* m_db = nullptr;
};
