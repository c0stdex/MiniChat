# Как впервые отправить MiniChat на GitHub

Перед публикацией выполни локальные проверки из [CONTRIBUTING.md](CONTRIBUTING.md).
План первого релиза находится в [ROADMAP.md](ROADMAP.md).

1. Создай на https://github.com/new пустой репозиторий `MiniChat`.
   Выбери **Private**, если хочешь оставить проект личным, или **Public**,
   если хочешь показать его другим. Оставь README, .gitignore и лицензию
   пустыми при создании, чтобы истории Git не разошлись.
2. Открой терминал CLion в папке проекта. Проверь, что готово к отправке:

   ```bash
   git status
   git log -1 --oneline
   git ls-files --cached --others --exclude-standard
   ```

   В список должны попасть новые исходники `internet.cpp`, `internet.h`,
   `memory.h`, `search_policy.h`, `share.sh`, каталог `tests/`, новые файлы
   `web/`, документация, `LICENSE` и `.github/workflows/ci.yml`.
   Модель Qwen, локальные базы диалогов и каталоги сборки исключены `.gitignore`.
   Учебный checkpoint `MiniGPT/ready.mgpt` включён намеренно.

3. В CLion открой **Commit**, включи нужные изменённые и новые файлы и создай
   коммит. Его содержимое должно соответствовать проверенной локальной сборке.
   Если имя и почта Git ещё не заданы, настрой их по инструкции ниже.

4. Скопируй HTTPS-адрес репозитория. Подставь свой логин вместо `YOUR_LOGIN`:

   ```bash
   git remote add origin https://github.com/YOUR_LOGIN/MiniChat.git
   git push -u origin main
   ```

   Адрес добавляется только один раз. Для входа можно использовать учётную
   запись GitHub в CLion и команду **Git → Push**.

5. Открой вкладку **Actions** в репозитории и проверь запуск **Build and test**.
   В нём две задачи: сборка MiniChat с тестом на macOS и проверка MiniGPT
   на Ubuntu. После успешного запуска переходи к этапу первого релиза
   из [ROADMAP.md](ROADMAP.md).

## Как сохранять следующие изменения

В CLion открой окно **Commit**, отметь изменённые файлы, опиши изменение
и нажми **Commit**. Коммит — локальная точка сохранения. **Push** отправляет
сохранённые коммиты в подключённый репозиторий.

Перед первым собственным коммитом настрой имя и почту для этого проекта.
Можно использовать адрес `noreply` из **GitHub → Settings → Emails**:

```bash
git config user.name "YOUR_LOGIN"
git config user.email "YOUR_GITHUB_EMAIL"
```

`.gitignore` исключает базу диалогов, веса Qwen, временные файлы, настройки
CLion и локальную копию llama.cpp. После клонирования следуй [README](README.md).
GitHub хранит исходный код; для работы чата нужен запущенный на Mac сервер.
