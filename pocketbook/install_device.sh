#!/bin/bash
# Copy Beside Reader onto a mounted PocketBook without macOS AppleDouble sidecars.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
VOLUME="${1:-/Volumes/PB634K3}"
APP_SRC="$ROOT/dist/beside.app"
DATA_SRC="$ROOT/dist/beside-reader"

if [[ ! -d "$VOLUME/applications" ]]; then
  echo "PocketBook volume not found at $VOLUME" >&2
  exit 1
fi
if [[ ! -f "$APP_SRC" || ! -f "$DATA_SRC/en-pl.brl" || ! -f "$DATA_SRC/de-pl.brl" ]]; then
  echo "Missing dist files under $ROOT/dist" >&2
  exit 1
fi

export COPYFILE_DISABLE=1
mkdir -p "$VOLUME/beside-reader"
cp -X "$APP_SRC" "$VOLUME/applications/beside.app"
cp -X "$DATA_SRC/en-pl.brl" "$VOLUME/beside-reader/en-pl.brl"
cp -X "$DATA_SRC/de-pl.brl" "$VOLUME/beside-reader/de-pl.brl"
xattr -c "$VOLUME/applications/beside.app" "$VOLUME/beside-reader/en-pl.brl" "$VOLUME/beside-reader/de-pl.brl" 2>/dev/null || true

# Launcher treats AppleDouble files as apps named ._beside and returns home.
find "$VOLUME/applications" "$VOLUME/beside-reader" "$VOLUME" -maxdepth 1 -name '._*' -delete

if find "$VOLUME/applications" -name '._*' | grep -q .; then
  echo "AppleDouble files are still present in applications/" >&2
  exit 1
fi

echo "Installed beside.app"
shasum -a 256 "$APP_SRC" "$VOLUME/applications/beside.app"
ls -la "$VOLUME/applications/beside.app" "$VOLUME/beside-reader"
