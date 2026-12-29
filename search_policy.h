#pragma once
#include <initializer_list>
#include <string>

namespace internet {
// The caller supplies lowercase text. Web access is permission, not a
// requirement to search for every message.
inline bool mentions(const std::string& text, std::initializer_list<const char*> phrases) {
    for (const auto* phrase : phrases)
        if (text.find(phrase) != std::string::npos) return true;
    return false;
}

inline bool wantsPictures(const std::string& text) {
    if (mentions(text, {"без фото", "без картин", "без изображен", "только текст",
                        "no photos", "no images", "without pictures", "text only"})) return false;
    return mentions(text, {
        "покажи фото", "покажи картин", "покажи изображен", "покажи портрет",
        "пришли фото", "пришли картин", "скинь фото", "скинь картин",
        "найди фото", "найди картин", "найди изображен",
        "photo of ", "picture of ", "image of ", "portrait of "
    }) || text.rfind("фото ",0)==0 || text.rfind("портрет ",0)==0;
}

inline bool needsSearch(const std::string& text) {
    if (mentions(text, {"не ищи", "без интернета", "без поиска", "don't search",
                        "do not search", "without searching", "no web search"})) return false;
    if (text.find("https://")!=std::string::npos || wantsPictures(text)) return true;
    if (mentions(text, {"найди в интернете", "поищи", "погугли", "найди источники",
                        "проверь в интернете", "search the web", "search online",
                        "look up ", "find sources", "search for "})) return true;
    // Creative, coding and translation tasks don't become searches merely
    // because their subject mentions news, weather or photographs.
    if (mentions(text, {"напиши", "сочини", "придумай", "переведи", "исправь код",
                        "write ", "translate ", "compose ", "draft ", "debug ",
                        "implement ", "brainstorm "})) return false;
    return mentions(text, {
        "новости", "последние новости", "свежие", "сегодня", "сейчас", "актуальн",
        "погод", "курс валют", "сколько стоит", "цена ", "цены ",
        "последняя версия", "последнюю версию",
        "news", "latest ", "today", "current ", "right now", "weather",
        "exchange rate", "stock price", "how much does", "recent "
    });
}
}
