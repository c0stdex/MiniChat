# Contributing

Useful contributions include reproducible bug reports, setup improvements,
clearer documentation and focused code changes. See [ROADMAP.md](ROADMAP.md)
for the current priorities.

## Report a problem

Include:

- macOS version, CPU architecture and RAM.
- Commit or release version and build type (Debug/Release).
- The command or sequence of UI actions needed to reproduce it.
- Expected and actual behavior, plus the relevant error output.
- For generation or retrieval issues, a minimal example prompt and whether
  Web and cross-chat memory were enabled.

Use a small example conversation that can be shared publicly.

## Build and test MiniChat

Use the macOS prerequisites in [README.md](README.md), with CMake/CTest 3.20
or later for the `--test-dir` option:

```bash
cmake -S . -B build-check -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-check --parallel 4
ctest --test-dir build-check --output-on-failure
```

CMake may download the pinned llama.cpp source. The Qwen weights are only
needed to run the chat itself.

The automated tests cover search/image-routing decisions, chat history and
cross-chat memory. Changes to the UI, web search or model integration also need an appropriate manual check;
describe that check in the pull request.

With the model downloaded and MiniChat stopped, check a complete installation:

```bash
python3 tests/smoke.py bash start.sh
```

It uses a temporary database. The manual **Real model check** workflow runs the
same script on a clean Intel Mac, including the model download. It also runs for
pull requests that change the installation scripts or the check itself.

## Build and smoke-test MiniGPT

From the repository root:

```bash
cmake -S MiniGPT -B build-minigpt -DCMAKE_BUILD_TYPE=Release
cmake --build build-minigpt --parallel 4
./build-minigpt/MiniGPT chat MiniGPT/ready.mgpt
```

Try a demo prompt and exit with `/exit`. A quick training/checkpoint check is:

```bash
./build-minigpt/MiniGPT train MiniGPT/demo.txt build-minigpt/check.mgpt 1
./build-minigpt/MiniGPT resume MiniGPT/demo.txt build-minigpt/check.mgpt 1
./build-minigpt/MiniGPT chat build-minigpt/check.mgpt
```

`train` requires a new checkpoint filename; choose another name if that file
already exists. These are smoke checks for training, persistence and loading,
not measurements of answer quality.

## Pull requests

Keep a change focused and explain the problem it solves. Follow the existing
C++17 style and update both README languages when changing documented behavior.
Include the relevant build/test results and any manual verification.

The GitHub Actions workflow runs the MiniChat Release build and CTest on an
Intel macOS runner. A separate Ubuntu job builds MiniGPT, trains and resumes
a short run, and loads both the resulting and supplied checkpoints.

Contributions to the original project code are made under the [MIT License](LICENSE).
