# MiniGPT

**English** · [Русский](README.ru.md) · [MiniChat](../README.md)

A small educational autoregressive Transformer implemented in C++17, including
CPU training, tokenization, backpropagation, Adam updates and checkpoint files.
No third-party libraries are required.

## Scope

The model has one Transformer block, one attention head, a vector size of 32,
a 32-token context and a vocabulary of up to 8,192 tokens. Replies are limited
to 48 tokens. The tokenizer lowercases Russian and English text and separates
common punctuation; unseen words map to `<unk>`.

The demo learns a small set of examples. It can confuse unfamiliar questions
and does not reliably remember new names. Chatting changes the in-memory
context, not the model weights. The current command-line messages are Russian.

## Build and try the supplied checkpoint

From the MiniChat repository root:

```bash
cmake -S MiniGPT -B build-minigpt -DCMAKE_BUILD_TYPE=Release
cmake --build build-minigpt --parallel 4
./build-minigpt/MiniGPT chat MiniGPT/ready.mgpt
```

You can also open `MiniGPT/CMakeLists.txt` as a separate CLion project.
Running without arguments trains on `demo.txt` for 100 epochs if no
`demo.mgpt` checkpoint exists, then starts the chat. Later launches load
that checkpoint.

Try `Привет!` or `Меня зовут Олег`, followed by `Как меня зовут?`.
Use `/reset` between unrelated conversations.

## Train on your own data

Use UTF-8 text. Each dialogue row contains a question, one literal tab and
an answer. A blank line separates conversations. Rows without a tab are
treated as text-completion examples.

Copy `MiniGPT/demo.txt` to your own data file, edit it, and run:

```bash
./build-minigpt/MiniGPT train my.txt build-minigpt/my.mgpt 30
./build-minigpt/MiniGPT resume my.txt build-minigpt/my.mgpt 10
./build-minigpt/MiniGPT chat build-minigpt/my.mgpt
```

The number is the count of full training epochs. Checkpoints are saved every
10 epochs and at the end. `resume` restores the vocabulary, weights and Adam
state; if you add new vocabulary, use `train` with a new checkpoint filename.
A larger vocabulary makes CPU training slower, so start with one epoch for
a larger dataset.

## Chat commands

- `/reset` clears the current conversation.
- `/temp 0.7` sets sampling temperature from 0.05 to 2; the default is 0.35.
- `/text Ночью` starts a text completion.
- `/exit` ends the process.

## License

The original MiniGPT code is covered by the repository's [MIT License](../LICENSE).
