#include "../history.h"
#include <cassert>
#include <cstdio>
#include <unistd.h>

using namespace std;

static bool has(const vector<string>& quotes, const string& text) {
    for (const auto& q : quotes) if (q.find(text) != string::npos) return true;
    return false;
}

static void storesChats() {
    History h(":memory:");
    assert(h.chats().empty());
    h.save({"first", "one"}, "a");
    h.save({"second", "two", "[1]"}, "a");
    h.save({"other", "three"}, "b");

    auto turns = h.recent("a");
    assert(turns.size() == 2);
    assert(turns[0].question == "second" && turns[1].answer == "one");
    // Источники нужны только при открытии всего чата.
    assert(turns[0].sources == "[]");
    assert(h.recent("a", -1)[0].sources == "[1]");
    assert(h.recent("a", 1).size() == 1);

    auto chats = h.chats();
    assert(chats.size() == 2);
    assert(chats[0].first == "b" && chats[1].second == "first");

    h.clear("a");
    assert(h.recent("a").empty());
    assert(h.recent("b").size() == 1);
}

static void recallsOtherChats() {
    History h(":memory:");
    h.save({"Меня зовут Анна. Я учусь играть на гитаре.", "Посоветую начать с аккордов."}, "a");

    assert(has(h.recall("new", "Как меня зовут?"), "Меня зовут Анна."));
    assert(has(h.recall("new", "Расскажи про гитару"), "гитаре"));
    // Текущий чат не цитируется, ответы нужны только для вопроса о прошлом.
    assert(h.recall("a", "Расскажи про гитару").empty());
    assert(!has(h.recall("new", "Расскажи про гитару"), "MiniChat:"));
    assert(has(h.recall("new", "Что ты советовал в прошлый раз?"), "MiniChat: Посоветую"));

    h.clear("a");
    assert(h.recall("new", "Как меня зовут?").empty());
}

static void survivesBrokenText() {
    const string recap = "О чём мы говорили в прошлый раз?";
    History h(":memory:");
    h.save({"Расскажи о космосе", "Космос огромен. Звёзды горят \xd0"}, "cut");
    auto quotes = h.recall("new", recap);
    assert(has(quotes, "Космос огромен.") && has(quotes, "Звёзды горят"));

    h.save({"Вопрос", "broken \xff bytes inside"}, "bad");
    quotes = h.recall("new", recap);
    assert(has(quotes, "Космос огромен.") && !has(quotes, "broken"));
}

static void trimsIncompleteCharacter() {
    assert(completeUtf8("") == 0);
    assert(completeUtf8("abc") == 3);
    for (const string letter : {"я", "€", "😀"}) {
        assert(completeUtf8("a" + letter) == 1 + letter.size());
        for (size_t n = 1; n < letter.size(); ++n)
            assert(completeUtf8("a" + letter.substr(0, n)) == 1);
    }
}

static void upgradesOldDatabase() {
    char path[] = "/tmp/minichat-history-XXXXXX";
    int file = mkstemp(path);
    assert(file >= 0);
    close(file);
    sqlite3* db = nullptr;
    assert(sqlite3_open(path, &db) == SQLITE_OK);
    assert(sqlite3_exec(db, "CREATE TABLE turns(id INTEGER PRIMARY KEY, question TEXT NOT NULL, "
                            "answer TEXT NOT NULL);"
                            "INSERT INTO turns(question,answer) VALUES('q','a')",
                        nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(db);
    for (int i = 0; i < 2; ++i) { // Повторное открытие не меняет схему ещё раз.
        History h(path);
        auto turns = h.recent("legacy", -1);
        assert(turns.size() == 1 && turns[0].question == "q" && turns[0].sources == "[]");
    }
    remove(path);
}

int main() {
    storesChats();
    recallsOtherChats();
    survivesBrokenText();
    trimsIncompleteCharacter();
    upgradesOldDatabase();
}
