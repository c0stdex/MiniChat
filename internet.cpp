#include "internet.h"
#include "search_policy.h"
#include <curl/curl.h>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>
#include <nlohmann/json.hpp>
#include <arpa/inet.h>
#include <algorithm>
#include <ctime>
#include <future>
#include <memory>
#include <sstream>
#include <string_view>
#include <stdexcept>

namespace internet {
using namespace std;
using json = nlohmann::json;

void initialize() {
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
        throw runtime_error("Could not start libcurl.");
    xmlInitParser();
}

namespace {
// Проверяем фактический адрес подключения, в том числе после перенаправлений.
curl_socket_t publicSocket(void*, curlsocktype, curl_sockaddr* address) {
    if (address->family != AF_INET) return CURL_SOCKET_BAD;
    const auto* ip = reinterpret_cast<const sockaddr_in*>(&address->addr);
    uint32_t n = ntohl(ip->sin_addr.s_addr);
    if (ntohs(ip->sin_port)!=443 || n>>24==0 || n>>24==10 || n>>24==127 ||
        n>>22==0x191 || n>>16==0xa9fe || n>>20==0xac1 || n>>16==0xc0a8 ||
        n>>16==0xc000 || n>>17==0x6309 || n>>8==0xc63364 || n>>8==0xcb0071 ||
        n>>8==0xc05863 || n>>24>=224) return CURL_SOCKET_BAD;
    return socket(address->family,address->socktype,address->protocol);
}

struct Download {
    string data, type, url;
    size_t limit;
    static size_t write(char* bytes,size_t size,size_t count,void* context) {
        auto& self=*static_cast<Download*>(context);
        if (size*count>self.limit-self.data.size()) return 0;
        self.data.append(bytes,size*count);
        return size*count;
    }
    static int progress(void* ptr,curl_off_t,curl_off_t,curl_off_t,curl_off_t) {
        return (*static_cast<const Cancelled*>(ptr))();
    }
};

Download get(const string& url, const Cancelled& cancelled, size_t limit=3500000) {
    if (url.rfind("https://",0)!=0 || url.size()>4096 || url.find_first_of("\\\r\n\t ")!=string::npos)
        throw runtime_error("Please use a public HTTPS link.");
    unique_ptr<CURL,decltype(&curl_easy_cleanup)> handle(curl_easy_init(),curl_easy_cleanup);
    auto c=handle.get();
    if (!c) throw runtime_error("Connection failed.");
    Download result{{},{},{},limit};
    curl_easy_setopt(c,CURLOPT_URL,url.c_str());
    curl_easy_setopt(c,CURLOPT_USERAGENT,"MiniChat/1.0 (local educational assistant; macOS)");
    curl_easy_setopt(c,CURLOPT_PROXY,"");
    curl_easy_setopt(c,CURLOPT_PROTOCOLS_STR,"https");
    curl_easy_setopt(c,CURLOPT_REDIR_PROTOCOLS_STR,"https");
    curl_easy_setopt(c,CURLOPT_DISALLOW_USERNAME_IN_URL,1L);
    curl_easy_setopt(c,CURLOPT_IPRESOLVE,CURL_IPRESOLVE_V4);
    curl_easy_setopt(c,CURLOPT_OPENSOCKETFUNCTION,publicSocket);
    curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(c,CURLOPT_MAXREDIRS,3L);
    curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(c,CURLOPT_TIMEOUT,10L);
    curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,5L);
    curl_easy_setopt(c,CURLOPT_ACCEPT_ENCODING,"");
    curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,Download::write);
    curl_easy_setopt(c,CURLOPT_WRITEDATA,&result);
    curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
    curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,Download::progress);
    curl_easy_setopt(c,CURLOPT_XFERINFODATA,&cancelled);
    auto rc=curl_easy_perform(c);
    long code=0;
    curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
    if (rc!=CURLE_OK || code!=200)
        throw runtime_error("Could not load the page. Check the link and connection.");
    char *type=nullptr,*effective=nullptr;
    curl_easy_getinfo(c,CURLINFO_CONTENT_TYPE,&type);
    curl_easy_getinfo(c,CURLINFO_EFFECTIVE_URL,&effective);
    result.type=type?type:"";
    result.url=effective?effective:url;
    return result;
}

string escape(const string& s) {
    unique_ptr<char,decltype(&curl_free)> encoded(curl_easy_escape(nullptr,s.c_str(),s.size()),curl_free);
    if (!encoded) throw runtime_error("Could not encode the URL.");
    return encoded.get();
}

string shorten(string s, size_t limit) {
    if (s.size()<=limit) return s;
    while (limit && (s[limit]&0xc0)==0x80) --limit;
    return s.substr(0,limit);
}

string text(xmlChar* raw) {
    if (!raw) return {};
    string out;
    for (auto p=raw;*p;++p) {
        if (*p>32) out+=char(*p);
        else if (!out.empty() && out.back()!=' ') out+=' ';
    }
    xmlFree(raw);
    if (!out.empty() && out.back()==' ') out.pop_back();
    return out;
}

// HTML разбирается как документ: скрипты не запускаются, ресурсы не загружаются.
class Page {
    unique_ptr<xmlDoc,decltype(&xmlFreeDoc)> doc{nullptr,xmlFreeDoc};
public:
    explicit Page(const string& html) {
        doc.reset(htmlReadMemory(html.data(),html.size(),nullptr,"UTF-8",
                  HTML_PARSE_NONET|HTML_PARSE_NOERROR|HTML_PARSE_NOWARNING|HTML_PARSE_RECOVER));
        if (!doc) throw runtime_error("Could not read HTML.");
    }
    vector<xmlNode*> select(const char* path, xmlNode* root=nullptr) const {
        unique_ptr<xmlXPathContext,decltype(&xmlXPathFreeContext)> ctx(
            xmlXPathNewContext(doc.get()),xmlXPathFreeContext);
        if (!ctx) throw runtime_error("Could not parse this page.");
        ctx->node=root?root:xmlDocGetRootElement(doc.get());
        unique_ptr<xmlXPathObject,decltype(&xmlXPathFreeObject)> nodes(
            xmlXPathEvalExpression(BAD_CAST path,ctx.get()),xmlXPathFreeObject);
        if (!nodes || !nodes->nodesetval || !nodes->nodesetval->nodeNr) return {};
        auto set=nodes->nodesetval;
        return {set->nodeTab,set->nodeTab+set->nodeNr};
    }
};

// В длинной документации выбираем фрагмент вокруг упомянутого в вопросе
// имени функции или термина, а не только первые абзацы.
string excerpt(const string& body, const string& question) {
    if (body.size()<1800) return body;
    istringstream words(question);
    string word;
    size_t focus=0, longest=0;
    while (words>>word) {
        while (!word.empty() && string(".,!?():`").find(word.back())!=string::npos) word.pop_back();
        if (word.size()<4 || word.size()<=longest || word.size()>100) continue;
        auto pos=body.find(word);
        if (pos!=string::npos) { focus=pos; longest=word.size(); }
    }
    if (focus<1200) return shorten(body,6000);
    size_t start=focus-250;
    while ((body[start]&0xc0)==0x80) --start;
    return shorten(body,250)+"\n…\n"+shorten(body.substr(start),5500);
}

Source readLink(const string& url,const string& question,const Cancelled& cancelled) {
    auto page=get(url,cancelled);
    Source source{shorten(page.url,140),page.url,"","Page"};
    if (page.type.find("text/plain")==0 || page.type.find("text/markdown")==0 ||
        page.type.find("application/json")==0) {
        source.text=page.data;
    } else if (page.type.find("text/html")==0 || page.type.find("application/xhtml")==0) {
        Page html(page.data);
        auto titles=html.select("//title");
        if (!titles.empty()) source.title=shorten(text(xmlNodeGetContent(titles.front())),240);
        auto nodes=html.select("//main | //article | //*[@role='main']");
        for (auto node:html.select("(.//h1|.//h2|.//h3|.//p|.//li|.//pre|.//tr|.//dt|.//dd)"
                 "[not(ancestor::nav or ancestor::footer or ancestor::aside or ancestor::li)]",
                 nodes.empty()?nullptr:nodes.front())) {
            string value=text(xmlNodeGetContent(node));
            if (!value.empty()) source.text+=shorten(value,1600)+"\n";
            if (source.text.size()>=250000) break;
        }
    }
    if (source.text.empty()) throw runtime_error("No readable text. Try a public HTML, Markdown, JSON or TXT page.");
    source.text=excerpt(source.text,question);
    return source;
}

vector<Source> webSearch(const string& query,const Cancelled& cancelled) {
    auto response=get("https://html.duckduckgo.com/html/?q="+escape(query),cancelled);
    Page html(response.data);
    vector<Source> results;
    for (auto node:html.select("//a[@class='result__a']")) {
        string link=text(xmlGetProp(node,BAD_CAST "href"));
        auto start=link.find("uddg=");
        if (start!=string::npos) {
            start+=5;
            string param=link.substr(start,link.find('&',start)-start);
            unique_ptr<char,decltype(&curl_free)> decoded(curl_easy_unescape(nullptr,param.c_str(),param.size(),nullptr),curl_free);
            if (!decoded) continue;
            link=decoded.get();
        }
        if (link.rfind("https://",0)!=0) continue;
        auto parts=html.select("ancestor::div[contains(@class,'result__body')][1]//a[contains(@class,'result__snippet')]",node);
        if (parts.empty()) continue;
        string snippet=text(xmlNodeGetContent(parts[0]));
        if (snippet.empty()) continue;
        results.push_back({shorten(text(xmlNodeGetContent(node)),200),link,shorten(snippet,1100),"Search snippet"});
        if (results.size()==4) break;
    }
    return results;
}

vector<Source> news(const string& query,const Cancelled& cancelled) {
    auto rss=get("https://news.google.com/rss/search?"+newsEdition(query)+"&q="+
                 escape(newsTopic(query)+" when:7d"),cancelled);
    unique_ptr<xmlDoc,decltype(&xmlFreeDoc)> doc(xmlReadMemory(rss.data.data(),rss.data.size(),
        nullptr,nullptr,XML_PARSE_NONET|XML_PARSE_NOERROR|XML_PARSE_NOWARNING),xmlFreeDoc);
    if (!doc) return {};
    vector<pair<time_t,Source>> entries;
    auto root=xmlDocGetRootElement(doc.get());
    if (!root) return {};
    for (auto channel=root->children;channel;channel=channel->next) {
        if (!xmlStrEqual(channel->name,BAD_CAST "channel")) continue;
        for (auto item=channel->children;item;item=item->next) {
            if (!xmlStrEqual(item->name,BAD_CAST "item")) continue;
            string title,url,date;
            for (auto node=item->children;node;node=node->next) {
                if (xmlStrEqual(node->name,BAD_CAST "title")) title=text(xmlNodeGetContent(node));
                if (xmlStrEqual(node->name,BAD_CAST "link")) url=text(xmlNodeGetContent(node));
                if (xmlStrEqual(node->name,BAD_CAST "pubDate")) date=text(xmlNodeGetContent(node));
            }
            auto stamp=curl_getdate(date.c_str(),nullptr);
            if (title.empty() || url.rfind("https://",0)!=0 || stamp<0) continue;
            entries.push_back({stamp,{shorten(title,350),url,date,"News headline"}});
        }
    }
    // Лента упорядочена по релевантности. Самые новые из всех заголовков часто
    // лишь упоминают тему, поэтому сначала отбираем подходящие.
    if (entries.size()>3) entries.resize(3);
    sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){return a.first>b.first;});
    vector<Source> results;
    for (auto& item:entries) results.push_back(std::move(item.second));
    return results;
}

// Имя сравниваем целыми словами, без исправления «похожих» букв.
// Например, «Коната» не совпадает с «Каната», а «Месси, Лионель»
// совпадает с «Лионель Месси» независимо от порядка слов.
vector<string> nameWords(string s) {
    for (auto& c:s) if (string_view(" \t,.:;!?()[]\"-_/|").find(c)!=string_view::npos) c=' ';
    istringstream input(folded(s));
    vector<string> words;
    for (string word;input>>word;) words.push_back(word);
    return words;
}

bool matchesName(const vector<string>& name,const Source& s) {
    const auto title=nameWords(s.title);
    return !name.empty() && all_of(name.begin(),name.end(),[&](const auto& word){
        return find(title.begin(),title.end(),word)!=title.end();
    });
}

bool loadPicture(Source& source,const Cancelled& cancelled) {
    if (source.thumbnailUrl.empty() || cancelled()) return false;
    try {
        auto image=get(source.thumbnailUrl,cancelled,220000);
        if (image.type!="image/jpeg" && image.type!="image/png" && image.type!="image/webp")
            return false;
        source.mime=image.type;
        source.picture=std::move(image.data);
        return !source.picture.empty();
    } catch (const exception&) { return false; }
}

// У запроса картинки есть собственный результат: языковой модели не нужно
// угадывать, что изображено на найденном портрете.
SearchResult animePictures(string name,const Cancelled& cancelled) {
    const string site="https://shikimori.io";
    if (name.empty()) return {{},"Which anime character do you mean?"};
    auto words=nameWords(name);
    if (words.size()==1 && name.size()>4 && name.compare(name.size()-2,2,"ы")==0) {
        name.replace(name.size()-2,2,"а");
        words=nameWords(name);
    }
    vector<Source> portraits;
    try {
        auto matches=json::parse(get(site+"/api/characters/search?search="+escape(name),cancelled).data);
        if (!matches.is_array()) throw runtime_error("Ошибка каталога");
        // Сначала показываем полные имена: одноимённых героев проще различить.
        stable_sort(matches.begin(),matches.end(),[](const json& l,const json& r){
            return (l.at("name").get<string>().find(' ')!=string::npos) >
                   (r.at("name").get<string>().find(' ')!=string::npos);
        });
        int checked=0;
        for (const auto& item:matches) {
            if (cancelled() || portraits.size()==3 || checked>=3) break;
            Source s;
            s.title=item.at("name").get<string>();
            if (item["russian"].is_string()) s.title=item["russian"].get<string>()+" / "+s.title;
            if (words.empty() || !matchesName(words,s)) continue;
            ++checked;
            auto info=json::parse(get(site+"/api/characters/"+to_string(item.at("id").get<int>()),cancelled).data);
            if (info.at("animes").empty()) continue;
            const auto& show=info.at("animes").at(0);
            if (show["russian"].is_string()) s.title+=" — «"+show["russian"].get<string>()+"»";
            s.kind="Shikimori";
            s.url=s.credit=site+info.at("url").get<string>();
            s.thumbnailUrl=site+info.at("image").at("original").get<string>();
            if (loadPicture(s,cancelled)) portraits.push_back(std::move(s));
        }
    } catch (const exception&) {
        if (portraits.empty()) return {{},"The character catalog is unavailable. Try again later."};
    }
    if (portraits.empty()) return {{},"No portrait found. Try the full character name."};
    return {portraits,portraits.size()==1?"Is this the character you meant?":
            "Several characters share that name. Which one did you mean?"};
}

bool biography(const json& page,const string& intro) {
    if (page.contains("categories")) {
        for (const auto& category:page.at("categories")) {
            auto title=category.value("title","");
            for (auto marker:{"Персоналии по алфавиту","Родившиеся","Вымышленные",
                              "Персонажи "," births","Fictional ","Living people"})
                if (title.find(marker)!=string::npos) return true;
        }
    }
    const auto lead=folded(intro.substr(0,600));
    for (auto marker:{"персонаж","героиня","видеоблогер","виртуальный ютубер","fictional character"})
        if (lead.find(marker)!=string::npos) return true;
    return false;
}

// exact: query содержит точные названия статей через «|», а не слова для поиска.
vector<Source> wiki(const string& query,const Cancelled& cancelled,bool person,bool exact=false) {
    string lang=query.find_first_of("\xd0\xd1")!=string::npos?"ru":"en";
    const string api="https://"+lang+".wikipedia.org/w/api.php?action=query"+
        (exact?"&redirects=1":"&generator=search&gsrlimit=5")+"&prop=extracts%7Cpageimages%7Cinfo"+(person?"%7Ccategories&cllimit=500":"")+
        "&inprop=url&exintro=1&explaintext=1&exlimit=5"
        "&piprop=thumbnail%7Cname&pithumbsize=500&format=json&formatversion=2&"+(exact?"titles=":"gsrsearch=");
    auto pages=json::parse(get(api+escape(query),cancelled).data).at("query").at("pages");
    if (!exact) sort(pages.begin(),pages.end(),
        [](const json& l,const json& r){return l.at("index")<r.at("index");});
    vector<Source> sources;
    for (const auto& page:pages) {
        auto intro=page.value("extract","");
        if (intro.empty()) continue;
        Source source{page.at("title"),page.at("fullurl"),shorten(intro,1800),"Wikipedia"};
        source.biography=person && biography(page,intro);
        if (page.contains("thumbnail") && page.contains("pageimage")) {
            source.thumbnailUrl=page.at("thumbnail").at("source");
            source.credit="https://"+lang+".wikipedia.org/wiki/File:"+escape(page.at("pageimage").get<string>());
        }
        sources.push_back(std::move(source));
    }
    return sources;
}
} // namespace

SearchResult search(const string& question,const Cancelled& cancelled) {
    const auto request=folded(question);
    if (!needsSearch(request)) return {};
    const bool pictures=wantsPictures(request);
    auto start=question.find("https://");
    if (start!=string::npos) {
        string url=question.substr(start,question.find_first_of(" \n\r\t<>\"",start)-start);
        while (!url.empty() && string(".,;!").find(url.back())!=string::npos) url.pop_back();
        return {{readLink(url,question.substr(0,start)+" "+question.substr(start+url.size()),cancelled)},{}};
    }
    if (question.find("://")!=string::npos) throw runtime_error("Please use an https:// link.");
    if (question.size()>600 || question.find('\n')!=string::npos)
        throw runtime_error("Use a short, single-line query or an HTTPS link.");
    auto anime=request.find(" из аниме");
    if (anime==string::npos) anime=request.find(" from anime");
    if (pictures && anime!=string::npos) {
        for (const string keyword:{"photo of ","picture of ","portrait of ","фото ","картинку ","изображение ","портрет "}) {
            auto pos=request.find(keyword);
            if (pos!=string::npos && pos+keyword.size()<anime)
                return animePictures(request.substr(pos+keyword.size(),anime-pos-keyword.size()),cancelled);
        }
    }
    string query=withoutInstruction(question);
    if (pictures) query=pictureSubject(query);
    for (const string prefix:{"Расскажи про ","расскажи про ","Расскажи о ","расскажи о ",
             "Что такое ","что такое ","Покажи фото ","покажи фото ","Найди ","найди "})
        if (query.rfind(prefix,0)==0) { query.erase(0,prefix.size()); break; }
    while (!query.empty() && string(" ?.!").find(query.back())!=string::npos) query.pop_back();
    if (query.empty()) throw runtime_error("Enter a search topic.");
    if (query.find("новост")!=string::npos || query.find("Новост")!=string::npos ||
        query.find("news")!=string::npos) {
        try {
            auto headlines=news(query,cancelled);
            if (!headlines.empty()) return {std::move(headlines),{}};
        } catch (const exception&) {} // Если RSS недоступен, используем обычный поиск.
    }
    string subject=query;
    bool person=false, hasContext=false;
    for (const string prefix:{"кто такая ","кто такой ","who is "}) {
        if (folded(query).rfind(prefix,0)!=0) continue;
        subject=query.substr(prefix.size());
        for (const string suffix:{" и чем "," и что "," и почему ",", "," из "," from "}) {
            auto pos=folded(subject).find(suffix);
            if (pos!=string::npos) {
                if (suffix==" из " || suffix==" from ") hasContext=true;
                subject.resize(pos);
            }
        }
        person=true;
        break;
    }
    auto web=async(launch::async,[&]{return webSearch(query,cancelled);});
    vector<Source> pages,results;
    try { pages=wiki(subject,cancelled,person); } catch (const exception&) {}
    // «Фото кота»: поиск находит город Кота, а снимок есть в статье «Кот».
    if (pictures && !person && (pages.empty() || pages.front().thumbnailUrl.empty())) {
        try {
            const auto titles=nominatives(folded(subject));
            if (!titles.empty())
                for (auto& page:wiki(titles,cancelled,false,true))
                    if (!page.thumbnailUrl.empty()) { pages.insert(pages.begin(),std::move(page)); break; }
        } catch (const exception&) {}
    }
    bool webFailed=false;
    try { results=web.get(); } catch (const exception&) { webFailed=true; }
    const auto name=nameWords(subject);
    if (person && !pages.empty()) {
        // Запрос о профессии («кто такой программист») не требует биографии.
        if (nameWords(pages.front().title)==name && !pages.front().biography) {
            auto lead=folded(pages.front().text.substr(0,480));
            for (auto marker:{"специалист","професси","человек, который","человек, занимающийся"})
                if (lead.find(marker)!=string::npos) person=false;
        }
    }
    if (person && (!results.empty() || !pages.empty())) {
        pages.erase(remove_if(pages.begin(),pages.end(),[&](const Source& s){
            if (!s.biography || !matchesName(name,s)) return true;
            // Одно имя в составе чужого полного имени ещё не определяет человека.
            if (name.size()!=1) return false;
            return nameWords(s.title.substr(0,s.title.find(',')))!=name;
        }),pages.end());
        results.erase(remove_if(results.begin(),results.end(),[&](const Source& s){
            return !matchesName(name,s);
        }),results.end());
        if ((name.size()==1 && pages.size()!=1 && !hasContext) ||
            (pages.empty() && results.empty()))
            return {{},"Who do you mean? Please share a surname, username, title or link."};
        if (name.size()==1 && !pages.empty()) results.clear();
    }
    if (!pages.empty()) {
        results.erase(remove_if(results.begin(),results.end(),[](const Source& s){
            return s.url.find(".wikipedia.org/")!=string::npos;
        }),results.end());
        results.insert(results.begin(),std::move(pages.front()));
        if (!person && results.size()==1) {
            // Запасные статьи не должны добавлять фотографии других объектов.
            for (size_t i=1;i<pages.size() && results.size()<3;i++) {
                pages[i].thumbnailUrl.clear();
                results.push_back(std::move(pages[i]));
            }
        }
    }
    if (results.empty()) return {{},{},webFailed?"unavailable":"empty"};
    if (results.size()>3) results.resize(3);
    if (pictures) for (auto& s:results) loadPicture(s,cancelled);
    return {std::move(results),{}};
}
}
