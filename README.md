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

## Восстановление на новой NixOS

1. Забрать этот репозиторий в `~/git/system-config`.
2. Убедиться, что пользователь называется `fovendor`, либо поправить абсолютные пути в `system/etc/nixos/configuration.nix`.
3. Применить конфиги:

```bash
~/git/system-config/scripts/apply.sh --rebuild
```

Скрипт делает backup существующих файлов в `~/.local/state/system-config-backups/`.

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
