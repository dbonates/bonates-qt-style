#!/bin/sh
# Installs the bonates-qt-style skill for Claude Code and Codex CLI.
# The skill folder gets SKILL.md, references/ and assets/bonates-qt-style/ (a copy
# of the library, fonts and plugin, so the skill works without this
# repository).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
for root in "$HOME/.claude/skills" "$HOME/.codex/skills"; do
  [ -d "$root" ] || continue
  target="$root/bonates-qt-style"
  rm -rf "$target.tmp"
  mkdir -p "$target.tmp/assets/bonates-qt-style"
  cp "$here/SKILL.md" "$target.tmp/"
  cp -R "$here/references" "$target.tmp/"
  cp -R "$repo/src" "$repo/fonts" "$repo/plugin" "$target.tmp/assets/bonates-qt-style/"
  cp "$repo/CMakeLists.txt" "$repo/bonates-qt-style.pri" "$target.tmp/assets/bonates-qt-style/"
  rm -rf "$target"
  mv "$target.tmp" "$target"
  echo "installed $target"
done
