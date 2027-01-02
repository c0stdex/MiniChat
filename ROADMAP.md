# MiniChat roadmap

## Goal

Make it straightforward for another Intel Mac user to install MiniChat, run a
local conversation and report a reproducible problem. Keep MiniGPT useful as
a small, understandable example of training a Transformer in C++.

## 1. Prepare the repository

- [x] English and Russian instructions for MiniChat and MiniGPT.
- [x] MIT license for the original code, with dependency licenses identified.
- [x] Contributor instructions and reproducible build/test commands.
- [x] Connect the existing search-policy test to CTest, including Release builds.
- [x] Configure GitHub Actions for the macOS build and MiniGPT smoke checks.
- [x] Verify a local source-only build with no pre-existing build cache.
- [x] Publish the complete source tree to GitHub and check the first Actions run.

Local verification: MiniChat Release build and the search-policy test passed
on Intel macOS 13.7.8. MiniGPT also passed a fresh build, one training epoch,
one resumed epoch and loading both checkpoints. The first GitHub-hosted runs
passed on January 2, 2027.

**Done when:** a public checkout contains the required source files and its
automated build/test checks pass.

## 2. First usable release — v0.1.0

- [x] Add an actual screenshot or short recording using a demo conversation.
- [x] Follow the quick-start instructions on a second Intel Mac. This is now
      automated by the **Real model check** workflow.
- [x] Record hardware, macOS version, memory use and generation speed, with
      the model, prompt and measurement method used.
- [x] Manually check new chats, persisted history, stopping generation,
      Web off/on and the cross-chat memory toggle.
- [x] Document setup problems encountered during those checks and their fixes.
- [x] Tag a source release and write release notes with tested capabilities
      and known limitations.

Manual check on January 2, 2027, on the development Mac: a fresh clone from
GitHub was built and started with `start.sh`, using an existing copy of the
model. New chats, history after a restart, title filtering, chat deletion,
stopping a reply, Web off/on and the memory toggle worked. The check found that
a second copy could silently share the port; it now reports that the port is busy.

Second Intel Mac on January 2, 2027, hosted by GitHub (Core i7-8700B, 14 GB RAM,
macOS 15.8.3): the full model download, build, replies in Russian and English,
a restart with saved chats and the busy-port check passed. Median speed was
4.5-7.1 tokens/s on this shared machine. This does not show whether the
instructions are clear to a new user; such feedback is welcome but not required
for v0.1.0.

**Done when:** the published instructions lead to a completed conversation on a
clean Intel Mac other than the maintainer's.

## 3. Learn from real use

- [ ] Invite a few Intel Mac users to try the release.
- [ ] Turn reproducible reports into issues with expected/actual behavior.
- [ ] Prioritize fixes based on those reports and ship a follow-up release.
- [ ] Improve MiniGPT's architecture explanation and add a reproducible
      training example with its observed results.

**Done when:** feedback from external use has led to a documented improvement.

## Candidates after the first release

Choose these based on feedback:

- Configurable GGUF model path and model-specific settings.
- Better CPU latency and memory-use measurements.
- Apple Silicon or Linux support, with validation on the target platform.
- More robust cross-chat retrieval.
- Numerical correctness checks for MiniGPT training.
