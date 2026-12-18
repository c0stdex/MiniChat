#pragma once
#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>
#include <csignal>
#include <mutex>

// Один экземпляр модели обслуживает все вкладки, по одному запросу за раз.
int serve(Chat& chat, History& history) {
    using json = nlohmann::json;
    using namespace httplib;
    signal(SIGPIPE, SIG_IGN);
    Server server;
    mutex busy;
    const string host = "127.0.0.1:8765";
    server.set_payload_max_length(512 * 1024);
    server.set_pre_routing_handler([&](const Request& req, Response& res) {
        res.set_header("Cache-Control", "no-store");
        res.set_header("Content-Security-Policy",
            "default-src 'self'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
        if (req.get_header_value("Host") != host ||
            (req.has_header("Origin") && req.get_header_value("Origin") != "http://" + host) ||
            (req.method != "GET" && req.get_header_value("X-MiniChat") != "1")) {
            res.status = 403;
            return Server::HandlerResponse::Handled;
        }
        return Server::HandlerResponse::Unhandled;
    });
    server.set_mount_point("/", PROJECT_DIR "/web");
    server.Get("/api/chats", [&](const Request&, Response& res) {
        lock_guard<mutex> lock(busy);
        res.set_content(json(history.chats()).dump(), "application/json");
    });
    server.Get("/api/chat", [&](const Request& req, Response& res) {
        lock_guard<mutex> lock(busy);
        auto turns = history.recent(req.get_param_value("id"), -1);
        json rows = json::array();
        for (auto it = turns.rbegin(); it != turns.rend(); ++it)
            rows.push_back({it->question, it->answer});
        res.set_content(rows.dump(-1,' ',false,json::error_handler_t::replace), "application/json");
    });
    server.Delete("/api/chat", [&](const Request& req, Response& res) {
        lock_guard<mutex> lock(busy);
        history.clear(req.get_param_value("id"));
        chat.reset();
        res.status = 204;
    });
    server.Post("/api/chat", [&](const Request& req, Response& res) {
        auto body = json::parse(req.body, nullptr, false);
        if (!body.is_object() || !body["id"].is_string() || !body["question"].is_string()
            || !body["temp"].is_number()) { res.status = 400; return; }
        string id = body["id"], question = body["question"];
        float temp = body["temp"];
        if (id.empty() || id.size() > 64 || question.empty() || question.find('\0') != string::npos
            || temp < 0 || temp > 2) { res.status = 400; return; }
        res.set_chunked_content_provider("text/plain; charset=utf-8",
            [&,id,question,temp,closed=req.is_connection_closed](size_t, DataSink& sink) {
                unique_lock<mutex> lock(busy, try_to_lock);
                try {
                    if (!lock) throw runtime_error("Модель занята. Попробуй ещё раз.");
                    auto answer = chat.reply(history.recent(id), question, temp, [&](const string& text) {
                        if (closed() || (!text.empty() && !sink.write(text.data(), text.size())))
                            throw runtime_error("Ответ остановлен.");
                    });
                    if (answer.empty()) throw runtime_error("Модель вернула пустой ответ.");
                    history.save({question, answer}, id);
                } catch (const exception& e) {
                    if (lock) chat.reset();
                    if (closed()) return false;
                    // Нулевой байт отделяет ошибку от уже отправленного текста.
                    string error = string(1, '\0') + e.what();
                    sink.write(error.data(), error.size());
                }
                sink.done();
                return true;
            });
    });
    if (!server.bind_to_port("127.0.0.1", 8765))
        throw runtime_error("Порт 8765 занят. Проверь, не открыт ли MiniChat.");
    cout << "MiniChat: http://" << host << endl;
    if (!getenv("MINICHAT_NO_OPEN")) system("open http://127.0.0.1:8765/");
    return server.listen_after_bind() ? 0 : 1;
}
