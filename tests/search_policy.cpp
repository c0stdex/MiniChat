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

    using namespace internet;
    assert(folded("Ёлка И Cat") == "елка и cat");
    assert(withoutInstruction("Кто такой Лионель Месси? Найди источники") == "Кто такой Лионель Месси");
    assert(withoutInstruction("What is CMake? Find sources.") == "What is CMake");
    assert(withoutInstruction("Найди источники") == "Найди источники");
    assert(withoutInstruction("Какая погода в Киеве?") == "Какая погода в Киеве");

    assert(pictureSubject("Покажи фото кота") == "кота");
    assert(pictureSubject("show me a photo of a Cat") == "Cat");
    assert(pictureSubject("latest news") == "latest news");

    assert(newsTopic("Последние новости о космосе") == "космосе");
    assert(newsTopic("latest news about Intel") == "Intel");
    assert(newsTopic("новости Формулы 1") == "Формулы 1");
    assert(newsTopic("Последние новости") == "новости");
    assert(newsTopic("about that news") == "about that news");
    assert(newsEdition("космосе") == "hl=ru&gl=RU&ceid=RU:ru");
    assert(newsEdition("новини Києва") == "hl=uk&gl=UA&ceid=UA:uk");
    assert(newsEdition("Intel") == "hl=en-US&gl=US&ceid=US:en");

    assert(nominatives("кота") == "кот");
    assert(nominatives("собаки").rfind("собака|", 0) == 0);
    assert(nominatives("красной площади").empty());
    assert(nominatives("cat").empty());
}
