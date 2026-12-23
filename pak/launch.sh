#!/bin/sh
PAK_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export CRYSTAL_FULLSCREEN=1
export CRYSTAL_SAVE_DIR="${USERDATA_PATH:-$PAK_DIR}"
cd "$PAK_DIR" || exit 1
if [ -n "$LOGS_PATH" ]; then
    mkdir -p "$LOGS_PATH"
    exec >>"$LOGS_PATH/Crystal Descent.txt" 2>&1
fi
exec "$PAK_DIR/crystal-descent"
