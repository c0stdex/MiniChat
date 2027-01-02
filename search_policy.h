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

// Нижний регистр для латиницы и русских букв, «ё» заменяется на «е».
// Длина строки не меняется.
inline std::string folded(std::string s) {
    for (size_t i=0;i<s.size();++i) {
        unsigned char c=s[i];
        if (c>='A' && c<='Z') s[i]+=32;
        if (c!=0xd0 || i+1==s.size()) continue;
        unsigned char b=s[++i];
        if (b==0x81) s[i]=char(0xb5);
        else if (b>=0x90 && b<=0x9f) s[i]=char(b+32);
        else if (b>=0xa0 && b<=0xaf) {s[i-1]=char(0xd1);s[i]=char(b-32);}
    }
    return s;
}

inline void trimQuery(std::string& s) {
    const auto end=s.find_last_not_of(" ?.!,;:");
    s.erase(end==std::string::npos ? 0 : end+1);
    s.erase(0,s.find_first_not_of(' '));
}

// «Кто такой X? Найди источники» — конец фразы просит искать, а не уточняет тему.
inline std::string withoutInstruction(const std::string& question) {
    std::string query=question;
    trimQuery(query);
    const auto lower=folded(query);
    for (const std::string tail:{"найди источники","найди в интернете","поищи в интернете",
             "проверь в интернете","find sources","search the web","search online"}) {
        if (lower.size()<=tail.size() || lower.compare(lower.size()-tail.size(),tail.size(),tail)!=0) continue;
        std::string rest=query.substr(0,query.size()-tail.size());
        trimQuery(rest);
        return rest.empty() ? query : rest;
    }
    return query;
}

inline std::string pictureSubject(const std::string& query) {
    const auto lower=folded(query);
    for (const std::string keyword:{"photo of ","picture of ","image of ","portrait of ",
             "фото ","картинку ","картинки ","изображение ","портрет "}) {
        auto pos=lower.find(keyword);
        if (pos==std::string::npos) continue;
        pos+=keyword.size();
        for (const std::string article:{"a ","an ","the "})
            if (lower.compare(pos,article.size(),article)==0) { pos+=article.size(); break; }
        if (pos<query.size()) return query.substr(pos);
    }
    return query;
}

// «Последние новости о космосе» → «космосе», «latest news about Intel» → «Intel».
inline std::string newsTopic(const std::string& query) {
    std::string topic=query;
    for (bool found=true;found;) {
        found=false;
        for (const std::string word:{"последние ","свежие ","новости ","the ","latest ","recent ","news "})
            if (folded(topic).rfind(word,0)==0) { topic.erase(0,word.size()); found=true; }
    }
    if (topic!=query)
        for (const std::string word:{"о ","об ","обо ","про ","about ","on ","of "})
            if (folded(topic).rfind(word,0)==0) { topic.erase(0,word.size()); break; }
    trimQuery(topic);
    return topic.empty() ? query : topic;
}

inline std::string newsEdition(const std::string& query) {
    if (mentions(query,{"і","ї","є","ґ","І","Ї","Є","Ґ"})) return "hl=uk&gl=UA&ceid=UA:uk";
    if (query.find_first_of("\xd0\xd1")!=std::string::npos) return "hl=ru&gl=RU&ceid=RU:ru";
    return "hl=en-US&gl=US&ceid=US:en";
}

// Возможные именительные формы одного русского слова через «|»:
// «кота» → «кот», «кошки» → «кошка|кошкя|кошкь». Несуществующие не найдутся.
inline std::string nominatives(const std::string& word) {
    if (word.size()<6 || word.find(' ')!=std::string::npos) return {};
    const std::string stem=word.substr(0,word.size()-2), ending=word.substr(word.size()-2);
    if (ending=="а") return stem;
    if (ending=="ы" || ending=="у") return stem+"а";
    if (ending=="и") return stem+"а|"+stem+"я|"+stem+"ь";
    if (ending=="я") return stem+"ь|"+stem+"й";
    return {};
}
}
