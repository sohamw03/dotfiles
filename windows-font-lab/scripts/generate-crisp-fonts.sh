#!/usr/bin/env bash
set -euo pipefail

LAB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
SOURCE="$LAB_DIR/fonts/SegoeUI-VF.ttf"
OUTPUT_DIR="$LAB_DIR/fonts"
UV_CACHE="$LAB_DIR/build/uv-cache"
REGULAR="$OUTPUT_DIR/Segoe-UI-Variable-Small-Crisp-Regular.ttf"
SEMIBOLD="$OUTPUT_DIR/Segoe-UI-Variable-Small-Crisp-Semibold.ttf"
BOLD="$OUTPUT_DIR/Segoe-UI-Variable-Small-Crisp-Bold.ttf"

if [[ -f "$REGULAR" && -f "$SEMIBOLD" && -f "$BOLD" ]]; then
    printf 'Crisp font instances are already present in %s\n' "$OUTPUT_DIR"
    exit 0
fi

if [[ ! -f "$SOURCE" ]]; then
    printf 'Base variable font is missing: %s\n' "$SOURCE" >&2
    printf 'Run make fonts first.\n' >&2
    exit 69
fi
if ! command -v uv >/dev/null 2>&1; then
    printf 'uv is required to run the isolated FontTools build dependency.\n' >&2
    exit 69
fi

mkdir -p -- "$UV_CACHE" "$OUTPUT_DIR"
UV_CACHE_DIR="$UV_CACHE" uv run --no-project --with fonttools==4.66.0 \
    python "$LAB_DIR/scripts/make-crisp-font.py" "$SOURCE" "$OUTPUT_DIR"

fc-cache -f "$OUTPUT_DIR" >/dev/null
printf 'Generated local Small optical-size crisp instances at wght 450/600/700.\n'
