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
};
using Cancelled = std::function<bool()>;
void initialize();
SearchResult search(const std::string& question, const Cancelled& cancelled);
}
