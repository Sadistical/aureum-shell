#!/usr/bin/env bash
# Aureum Shell one-line installer for Arch / CachyOS / EndeavourOS (KDE Plasma 6 Wayland).
# Builds and installs the official pacman package (aureum-shell) from GitHub, then runs `aureum setup`.
set -euo pipefail

if [[ ${EUID:-$(id -u)} -eq 0 ]]; then
  echo "error: run this as your normal user, not as root (makepkg will prompt for sudo when needed)." >&2
  exit 1
fi

for cmd in git makepkg pacman; do
  if ! command -v "$cmd" >/dev/null 2>&1; then
    echo "error: missing required command '$cmd' (install base-devel and git first)." >&2
    exit 1
  fi
done

WORK=$(mktemp -d "${TMPDIR:-/tmp}/aureum-shell-install.XXXXXX")
trap 'rm -rf "$WORK"' EXIT

echo "==> Cloning Aureum Shell package metadata..."
git clone --depth 1 https://github.com/Sadistical/aureum-shell.git "$WORK/repo"

echo "==> Building & installing aureum-shell pacman package (makepkg -si)..."
(cd "$WORK/repo/aur" && makepkg -si </dev/tty)

echo "==> Running aureum setup for user '$USER'..."
/usr/bin/aureum setup </dev/tty
