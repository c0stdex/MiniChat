#!/usr/bin/env python3
"""Measure MiniChat speed and memory with the real model.

Usage: python3 tests/benchmark.py path/to/MiniChat [runs]

Starts MiniChat with an in-memory database, so saved chats are not touched.
Stop any running MiniChat first: the port is fixed. Web search and cross-chat
memory are off, temperature is 0, and the prompt cache is cleared before every
request. Generated text arrives one token per HTTP chunk, which gives the
token count; the speed excludes the time to the first token.
"""
import json, os, socket, statistics, subprocess, sys, time

ADDRESS = ("127.0.0.1", 8765)
PASSAGE = ("The lighthouse keeper wrote down the wind, the tide and every passing ship. "
           "In winter the supply boat came once a month, and the lamp needed oil each night. ") * 25
PROMPTS = [
    ("Short question, English", "Explain in three sentences why the sky is blue."),
    ("Short question, Russian", "Объясни в трёх предложениях, почему небо голубое."),
    ("Pasted text, %d characters" % len(PASSAGE), PASSAGE + "\nWho wrote things down? One sentence."),
]


def request(method, path, body=b""):
    connection = socket.create_connection(ADDRESS)
    connection.sendall((f"{method} {path} HTTP/1.1\r\nHost: 127.0.0.1:8765\r\nX-MiniChat: 1\r\n"
                        f"Connection: close\r\nContent-Length: {len(body)}\r\n\r\n").encode() + body)
    reply = connection.makefile("rb")
    status = int(reply.readline().split()[1])
    while reply.readline().strip():
        pass
    return status, reply


def ask(question, chat):
    request("DELETE", "/api/chat?id=none")  # Also clears the model's prompt cache.
    body = json.dumps({"id": chat, "question": question, "temp": 0,
                       "memory": False, "online": False}).encode()
    start = time.monotonic()
    status, reply = request("POST", "/api/chat", body)
    if status != 200:
        sys.exit(f"Request failed: HTTP {status}")
    times = []
    while size := int(reply.readline() or b"0", 16):
        if reply.read(size).startswith(b"\0"):
            sys.exit("MiniChat reported an error.")
        reply.readline()
        times.append(time.monotonic() - start)
    if len(times) < 2:
        sys.exit("The answer is too short to measure.")
    return times[0], len(times), (len(times) - 1) / (times[-1] - times[0]), times[-1]


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    runs = int(sys.argv[2]) if len(sys.argv) > 2 else 3
    with socket.socket() as probe:
        if probe.connect_ex(ADDRESS) == 0:
            sys.exit("Port 8765 is in use. Stop MiniChat first.")
    start = time.monotonic()
    server = subprocess.Popen([sys.argv[1], ":memory:"], stdout=subprocess.DEVNULL,
                              env={**os.environ, "MINICHAT_NO_OPEN": "1"})
    try:
        while True:
            if server.poll() is not None:
                sys.exit("MiniChat did not start.")
            with socket.socket() as probe:
                if probe.connect_ex(ADDRESS) == 0:
                    break
            time.sleep(0.05)
        print(f"Startup: {time.monotonic() - start:.1f} s")
        for name, question in PROMPTS:
            results = [ask(question, f"bench-{name}-{i}") for i in range(runs)]
            first, tokens, speed, total = (statistics.median(x) for x in zip(*results))
            speeds = [r[2] for r in results]
            print(f"{name}: first token {first:.1f} s, {speed:.1f} tokens/s "
                  f"({min(speeds):.1f}-{max(speeds):.1f}), {tokens:.0f} tokens, total {total:.1f} s", flush=True)
        rss = int(subprocess.check_output(["ps", "-o", "rss=", "-p", str(server.pid)]))
        print(f"Resident memory: {rss / 1024 / 1024:.1f} GiB (includes the model file)")
    finally:
        server.terminate()
        server.wait()


if __name__ == "__main__":
    main()
