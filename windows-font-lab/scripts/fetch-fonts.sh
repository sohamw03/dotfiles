#!/usr/bin/env bash
set -euo pipefail

LAB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
FONT_DIR="$LAB_DIR/fonts"
URL="https://aka.ms/SegoeUIVariable"
EXPECTED_SHA256="5087e1932abdbd67730aac465fcf2b9ebdbfd89102942e476197ffc74a14ed57"
TMP_ROOT="${TMPDIR:-/tmp/opencode}"
TMP_DIR="$TMP_ROOT/windows-font-lab-fonts.$$"

shopt -s nullglob
existing_static=("$FONT_DIR"/Segoe-UI-Variable-Static-*.ttf)
if (( ${#existing_static[@]} == 15 )) && [[ -f "$FONT_DIR/SegoeUI-VF.ttf" && -f "$FONT_DIR/EULA.txt" ]]; then
    printf 'Segoe UI Variable payload is already present in %s\n' "$FONT_DIR"
    exit 0
fi

cleanup() {
    rm -rf -- "$TMP_DIR"
}
trap cleanup EXIT

for command in curl sha256sum unzip; do
    if ! command -v "$command" >/dev/null 2>&1; then
        printf 'Missing required command: %s\n' "$command" >&2
        exit 1
    fi
done

mkdir -p -- "$FONT_DIR" "$TMP_DIR"
archive="$TMP_DIR/source.zip"

printf 'Downloading the Microsoft Segoe UI Variable package...\n'
curl --fail --location --retry 2 --output "$archive" "$URL"
printf '%s  %s\n' "$EXPECTED_SHA256" "$archive" | sha256sum --check --status

unzip -q "$archive" -d "$TMP_DIR/unpacked"
cp -- "$TMP_DIR/unpacked"/Segoe-UI-Variable-Static-*.ttf "$FONT_DIR/"
cp -- "$TMP_DIR/unpacked/SegoeUI-VF.ttf" "$FONT_DIR/"
cp -- "$TMP_DIR/unpacked/EULA.txt" "$FONT_DIR/EULA.txt"
chmod 0644 -- "$FONT_DIR"/*.ttf "$FONT_DIR/EULA.txt"

printf 'Installed Microsoft font files locally in:\n  %s\n' "$FONT_DIR"
printf 'They are ignored by git and are not installed system-wide.\n'
