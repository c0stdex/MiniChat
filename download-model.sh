#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p models
name=Qwen3-4B-Q4_K_M.gguf
file="models/$name"
revision=bc640142c66e1fdd12af0bd68f40445458f3869b
sha=7485fe6f11af29433bc51cab58009521f205840f5b4ae3a32fa7f92e8534fdf5
verify() {
    echo "$sha  $1" | shasum -a 256 -c -
}
if [[ -f "$file" ]]; then
    verify "$file"
    exit
fi
if [[ ! -f "$file.part" || $(stat -f %z "$file.part") -lt 2497280256 ]]; then
    curl -fL --retry 3 -C - -o "$file.part" \
        "https://huggingface.co/Qwen/Qwen3-4B-GGUF/resolve/$revision/$name"
fi
verify "$file.part" || { echo "Проверь или удали $file.part и повтори загрузку."; exit 1; }
mv "$file.part" "$file"
