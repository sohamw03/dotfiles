#!/usr/bin/env bash
set -euo pipefail

LAB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
FONT_FILE="$LAB_DIR/fonts/Segoe-UI-Variable-Static-Small.ttf"
TIMES_FONT=/usr/share/fonts/TTF/Times.TTF
HOOK="$LAB_DIR/lib/libwinfont-lcd.so"
PROBE="$LAB_DIR/build/lcd-probe"

make -s -C "$LAB_DIR" all

for script in "$LAB_DIR"/bin/* "$LAB_DIR"/scripts/*.sh; do
    [[ -f "$script" ]] || continue
    bash -n "$script"
done

sans=$("$LAB_DIR/bin/winfont" fc-match -f '%{family}|%{file}\n' 'system-ui:size=12')
serif=$("$LAB_DIR/bin/winfont" fc-match -f '%{family}|%{file}\n' 'serif:size=12')
explicit=$("$LAB_DIR/bin/winfont" fc-match -f '%{family}|%{file}\n' 'JetBrains Mono Nerd Font')
[[ "$sans" == *"Segoe-UI-Variable-Small-Crisp-Regular.ttf"* ]] || {
    printf 'Sans resolution failed: %s\n' "$sans" >&2
    exit 1
}
[[ "$serif" == *"Times.TTF"* ]] || {
    printf 'Serif resolution failed: %s\n' "$serif" >&2
    exit 1
}
[[ "$explicit" == *"JetBrains Mono Nerd.ttf"* ]] || {
    printf 'Explicit application font was replaced: %s\n' "$explicit" >&2
    exit 1
}

baseline=$($PROBE "$FONT_FILE")
custom=$(LD_PRELOAD="$HOOK" WINFONT_LCD_WEIGHTS='0,85,86,85,0' WINFONT_TEXT_CONTRAST=0.25 "$PROBE" "$FONT_FILE")
gray_baseline=$($PROBE "$FONT_FILE" gray)
gray_custom=$(LD_PRELOAD="$HOOK" WINFONT_LCD_WEIGHTS='0,85,86,85,0' WINFONT_TEXT_CONTRAST=0.25 "$PROBE" "$FONT_FILE" gray)
times_baseline=$($PROBE "$TIMES_FONT" gray)
times_custom=$(LD_PRELOAD="$HOOK" WINFONT_TEXT_CONTRAST=0.25 "$PROBE" "$TIMES_FONT" gray)
if [[ "$baseline" == "$custom" ]]; then
    printf 'LCD hook did not change the probe output.\n' >&2
    exit 1
fi
if [[ "$gray_baseline" == "$gray_custom" ]]; then
    printf 'Text contrast hook did not change grayscale output.\n' >&2
    exit 1
fi
if [[ "$times_baseline" == "$times_custom" ]]; then
    printf 'Text contrast hook did not change Times New Roman output.\n' >&2
    exit 1
fi

printf 'Canonical font checks passed.\n'
printf 'default LCD: %s\n' "$baseline"
printf 'balanced+contrast LCD: %s\n' "$custom"
printf 'default gray: %s\n' "$gray_baseline"
printf 'contrast gray: %s\n' "$gray_custom"
printf 'Times gray: %s -> %s\n' "$times_baseline" "$times_custom"
