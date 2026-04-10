#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build}"
PREFIX="${2:-$HOME/.local}"
ARTIFACT="$BUILD_DIR/heart-a-mari"
[[ -x "$ARTIFACT" ]] || ARTIFACT="$BUILD_DIR/heart-a-mari-linux"

if [[ ! -x "$ARTIFACT" ]]; then
  echo "Missing Linux executable in $BUILD_DIR" >&2
  echo "Build on Linux first: cmake -S . -B build && cmake --build build" >&2
  exit 1
fi

BIN_DIR="$PREFIX/bin"
SHARE_DIR="$PREFIX/share/heart-a-mari"
APPLICATIONS_DIR="$PREFIX/share/applications"
mkdir -p "$BIN_DIR" "$SHARE_DIR" "$APPLICATIONS_DIR"

install -m 0755 "$ARTIFACT" "$BIN_DIR/heart-a-mari"
cat > "$SHARE_DIR/heart-a-mari.xscreensaver" <<'EOF'
"heart-a-mari"  heart-a-mari --window-id %w
EOF
cat > "$APPLICATIONS_DIR/heart-a-mari.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=heart-a-mari
Exec=heart-a-mari --fullscreen
Terminal=false
Categories=Screensaver;Graphics;
EOF

echo "Installed heart-a-mari to $BIN_DIR/heart-a-mari"
echo "XScreenSaver/XFCE helper: $SHARE_DIR/heart-a-mari.xscreensaver"
echo "Desktop entry: $APPLICATIONS_DIR/heart-a-mari.desktop"
