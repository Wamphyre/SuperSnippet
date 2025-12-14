#include "Database.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

Database::~Database() {
    Close();
}

std::string Database::GetExecutablePath() {
#ifdef _WIN32
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    std::string exePath(path);
    size_t lastSlash = exePath.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        return exePath.substr(0, lastSlash + 1);
    }
    return "";
#else
    return "";
#endif
}

bool Database::Init(const std::string& dbName) {
    // Build full path: executable directory + database name
    std::string fullPath = GetExecutablePath() + dbName;
    
    int rc = sqlite3_open(fullPath.c_str(), &m_db);
    if (rc) {
        std::cerr << "Can't open database: " << sqlite3_errmsg(m_db) << std::endl;
        return false;
    }
    CreateTables();
    return true;
}

void Database::Close() {
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

void Database::CreateTables() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS snippets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title TEXT NOT NULL,
            content TEXT NOT NULL,
            type TEXT DEFAULT 'text',
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
        
        CREATE TABLE IF NOT EXISTS clipboard_history (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            content TEXT NOT NULL,
            copied_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
    )";
    
    char* errMsg = 0;
    int rc = sqlite3_exec(m_db, sql, 0, 0, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

bool Database::AddSnippet(const std::string& title, const std::string& content) {
    const char* sql = "INSERT INTO snippets (title, content) VALUES (?, ?);";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, content.c_str(), -1, SQLITE_STATIC);
        
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true;
    }
    return false;
}

bool Database::UpdateSnippet(int id, const std::string& title, const std::string& content) {
    const char* sql = "UPDATE snippets SET title = ?, content = ? WHERE id = ?;";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, content.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, id);
        
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true;
    }
    return false;
}

bool Database::DeleteSnippet(int id) {
    const char* sql = "DELETE FROM snippets WHERE id = ?;";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return true;
    }
    return false;
}

Snippet Database::GetSnippetById(int id) {
    Snippet s;
    const char* sql = "SELECT id, title, content, type FROM snippets WHERE id = ?;";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            s.id = sqlite3_column_int(stmt, 0);
            s.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            s.content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            s.type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        }
        sqlite3_finalize(stmt);
    }
    return s;
}

std::vector<Snippet> Database::SearchSnippets(const std::string& query) {
    std::vector<Snippet> results;
    std::string sql;
    if (query.empty()) {
        sql = "SELECT id, title, content, type FROM snippets ORDER BY title ASC;";
    } else {
        sql = "SELECT id, title, content, type FROM snippets WHERE title LIKE ? OR content LIKE ? ORDER BY title ASC;";
    }
    
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, 0) == SQLITE_OK) {
        if (!query.empty()) {
            std::string searchPat = "%" + query + "%";
            sqlite3_bind_text(stmt, 1, searchPat.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, searchPat.c_str(), -1, SQLITE_TRANSIENT);
        }

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Snippet s;
            s.id = sqlite3_column_int(stmt, 0);
            s.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            s.content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            const char* typePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            s.type = typePtr ? typePtr : "text";
            results.push_back(s);
        }
        sqlite3_finalize(stmt);
    }
    return results;
}

std::vector<Snippet> Database::SearchClipboardHistory(const std::string& query) {
    std::vector<Snippet> results;
    const char* sql = "SELECT id, content FROM clipboard_history WHERE content LIKE ? ORDER BY copied_at DESC;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        std::string searchPat = "%" + query + "%";
        sqlite3_bind_text(stmt, 1, searchPat.c_str(), -1, SQLITE_TRANSIENT);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Snippet s;
            s.id = sqlite3_column_int(stmt, 0);
            s.content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            s.title = s.content; 
            s.type = "clipboard";
            results.push_back(s);
        }
        sqlite3_finalize(stmt);
    }
    return results;
}


void Database::AddClipboardEntry(const std::string& content) {
    // 1. Insert new entry
    const char* sqlInsert = "INSERT INTO clipboard_history (content) VALUES (?);";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(m_db, sqlInsert, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, content.c_str(), -1, SQLITE_STATIC);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    // 2. Cleanup: Keep only last 50 entries
    int count = 0;
    const char* sqlCount = "SELECT COUNT(*) FROM clipboard_history;";
    if (sqlite3_prepare_v2(m_db, sqlCount, -1, &stmt, 0) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            count = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }

    if (count > 50) {
        // Delete oldest entries
        const char* sqlDel = "DELETE FROM clipboard_history WHERE id IN (SELECT id FROM clipboard_history ORDER BY copied_at ASC LIMIT ?);";
        if (sqlite3_prepare_v2(m_db, sqlDel, -1, &stmt, 0) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, count - 50);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

bool Database::DeleteClipboardEntry(int id) {
    const char* sql = "DELETE FROM clipboard_history WHERE id = ?;";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return true;
    }
    return false;
}

std::vector<Snippet> Database::GetClipboardHistory() {
    std::vector<Snippet> results;
    const char* sql = "SELECT id, content FROM clipboard_history ORDER BY copied_at DESC;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, 0) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Snippet s;
            s.id = sqlite3_column_int(stmt, 0);
            s.content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            s.title = s.content;
            s.type = "clipboard";
            results.push_back(s);
        }
        sqlite3_finalize(stmt);
    }
    return results;
}
