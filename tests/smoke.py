#!/usr/bin/env python3
"""Check a complete MiniChat installation with the real model.

Usage: python3 tests/smoke.py bash start.sh
       python3 tests/smoke.py path/to/MiniChat

Starts MiniChat with a temporary database, so saved chats are not touched.
Checks replies in Russian and English, history after a restart and that a
second copy is refused. Stop any running MiniChat first: the port is fixed.
"""
import json, os, socket, subprocess, sys, tempfile, time, urllib.request

URL = "http://127.0.0.1:8765"
ENVIRONMENT = {**os.environ, "MINICHAT_NO_OPEN": "1"}
QUESTIONS = [
    ("ru", "Назови столицу Франции. Ответь одним предложением.", "Париж"),
    ("en", "What is the capital of Italy? Answer in one sentence.", "Rome"),
]


def listening():
    with socket.socket() as probe:
        return probe.connect_ex(("127.0.0.1", 8765)) == 0


def start(command, database):
    began = time.monotonic()
    server = subprocess.Popen([*command, database], env=ENVIRONMENT)
    while not listening():
        if server.poll() is not None:
            sys.exit("MiniChat did not start.")
        if time.monotonic() - began > 1200:  # start.sh also builds the project.
            server.kill()
            sys.exit("MiniChat took too long to start.")
        time.sleep(0.2)
    print(f"ok: started in {time.monotonic() - began:.0f} s", flush=True)
    return server


def stop(server):
    server.terminate()
    server.wait(30)


def ask(chat, question):
    body = json.dumps({"id": chat, "question": question, "temp": 0,
                       "memory": False, "online": False}).encode()
    request = urllib.request.Request(URL + "/api/chat", body, {"X-MiniChat": "1"})
    with urllib.request.urlopen(request, timeout=600) as reply:
        return reply.read().decode()


def check(condition, text):
    if not condition:
        raise AssertionError(text)
    print("ok:", text, flush=True)


def main():
    command = sys.argv[1:]
    if not command:
        sys.exit(__doc__)
    if listening():
        sys.exit("Port 8765 is in use. Stop MiniChat first.")
    with tempfile.TemporaryDirectory() as folder:
        database = os.path.join(folder, "smoke.sqlite3")
        server = start(command, database)
        try:
            answers = {}
            for chat, question, expected in QUESTIONS:
                answers[chat] = ask(chat, question)
                print(f"   {question}\n   {answers[chat]}")
                check("\0" not in answers[chat] and expected in answers[chat], f"{chat} reply mentions {expected}")
            second = subprocess.run([*command, ":memory:"], env=ENVIRONMENT, timeout=600)
            check(second.returncode != 0, "a second copy is refused")
            stop(server)
            server = start(command, database)
            for chat, question, _ in QUESTIONS:
                with urllib.request.urlopen(f"{URL}/api/chat?id={chat}", timeout=30) as reply:
                    saved = json.load(reply)
                check([turn[:2] for turn in saved] == [[question, answers[chat]]], f"{chat} chat survived a restart")
        finally:
            if server.poll() is None:
                stop(server)
    print("All checks passed.")


if __name__ == "__main__":
    main()
