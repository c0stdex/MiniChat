#pragma once
#include <algorithm>
#include <codecvt>
#include <locale>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// Длина строки без последнего символа UTF-8, если он обрезан.
inline size_t completeUtf8(const std::string& s) {
    size_t start=s.size();
    for (int i=0;i<4 && start>0;++i) {
        unsigned char c=s[--start];
        if ((c&0xc0)==0x80) continue;
        size_t length=c>=0xf0 ? 4 : c>=0xe0 ? 3 : c>=0xc0 ? 2 : 1;
        return start+length>s.size() ? start : s.size();
    }
    return s.size();
}

// Подбираем короткие цитаты, не создавая второй копии переписки на диске.
class Recall {
    using Text = std::wstring;
    struct Quote { int score; std::string text; };
    std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8{"", L""};
    std::set<Text> keywords;
    std::vector<Quote> best;
    bool recap, nameFound = false;
    int rows = 0;

    static Text lower(Text s) {
        for (auto& c : s) {
            if (c >= L'А' && c <= L'Я') c += L'а' - L'А';
            if (c >= L'A' && c <= L'Z') c += L'a' - L'A';
            if (c == L'Ё' || c == L'ё') c = L'е';
        }
        return s;
    }

    static bool contains(const Text& s, std::initializer_list<const wchar_t*> patterns) {
        for (auto p : patterns) if (s.find(p) != Text::npos) return true;
        return false;
    }

    // Учитываем разные окончания: например, «гитара» и «гитаре».
    static std::set<Text> words(const Text& s) {
        static const Text separators = L" \t\r\n.,;:!?()[]{}<>/\"«»—-";
        static const std::set<Text> skip = {
            L"как",L"что",L"чем",L"мне",L"меня",L"мой",L"моя",L"мои",L"мое",L"для",
            L"это",L"какой",L"какая",L"какие",L"тебя",L"про",L"напомни",L"помнишь"
        };
        std::set<Text> result;
        for (auto i=s.find_first_not_of(separators); i!=Text::npos;) {
            auto end=s.find_first_of(separators,i);
            auto word=s.substr(i,end-i);
            if (word.size()>=3 && !skip.count(word))
                result.insert(word.substr(0,5));
            i=s.find_first_not_of(separators,end);
        }
        return result;
    }

    void consider(const Text& sentence, bool assistant) {
        if (sentence.empty() || sentence.size()>280) return;
        auto text=lower(sentence);
        if (contains(text,{L"```",L"http://",L"https://"})) return;
        bool question = text.back()==L'?';
        bool name=!assistant && !question && (text.rfind(L"меня зовут ",0)==0 ||
                  text.rfind(L"мое имя ",0)==0 || text.rfind(L"my name is ",0)==0);
        if (name && nameFound) return;
        if (name) nameFound=true;
        int score = 0;
        if (!assistant && !question) {
            if (name) score=6;
            else if (contains(text,{L"запомни",L"remember "})) score=5;
            else if (contains(L" "+text,{L" я ",L" у меня ",L" мой ",L" моя ",L" мое ",
                          L" мои ",L" мне ",L" i ",L" my "})) score=2;
        }
        for (const auto& word : words(text))
            if (keywords.count(word)) score+=8;
        if (recap && rows<=2) score+=4;
        if (!score || (question && !recap)) return;
        std::string quote=(assistant ? "MiniChat: " : "User: ")+utf8.to_bytes(sentence);
        for (const auto& q : best) if (q.text==quote) return;
        // При одинаковой оценке первой остаётся более свежая запись.
        auto pos=std::find_if(best.begin(),best.end(),[score](const Quote& q){return q.score<score;});
        best.insert(pos,{score,quote});
        if (best.size()>6) best.pop_back();
    }

    void scan(const char* raw, bool assistant) {
        // Одна повреждённая запись не должна ломать память остальных чатов.
        std::string bytes=raw;
        bytes.resize(completeUtf8(bytes));
        Text s;
        try { s=utf8.from_bytes(bytes); } catch (const std::range_error&) { return; }
        size_t start=0;
        for (size_t i=0;i<s.size();++i) {
            bool line=s[i]==L'\n'||s[i]==L'\r';
            bool stop=(s[i]==L'.'||s[i]==L'!'||s[i]==L'?') &&
                      (i+1==s.size() || s[i+1]==L' ');
            if (!line && !stop) continue;
            consider(s.substr(start,i-start+!line),assistant);
            start=i+1;
            while (start<s.size() && s[start]==L' ') ++start;
            i=start-1;
        }
        if (start<s.size()) consider(s.substr(start),assistant);
    }

public:
    explicit Recall(const std::string& question) {
        auto q=lower(utf8.from_bytes(question));
        keywords=words(q);
        recap=contains(q,{L"прошл",L"предыдущ",L"обсуждал",L"говорили",L"советовал",
                           L"предлагал",L"продолжим",L"last chat",L"previous"});
    }
    void add(const char* question,const char* answer) {
        ++rows;
        scan(question,false);
        if (recap && answer) scan(answer,true);
    }
    std::vector<std::string> quotes() const {
        std::vector<std::string> result;
        for (const auto& q:best) result.push_back(q.text);
        return result;
    }
    bool includeAnswers() const { return recap; }
};
