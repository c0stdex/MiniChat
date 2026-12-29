#include "../search_policy.h"
#include <cassert>

int main() {
    for (const auto* question : {
        "привет", "кто такой эйнштейн?", "объясни фотосинтез",
        "напиши код на c++", "write a weather app", "translate the news",
        "напиши рассказ про новости", "what is a photograph?",
        "explain the solar system", "реши 2 + 2", "не ищи в интернете погоду"
    }) {
        assert(!internet::needsSearch(question));
        assert(!internet::wantsPictures(question));
    }
    for (const auto* question : {
        "какая погода сегодня?", "latest news", "current exchange rate",
        "найди в интернете информацию об эйнштейне",
        "read https://example.com", "search the web for cpp documentation"
    }) {
        assert(internet::needsSearch(question));
        assert(!internet::wantsPictures(question));
    }
    for (const auto* question : {
        "покажи фото каната из аниме", "фото эйнштейна",
        "show me a photo of a cat", "find a picture of mars"
    }) {
        assert(internet::needsSearch(question));
        assert(internet::wantsPictures(question));
    }
    assert(!internet::wantsPictures("latest news, no images"));
    assert(!internet::wantsPictures("покажи фото, нет, только текст"));
    assert(!internet::needsSearch("don't search, explain https://example.com"));
}
