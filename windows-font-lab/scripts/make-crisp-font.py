#!/usr/bin/env python3
from __future__ import annotations

import argparse
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

FAMILY = "Segoe UI Variable Static Small Crisp"
INSTANCES = (
    (450, "Regular"),
    (600, "Semibold"),
    (700, "Bold"),
)


def set_name(font: TTFont, name_id: int, value: str) -> None:
    name_table = font["name"]
    name_table.setName(value, name_id, 3, 1, 0x409)
    name_table.setName(value, name_id, 1, 0, 0)


def build_instance(source: Path, output_dir: Path, weight: int, style: str) -> Path:
    font = TTFont(source)
    instantiateVariableFont(
        font,
        {"wght": weight, "opsz": 12},
        inplace=True,
        optimize=True,
    )

    full_name = f"{FAMILY} {style}"
    postscript_name = full_name.replace(" ", "")
    set_name(font, 1, FAMILY)
    set_name(font, 2, style)
    set_name(font, 3, f"Windows Font Lab:{full_name}")
    set_name(font, 4, full_name)
    set_name(font, 6, postscript_name)
    set_name(font, 16, FAMILY)
    set_name(font, 17, style)

    os2 = font["OS/2"]
    os2.usWeightClass = weight
    bold_bit = 1 << 5
    regular_bit = 1 << 6
    os2.fsSelection &= ~(bold_bit | regular_bit)
    if style == "Regular":
        os2.fsSelection |= regular_bit
    elif style == "Bold":
        os2.fsSelection |= bold_bit

    head = font["head"]
    if style == "Bold":
        head.macStyle |= 1
    else:
        head.macStyle &= ~1

    output = output_dir / f"Segoe-UI-Variable-Small-Crisp-{style}.ttf"
    font.save(output)
    font.close()
    return output


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output_dir", type=Path)
    args = parser.parse_args()

    args.output_dir.mkdir(parents=True, exist_ok=True)
    for weight, style in INSTANCES:
        output = build_instance(args.source, args.output_dir, weight, style)
        print(output)


if __name__ == "__main__":
    main()
