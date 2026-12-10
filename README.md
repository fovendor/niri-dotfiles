# system-config

Переносимый снимок этой NixOS-системы: системная декларация, локальные костыли, пользовательские конфиги и манифесты приложений.

## Что здесь лежит

- `system/etc/nixos/` - текущий `/etc/nixos`, включая `dsdt-x677-patched.aml` для клавиатуры Maibenben/Tongfang.
- `home/` - выбранные dotfiles и текстовые настройки из `~/.config` без cookies, cache, логов и секретов.
- `external/alien-sperm/flydigi-vader5/` - локальный модуль, который импортируется из NixOS-конфига.
- `manifests/` - расширения VS Code, dconf, flatpak remotes/apps и контрольный снимок пользовательского `nix profile`.
- `scripts/` - операции снимка, применения и проверки расхождений.

## Обычный цикл

После ручных изменений в системе:

```bash
~/git/system-config/scripts/snapshot.sh
git -C ~/git/system-config diff
git -C ~/git/system-config add .
git -C ~/git/system-config commit -m "Update system snapshot"
```

Обновление системы через Nix и сохранение результата:

```bash
~/git/system-config/scripts/update-system.sh
```

Проверка, не разъехалась ли живая система с репозиторием:

```bash
~/git/system-config/scripts/check-drift.sh
```

## Восстановление на чистой NixOS

Конфигурация рассчитана на NixOS 25.11, UEFI и пользователя `fovendor` с доступом к `sudo`. На этой модели ноутбука используются отдельные настройки ACPI и NVIDIA. После установки клонируйте репозиторий в `~/git/system-config` и запустите от имени `fovendor`:

```bash
cd ~/git/system-config
nix-shell -p rsync --run './scripts/apply.sh --rebuild'
```

Скрипт оставляет сгенерированный установщиком `/etc/nixos/hardware-configuration.nix` с актуальными UUID дисков. Существующие файлы он сохраняет в `~/.local/state/system-config-backups/`. После сборки войдите в сессию Niri.

Настройки Noctalia восстанавливаются из `system/etc/nixos/noctalia/config.toml`, включая палитру, активные обои, капсулы, панель Nothing Ear и прокрутку микрофона. Nix устанавливает закреплённый Nothing Ear 0.7.0 с исправлением для Ear (1). При переустановке сопрягите наушники заново. Данные приложений, входы в аккаунты и остальная медиатека восстанавливаются из пользовательской резервной копии.

## Про обновления VS Code, Mattermost и ChatGPT

Приложения установлены через NixOS, поэтому их версии должны меняться декларативно:

- VS Code: `"update.mode": "none"`.
- Mattermost: `"autoCheckForUpdates": false`.
- ChatGPT: официальный Linux-пакет OpenAI устанавливается через закреплённую ревизию `numtide/llm-agents.nix`; для обновления нужно проверить новую версию пакета, обновить ревизию в `configuration.nix` и пересобрать систему.

Версии должны меняться через `sudo nixos-rebuild switch` и изменение Nix-конфига, а не через встроенные средства обновления приложений.

## Источник истины для пакетов

Пакеты должны добавляться в `environment.systemPackages` внутри `system/etc/nixos/configuration.nix`.
Пользовательский `nix profile` намеренно держится пустым, чтобы не было второго недекларативного источника программ и версий.

## CC Switch

CC Switch добавлен в `environment.systemPackages` через `system/etc/nixos/packages/cc-switch.nix`. Пакет собирается из исходников версии 4.0.12 с закреплёнными SHA-256 исходников и зависимостей. Локальная заплатка `system/etc/nixos/packages/cc-switch/preserve-managed-login.patch` исправляет удаление управляемого ChatGPT-входа при переходе на сторонний API с включённым сохранением входа, сохраняет обновлённые токены при обратном переходе и не переносит их в настройки стороннего провайдера. Обновления выполняются изменением версии и хеша в декларации с последующей пересборкой системы.

Пользовательский ярлык, обработчик `ccswitch://` и автозапуск в `home/` используют стабильный путь `/run/current-system/sw/bin/cc-switch`. Не закрепляйте в них путь конкретной версии из `/nix/store`: такой ярлык продолжит запускать старое приложение после обновления. Файл `cc-switch-handler.desktop` также предотвращает повторную регистрацию обработчика ссылок с путём к внутреннему бинарнику Tauri.

Аккаунты и токены хранятся локально в `~/.cc-switch/` и `~/.codex/`, вне репозитория. Для нескольких ChatGPT-аккаунтов используется `Settings → Auth`. Для LiteLLM добавьте провайдера Codex с протоколом Responses и укажите адрес шлюза и модель, доступную вашему токену. Для сохранения официального входа при переключении API включите `Settings → General → Keep official login for direct switches`. В этом режиме Codex показывает личный аккаунт и отправляет запросы модели выбранному провайдеру. После переключения перезапустите Codex.
