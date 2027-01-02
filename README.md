# MiniChat

**English** · [Русский](README.ru.md)

A local chat application written in C++17 for macOS. MiniChat runs
[Qwen3 4B](https://huggingface.co/Qwen/Qwen3-4B-GGUF) on the CPU through
[llama.cpp](https://github.com/ggml-org/llama.cpp), with a browser interface
and conversation history stored on your Mac.

![MiniChat answering a C++ question](docs/screenshot.jpg)

The current development target is Intel Macs. This is an early-stage project;
the next milestones are in the [roadmap](ROADMAP.md).

## What it does

- Streams replies in a local web interface, with a stop-generation button.
- Keeps separate conversations in SQLite, with title search and deletion.
- Retrieves relevant excerpts from earlier conversations, with a memory toggle.
- Optionally searches the web and reads public HTTPS pages, with source links.
- Accepts pasted text and text-file attachments.
- Draws local diagrams and includes a small game to play while waiting.
- Provides a terminal chat mode.

The application uses a pretrained Qwen model. The separate
[MiniGPT](MiniGPT/README.md) project implements a small educational Transformer
and CPU training in C++17 without third-party libraries.

## Requirements

- macOS 13.3 or later. The documented development machine is an Intel Mac
  running macOS Ventura 13.7.8 with 16 GB RAM.
- Apple Command Line Tools (`xcode-select --install`).
- CMake 3.16 or later.
- About 2.5 GB for the quantized model, plus space for source and build files.
- Internet access for the initial model and dependency downloads.

SQLite, libcurl and libxml2 are linked through the macOS development environment.
GPU acceleration is currently disabled. Apple Silicon and other operating
systems have not been validated for the main application.

## Quick start

From the project root:

```bash
bash download-model.sh
bash start.sh
```

The download script retrieves Qwen3 4B Q4_K_M at a pinned revision and checks
its SHA-256 checksum. CMake fetches the pinned llama.cpp b6000 source archive
and checks its checksum, unless `vendor/llama.cpp-b6000` is already available.

After the model loads, open [127.0.0.1:8765](http://127.0.0.1:8765/).
Keep the terminal running; press Ctrl+C to stop the server.

**Web access is enabled by default in the browser.** Turn off **Web** beside
the message field to use the chat offline after setup.

### Setup problems

- **CMake takes very long to install.** Homebrew no longer provides prebuilt
  packages for macOS 13 and compiles them from source. The installer from
  [cmake.org](https://cmake.org/download/) avoids that. Open CMake.app, then
  choose **Tools → How to Install For Command Line Use** and follow it.
- **`Сначала выполни bash download-model.sh`**: the model is missing. Run
  `bash download-model.sh`; an interrupted download resumes.
- **`Порт 8765 занят`**: MiniChat is already running. Use the open
  [chat page](http://127.0.0.1:8765/) or stop the other copy with Ctrl+C.

### Using the chat

- Enter sends a message; Shift+Enter inserts a line break.
- The attachment button inserts a text file into the message field.
- **History** opens previous conversations; **New chat** starts another one.
- The square button stops generation.
- The interface is in English. Replies use the language of your question;
  ask explicitly for another language when needed.
- The memory setting controls retrieval from other saved conversations.
  Retrieval is keyword-based and may miss facts expressed differently.

With Web enabled, MiniChat can use search excerpts, recent news, or the first
public HTTPS URL in a message. It does not execute page JavaScript. Sources
and supported image thumbnails are saved with the answer. If a needed search
fails or finds nothing, a notice appears above the answer, and the model is told
not to present remembered facts as current.

### CLion

Open the root `CMakeLists.txt`, select a **Release** profile and run the
**MiniChat** target. Run `bash download-model.sh` first if the model is missing.
The web interface is available while the program is running.

### Terminal mode

```bash
bash start.sh --cli
```

Commands include `/history`, `/reset`, `/temp 0.3` and `/exit`.
For multiline input, use `/paste`, enter the text, then `/end` on its own line;
`/cancel` discards the pending message. A custom database path can follow
`--cli`; use `:memory:` for a session without a database file.

### Temporary guest access

Build the Release target in CLion, stop the running app, then run:

```bash
bash share.sh
```

The script uses Serveo to expose a separate guest port and prints a guest link.
Anonymous Serveo sessions expire after 10 minutes. Anyone with the full link
can use it while the session is active. Guest histories are separated by
browser profile and stored on the host Mac in `build-share/guest-*.sqlite3`.
The Mac owner can access those files. Generation is serialized.

## Measured performance

Measured on January 2, 2027 with Qwen3 4B Q4_K_M on an Intel Core i7-7820HQ
(4 cores, 2.9 GHz), 16 GB RAM, macOS 13.7.8, on AC power. Other applications,
including a browser, were open.

| Request | First token | Speed | Full answer |
| --- | --- | --- | --- |
| Short question, English | 4 s | 5.8-5.9 tokens/s | 13 s |
| Short question, Russian | 4 s | 6.1-6.3 tokens/s | 15 s |
| 3,900-character pasted text | 30-31 s | 5.4-5.7 tokens/s | 33 s |

Startup took 3-13 s. Resident memory was 4.7 GiB, including the mapped model
file. The values are medians of three runs, and ranges cover two sessions. Single
requests on the same Mac have also reached about 8 tokens/s.

The prompts and method are in [tests/benchmark.py](tests/benchmark.py):
temperature 0, Web and memory off, prompt cache cleared before each request.
To repeat the measurement after building, stop MiniChat and run:

```bash
python3 tests/benchmark.py build-terminal/MiniChat
```

## Data and model behavior

The regular server listens on `127.0.0.1`. Conversation history is stored
unencrypted in `history.sqlite3`; it is not used to retrain the model.
With Web enabled, search services receive the search query and a requested
website receives the page request. Other conversations and retrieved memory
excerpts are not sent to those services.

The configured context window is 4,096 tokens, with up to 768 tokens for each
reply. Older turns may be omitted to fit the window. Model replies can be
incorrect. The larger Qwen weights, local conversations and build directories
are excluded from Git.

## Development

With CMake/CTest 3.20 or later, build the application and run the
automated tests:

```bash
cmake -S . -B build-check -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-check --parallel 4
ctest --test-dir build-check --output-on-failure
```

These checks do not require downloading the Qwen model. Configuring the build
may download llama.cpp. The tests cover decisions about web search and images,
chat history and cross-chat memory; they do not validate model answer quality
or the browser interface.

The GitHub Actions workflow is configured to build MiniChat and run these tests
on Intel macOS, and to build and smoke-test MiniGPT on Ubuntu.
See [CONTRIBUTING.md](CONTRIBUTING.md) for the workflow and
[ROADMAP.md](ROADMAP.md) for planned work.

### Project layout

| Path | Purpose |
| --- | --- |
| `main.cpp` | Model loading, prompts, generation and terminal mode |
| `web.h`, `web/` | Local HTTP server and browser interface |
| `history.h`, `memory.h` | SQLite history and cross-chat retrieval |
| `internet.cpp`, `search_policy.h` | Web sources and search routing |
| `tests/` | Search-policy, history and memory tests; speed benchmark |
| `MiniGPT/` | Independent educational Transformer |

## License

The original MiniChat and MiniGPT code is available under the
[MIT License](LICENSE).

Dependencies retain their own licenses: [llama.cpp is MIT-licensed](https://github.com/ggml-org/llama.cpp/blob/b6000/LICENSE),
and [Qwen3 4B uses Apache 2.0](models/LICENSE). SQLite, libcurl and libxml2
retain their respective upstream terms.
