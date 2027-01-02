#pragma once
#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>
#include <csignal>
#include <mutex>
#include <thread>
#include <future>

// Один экземпляр модели обслуживает все вкладки, по одному запросу за раз.
int serve(Chat& chat, History& personal) {
    using json = nlohmann::json;
    using namespace httplib;
    signal(SIGPIPE, SIG_IGN);
    Server local, shared;
    mutex busy;
    // Serveo limits request duration. Keep a bounded guest response buffer
    // and let the browser collect new bytes in short requests.
    using Clock = chrono::steady_clock;
    struct Job {
        string owner, bytes;
        Clock::time_point expires;
        bool done=false, cancelled=false;
    };
    mutex jobs;
    shared_ptr<Job> active;
    future<void> worker;
    const string host = "127.0.0.1:8765";
    const string invite = getenv("MINICHAT_INVITE") ?: "";
    const string domain = getenv("MINICHAT_DOMAIN") ?: "";
    auto database = [&](const Request& req) -> shared_ptr<History> {
        if (req.local_port == 8765) return {&personal, [](History*){}};
        string path = PROJECT_DIR "/build-share/guest-" + req.get_header_value("X-Visitor") + ".sqlite3";
        return make_shared<History>(path.c_str());
    };
    auto configure = [&](Server& server, bool guest) {
    server.set_payload_max_length(512 * 1024);
    // По умолчанию httplib включает SO_REUSEPORT: второй MiniChat молча занял бы
    // тот же порт, и браузер показывал бы чужую базу.
    server.set_socket_options([](socket_t sock) {
        int yes = 1;
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    });
    server.set_pre_routing_handler([&,guest](const Request& req, Response& res) {
        res.set_header("Cache-Control", "no-store");
        res.set_header("Referrer-Policy", "no-referrer");
        res.set_header("X-Accel-Buffering", "no");
        const string visitor = req.get_header_value("X-Visitor");
        if (guest && (req.method != "GET" || req.path.rfind("/api/",0)==0) &&
            (req.get_header_value("X-Invite") != invite || visitor.size()!=32 ||
             visitor.find_first_not_of("0123456789abcdef")!=string::npos)) {
            res.status=403;
            return Server::HandlerResponse::Handled;
        }
        res.set_header("Content-Security-Policy",
            "default-src 'self'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
        if (req.get_header_value("Host") != (guest ? domain : host) ||
            (req.has_header("Origin") && req.get_header_value("Origin") != (guest ? "https://" + domain : "http://" + host)) ||
            (req.method != "GET" && req.get_header_value("X-MiniChat") != "1")) {
            res.status = 403;
            return Server::HandlerResponse::Handled;
        }
        return Server::HandlerResponse::Unhandled;
    });
    server.set_mount_point("/", PROJECT_DIR "/web");
    server.Get("/api/chats", [&](const Request& req, Response& res) {
        lock_guard<mutex> lock(busy);
        res.set_content(json(database(req)->chats()).dump(), "application/json");
    });
    server.Get("/api/chat", [&](const Request& req, Response& res) {
        lock_guard<mutex> lock(busy);
        auto turns = database(req)->recent(req.get_param_value("id"), -1);
        json rows = json::array();
        for (auto it = turns.rbegin(); it != turns.rend(); ++it)
            rows.push_back({it->question, it->answer, json::parse(it->sources)});
        res.set_content(rows.dump(-1,' ',false,json::error_handler_t::replace), "application/json");
    });
    server.Delete("/api/chat", [&](const Request& req, Response& res) {
        lock_guard<mutex> lock(busy);
        database(req)->clear(req.get_param_value("id"));
        chat.reset();
        res.status = 204;
    });
    if (guest) server.Get("/api/progress", [&](const Request& req, Response& res) {
        lock_guard<mutex> guard(jobs);
        if (!active || active->owner!=req.get_header_value("X-Visitor")+req.get_header_value("X-Job")) {
            res.status=404;
            return;
        }
        auto& job=*active;
        job.expires=Clock::now()+chrono::seconds(30);
        if (req.has_param("stop")) job.cancelled=true;
        auto offset=req.get_param_value("offset");
        if (offset.empty() || offset.size()>9 || offset.find_first_not_of("0123456789")!=string::npos) {
            res.status=400;
            return;
        }
        res.set_header("X-Done",job.done?"1":"0");
        res.set_content(job.bytes.substr(min(size_t(stoul(offset)),job.bytes.size())),"application/octet-stream");
    });
    server.Post("/api/chat", [&,guest](const Request& req, Response& res) {
        auto body = json::parse(req.body, nullptr, false);
        if (!body.is_object() || !body["id"].is_string() || !body["question"].is_string()
            || !body["temp"].is_number()) { res.status = 400; return; }
        string id = body["id"], question = body["question"];
        float temp = body["temp"];
        bool memory = !body.contains("memory") || body["memory"] == true;
        bool online = body.contains("online") && body["online"] == true;
        if (id.empty() || id.size() > 64 || question.empty() || question.find('\0') != string::npos
            || temp < 0 || temp > 2) { res.status = 400; return; }
        auto generate=[&,id,question,temp,memory,online,db=database(req)](DataSink& sink, const function<bool()>& closed) {
                History& history=*db;
                unique_lock<mutex> lock(busy, try_to_lock);
                try {
                    if (!lock) throw runtime_error("The model is busy. Please try again shortly.");
                    internet::SearchResult research;
                    json links=json::array();
                    if (online) {
                        research=internet::search(question,closed);
                        for (const auto& source:research.sources) {
                            json link={{"title",source.title},{"url",source.url},{"kind",source.kind}};
                            if (source.kind=="News headline") link["date"]=source.text;
                            if (!source.picture.empty()) {
                                link["image"]="data:"+source.mime+";base64,"+
                                    httplib::detail::base64_encode(source.picture);
                                link["credit"]=source.credit;
                            }
                            links.push_back(std::move(link));
                        }
                        // Запись без ссылки сообщает интерфейсу, что поиск не сработал.
                        if (!research.notice.empty()) links.push_back({{"notice",research.notice}});
                        // В онлайн-режиме первая строка потока содержит ссылки и миниатюры.
                        string header=links.dump()+"\n";
                        if (!sink.write(header.data(),header.size())) return false;
                        if (!research.directReply.empty()) {
                            const auto& reply=research.directReply;
                            if (!sink.write(reply.data(),reply.size())) return false;
                            history.save({question,reply,links.dump()},id);
                            sink.done();
                            return true;
                        }
                    }
                    auto quotes = memory ? history.recall(id, question) : vector<string>{};
                    auto answer = chat.reply(history.recent(id), question, temp, quotes, [&](const string& text) {
                        if (closed() || (!text.empty() && !sink.write(text.data(), text.size())))
                            throw runtime_error("Response stopped.");
                    },research);
                    if (answer.empty()) throw runtime_error("The model returned an empty response.");
                    history.save({question, answer,links.dump()}, id);
                } catch (const exception& e) {
                    if (lock) chat.reset();
                    if (closed()) return false;
                    // Нулевой байт отделяет ошибку от уже отправленного текста.
                    string error = string(1, '\0') + e.what();
                    sink.write(error.data(), error.size());
                }
                sink.done();
                return true;
            };
        if (!guest) {
            res.set_chunked_content_provider("text/plain; charset=utf-8",
                [generate,closed=req.is_connection_closed](size_t, DataSink& sink){return generate(sink,closed);});
            return;
        }
        auto key=req.get_header_value("X-Job");
        if (key.size()!=36) { res.status=400; return; }
        lock_guard<mutex> guard(jobs);
        if (active && !active->done) { res.status=409; return; }
        auto job=make_shared<Job>();
        job->owner=req.get_header_value("X-Visitor")+key;
        job->expires=Clock::now()+chrono::seconds(30);
        active=job;
        worker=async(launch::async,[&,generate,job]{
            DataSink sink;
            sink.write=[&](const char* data,size_t n){
                lock_guard<mutex> guard(jobs);
                job->bytes.append(data,n);
                return true;
            };
            sink.done=[]{};
            generate(sink,[&]{
                lock_guard<mutex> guard(jobs);
                return job->cancelled || Clock::now()>job->expires;
            });
            lock_guard<mutex> guard(jobs);
            job->done=true;
        });
        res.status=202;
    });
    };
    configure(local,false);
    if (!local.bind_to_port("127.0.0.1", 8765))
        throw runtime_error("Порт 8765 занят. Проверь, не открыт ли MiniChat.");
    thread guests;
    if (invite.size()>=32 && !domain.empty()) {
        filesystem::create_directories(PROJECT_DIR "/build-share");
        configure(shared,true);
        if (!shared.bind_to_port("127.0.0.1",8766)) throw runtime_error("Guest port in use");
        guests=thread([&]{ shared.listen_after_bind(); });
    }
    cout << "MiniChat: http://" << host << endl;
    if (!getenv("MINICHAT_NO_OPEN")) system("open http://127.0.0.1:8765/");
    bool ok=local.listen_after_bind();
    if (guests.joinable()) { shared.stop(); guests.join(); }
    return ok ? 0 : 1;
}
