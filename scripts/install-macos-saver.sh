#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build}"
TARGET_DIR="${2:-$HOME/Library/Screen Savers}"
BUNDLE="$BUILD_DIR/dist/heart-a-mari.saver"

if [[ ! -d "$BUNDLE" ]]; then
  echo "Missing bundle: $BUNDLE" >&2
  echo "Build the project first: cmake -S . -B build && cmake --build build" >&2
  exit 1
fi

mkdir -p "$TARGET_DIR"
rm -rf "$TARGET_DIR/heart-a-mari.saver"
cp -R "$BUNDLE" "$TARGET_DIR/heart-a-mari.saver"

echo "Installed heart-a-mari.saver to $TARGET_DIR"
echo "Open System Settings > Screen Saver and select heart-a-mari."
