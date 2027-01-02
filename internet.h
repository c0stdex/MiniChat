#pragma once
#include <functional>
#include <string>
#include <vector>

namespace internet {
struct Source {
    std::string title, url, text, kind;
    std::string thumbnailUrl, credit, mime, picture;
    bool biography = false;
};
struct SearchResult {
    std::vector<Source> sources;
    std::string directReply;
    // Пусто, если поиск не требовался или удался. Иначе "unavailable"
    // (нет связи с поиском) или "empty" (ничего не найдено).
    std::string notice;
};
using Cancelled = std::function<bool()>;
void initialize();
SearchResult search(const std::string& question, const Cancelled& cancelled);
}
