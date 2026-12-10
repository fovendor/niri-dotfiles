#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

scratch="$(mktemp -d)"
trap 'rm -rf -- "$scratch"' EXIT

rsync -a --no-devices --no-specials --exclude='/.git' --exclude='/.tmp' "$repo_root/" "$scratch/"
"$scratch/scripts/snapshot.sh" >/dev/null
diff -qr --no-dereference --exclude=.git --exclude=.tmp --exclude=host-info.txt "$repo_root" "$scratch"

