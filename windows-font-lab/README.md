# Windows Font Rendering Lab

One isolated Windows-style text profile for Arch Linux. It is designed for
1920×1080, scale `1.0`, and does not modify your existing dotfiles.

## What it does

Windows DirectWrite uses native font hinting, ClearType-style subpixel
filtering, and per-rendering gamma/enhanced-contrast parameters. Linux has
several different text backends, so this lab provides one consistent policy
rather than pretending that one Fontconfig switch is DirectWrite.

The canonical profile applies to every FreeType-rendered font:

- Native full hinting (`hintfull`, FreeType interpreter v40)
- RGB LCD antialiasing with a balanced five-tap filter
- A small post-render coverage-contrast transform (`0.25`) for clean stems
- Restrained small-size emboldening for Times New Roman
- No LucidGlyph Fontconfig rules and no user-config rules in the lab chain

Only generic families are redirected:

- UI sans/generic sans: local Segoe UI Variable Small Crisp instances
- Generic serif: the installed Microsoft Times New Roman 7.00

Explicit application requests are preserved. For example, Ghostty still gets
`JetBrainsMono Nerd Font`; the lab discovers the font from
`arch.config/hypr/Fonts` instead of replacing it with the Segoe test font.
The same is true for explicitly requested SF Pro, Arial, Hack, and other fonts
that Fontconfig can find.

The FreeType hook and Fontconfig environment are applied per launched process.
They do not replace system FreeType, Fontconfig, or package-managed files.

## Build and inspect

```bash
cd /home/soham/dotfiles/windows-font-lab
make check
./bin/winfont-doctor
```

`make check` downloads Microsoft's Segoe UI Variable package locally, generates
local optical-size instances, compiles the hook, and verifies both LCD and
grayscale contrast changes, including Times New Roman.

## Visual test

```bash
./bin/winfont-test
```

This opens one opaque dark/light comparison page containing both Segoe UI and
Times New Roman at 12, 14, and 16 px. The surfaces are deliberately opaque:
ClearType cannot be preserved on translucent/component-alpha layers. The
browser is forced to an exact `1.0` device scale; a fractional `1.001` scale
made small Times text visibly softer.

The current Chromium build uses the Fontations/Skrifa text backend. It does
not call the FreeType glyph hook, so the Times sample in this browser test
cannot receive the native contrast transform. Native applications such as
Ghostty, GTK/Pango, and other FreeType clients do receive it. A CSS stroke or
synthetic bold would only be a browser-specific imitation, so the lab does not
pretend that it is DirectWrite.

## Launch apps

The default syntax needs no profile choice:

```bash
./bin/winfont ghostty
./bin/winfont firefox
./bin/winfont libreoffice
./bin/winfont nemo
```

For a one-off rollback to the current setup:

```bash
./bin/winfont --current firefox
```

The launcher affects only that process tree. Existing applications and your
current desktop session are untouched.

## Technical notes

FreeType's default balanced filter is `[8,77,86,77,8]`. The lab uses
`[0,85,86,85,0]`, which is normalized, symmetric, and color-balanced while
giving small text a harder edge. It rejects unsafe weights unless explicitly
overridden.

`WINFONT_TEXT_CONTRAST` is a coverage LUT applied after rendering. It changes
partial coverage without changing glyph advances or outline geometry, so it
does not introduce blur or move hinted stems. The default is `0.25`; set it to
`0` only for a diagnostic comparison.

Exact DirectWrite parity in every application is not possible with Linux's
separate GTK, Qt, Pango, Skia/Fontations, and FreeType backends. The lab keeps
that boundary explicit instead of silently replacing requested fonts or
applying a different renderer to each test.

## Scope

The lab is intentionally opt-in while the final rendering policy is being
chosen. It does not install anything system-wide, alter `lucidglyph`, or edit
files outside this directory.
