#pragma once
#include <sqlite3.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
#include "memory.h"

struct Turn {
    std::string question, answer, sources = "[]";
};

class History {
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db{nullptr, sqlite3_close};

    void check(int result) const {
        if (result != SQLITE_OK)
            throw std::runtime_error(std::string("История: ") + sqlite3_errmsg(db.get()));
    }

    auto prepare(const char* sql) const {
        sqlite3_stmt* statement = nullptr;
        check(sqlite3_prepare_v2(db.get(), sql, -1, &statement, nullptr));
        return std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>(
            statement, sqlite3_finalize);
    }

public:
    explicit History(const char* path) {
        sqlite3* handle = nullptr;
        int result = sqlite3_open(path, &handle);
        db.reset(handle);
        check(result);
        check(sqlite3_exec(handle, "CREATE TABLE IF NOT EXISTS turns("
            "id INTEGER PRIMARY KEY, question TEXT NOT NULL, answer TEXT NOT NULL)",
            nullptr, nullptr, nullptr));
        auto columns = prepare("SELECT count(*) FROM pragma_table_info('turns') WHERE name='chat'");
        if (sqlite3_step(columns.get()) != SQLITE_ROW) throw std::runtime_error("Ошибка схемы истории");
        bool migrate = !sqlite3_column_int(columns.get(), 0);
        columns.reset();
        if (migrate)
            check(sqlite3_exec(handle, "ALTER TABLE turns ADD COLUMN chat TEXT NOT NULL DEFAULT 'legacy'",
                               nullptr, nullptr, nullptr));
        auto sources = prepare("SELECT count(*) FROM pragma_table_info('turns') WHERE name='sources'");
        if (sqlite3_step(sources.get()) != SQLITE_ROW) throw std::runtime_error("Ошибка схемы источников");
        bool addSources = !sqlite3_column_int(sources.get(), 0);
        sources.reset();
        if (addSources)
            check(sqlite3_exec(handle,"ALTER TABLE turns ADD COLUMN sources TEXT NOT NULL DEFAULT '[]'",
                               nullptr,nullptr,nullptr));
    }

    // Сохраняем вопрос и ответ вместе, только после успешной генерации.
    void save(const Turn& turn, const std::string& chat = "legacy") {
        auto stmt = prepare("INSERT INTO turns(question,answer,chat,sources) VALUES(?,?,?,?)");
        check(sqlite3_bind_text(stmt.get(), 4, turn.sources.c_str(), -1, SQLITE_TRANSIENT));
        check(sqlite3_bind_text(stmt.get(), 3, chat.c_str(), -1, SQLITE_TRANSIENT));
        check(sqlite3_bind_text(stmt.get(), 1, turn.question.c_str(), -1, SQLITE_TRANSIENT));
        check(sqlite3_bind_text(stmt.get(), 2, turn.answer.c_str(), -1, SQLITE_TRANSIENT));
        int result = sqlite3_step(stmt.get());
        if (result != SQLITE_DONE) check(result);
    }

    std::vector<Turn> recent(const std::string& chat = "legacy", int limit = 12) const {
        auto stmt = prepare("SELECT question,answer,CASE WHEN ?2<0 THEN sources ELSE '[]' END "
                            "FROM turns WHERE chat=?1 ORDER BY id DESC LIMIT ?2");
        check(sqlite3_bind_text(stmt.get(), 1, chat.c_str(), -1, SQLITE_TRANSIENT));
        check(sqlite3_bind_int(stmt.get(), 2, limit));
        std::vector<Turn> turns;
        int result;
        while ((result = sqlite3_step(stmt.get())) == SQLITE_ROW) {
            turns.push_back({reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(), 0)),
                             reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(), 1)),
                             reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(), 2))});
        }
        if (result != SQLITE_DONE) check(result);
        return turns; // Сначала самые свежие.
    }

    std::vector<std::string> recall(const std::string& chat, const std::string& question) const {
        Recall search(question);
        auto stmt = prepare("SELECT question,CASE WHEN ? THEN answer END FROM turns "
                            "WHERE chat<>? ORDER BY id DESC");
        check(sqlite3_bind_int(stmt.get(), 1, search.includeAnswers()));
        check(sqlite3_bind_text(stmt.get(), 2, chat.c_str(), -1, SQLITE_TRANSIENT));
        int rc;
        while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW)
            search.add(reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(), 0)),
                       reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(), 1)));
        if (rc != SQLITE_DONE) check(rc);
        return search.quotes();
    }

    std::vector<std::pair<std::string,std::string>> chats() const {
        auto stmt = prepare("SELECT chat,substr(question,1,80) FROM turns JOIN "
            "(SELECT min(id) AS first,max(id) AS last FROM turns GROUP BY chat) "
            "ON id=first ORDER BY last DESC");
        std::vector<std::pair<std::string,std::string>> result;
        int rc;
        while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW)
            result.emplace_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(),0)),
                                reinterpret_cast<const char*>(sqlite3_column_text(stmt.get(),1)));
        if (rc != SQLITE_DONE) check(rc);
        return result;
    }

    void clear(const std::string& chat = "legacy") {
        auto stmt = prepare("DELETE FROM turns WHERE chat=?");
        check(sqlite3_bind_text(stmt.get(), 1, chat.c_str(), -1, SQLITE_TRANSIENT));
        int rc = sqlite3_step(stmt.get());
        if (rc != SQLITE_DONE) check(rc);
    }
};
