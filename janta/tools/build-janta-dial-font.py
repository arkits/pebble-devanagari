#!/usr/bin/env python3
"""Build the watchface's compact Rajdhani-derived Devanagari font."""

from __future__ import annotations

import argparse
import hashlib
import io
import urllib.request
from pathlib import Path

from fontTools import subset
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont


SOURCE_COMMIT = "2f6daa88e1e71320a6fe71cc91ecbfc018928737"
SOURCE_URL = (
    "https://raw.githubusercontent.com/google/fonts/"
    f"{SOURCE_COMMIT}/ofl/rajdhani/Rajdhani-Bold.ttf"
)
SOURCE_SHA256 = "691470dd3286a14e9677940d0bf75796179841ba5215cbda1a2c8910a3226afd"
DIGITS_SOURCE = Path("tools/font-sources/NotoSansDevanagari-Bold.ttf")
DIGITS_SOURCE_SHA256 = "08a37d656cd14282875724800d3b29f335665f9a8156ef9dbf68128bfae709e9"
FONT_TEXT = "०१२३४५६७८९जनता"
FAMILY_NAME = "Janta Dial"
STYLE_NAME = "Bold"
TARGET_DIGIT_HEIGHT = 643
HORIZONTAL_CONDENSE = 0.82
SIDE_BEARING = 30


def read_source(source_path: Path | None) -> bytes:
    if source_path:
        return source_path.read_bytes()
    with urllib.request.urlopen(SOURCE_URL) as response:
        return response.read()


def replace_digit_outlines(font: TTFont, digits_font: TTFont) -> None:
    target_cmap = font.getBestCmap()
    source_cmap = digits_font.getBestCmap()
    source_glyphs = digits_font.getGlyphSet()

    for codepoint in range(0x0966, 0x0970):
        target_name = target_cmap[codepoint]
        source_name = source_cmap[codepoint]
        bounds_pen = BoundsPen(source_glyphs)
        source_glyphs[source_name].draw(bounds_pen)
        x_min, y_min, x_max, y_max = bounds_pen.bounds

        scale_y = TARGET_DIGIT_HEIGHT / (y_max - y_min)
        scale_x = scale_y * HORIZONTAL_CONDENSE
        x_offset = SIDE_BEARING - x_min * scale_x
        y_offset = -y_min * scale_y

        recording = DecomposingRecordingPen(source_glyphs)
        source_glyphs[source_name].draw(recording)
        target_pen = TTGlyphPen(None)
        recording.replay(TransformPen(
            target_pen,
            (scale_x, 0, 0, scale_y, x_offset, y_offset),
        ))
        font["glyf"][target_name] = target_pen.glyph()
        width = round((x_max - x_min) * scale_x + 2 * SIDE_BEARING)
        font["hmtx"][target_name] = (width, SIDE_BEARING)


def set_font_names(font: TTFont) -> None:
    replacements = {
        0: ("Digit outlines derived from Noto Sans Devanagari, Copyright 2012 "
            "Google Inc.; remaining outlines derived from Rajdhani, Copyright "
            "2014 Indian Type Foundry."),
        1: FAMILY_NAME,
        2: STYLE_NAME,
        3: f"1.000;JantaDial-{STYLE_NAME}",
        4: f"{FAMILY_NAME} {STYLE_NAME}",
        6: f"JantaDial-{STYLE_NAME}",
        10: ("Traditional Devanagari digit skeletons redrawn with Rajdhani's "
             "condensed proportions for the Janta Pebble watchface."),
        16: FAMILY_NAME,
        17: STYLE_NAME,
    }
    name_table = font["name"]
    name_table.names = [record for record in name_table.names
                        if record.nameID not in replacements]
    for name_id, value in replacements.items():
        name_table.setName(value, name_id, 3, 1, 0x409)
        name_table.setName(value, name_id, 1, 0, 0)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path,
                        help="optional local copy of Rajdhani-Bold.ttf")
    parser.add_argument("--digits-source", type=Path, default=DIGITS_SOURCE,
                        help="Noto Sans Devanagari source for digit skeletons")
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("resources/fonts/JantaDial-Bold.ttf"),
    )
    args = parser.parse_args()

    source = read_source(args.source)
    digest = hashlib.sha256(source).hexdigest()
    if digest != SOURCE_SHA256:
        raise SystemExit(f"unexpected Rajdhani source checksum: {digest}")

    digits_source = args.digits_source.read_bytes()
    digits_digest = hashlib.sha256(digits_source).hexdigest()
    if digits_digest != DIGITS_SOURCE_SHA256:
        raise SystemExit(f"unexpected Devanagari digits source checksum: {digits_digest}")

    font = TTFont(io.BytesIO(source), recalcTimestamp=False)
    digits_font = TTFont(io.BytesIO(digits_source))
    replace_digit_outlines(font, digits_font)
    options = subset.Options()
    options.layout_features = ["*"]
    options.name_IDs = ["*"]
    options.name_languages = ["*"]
    options.notdef_outline = True
    options.recommended_glyphs = True
    subsetter = subset.Subsetter(options=options)
    subsetter.populate(text=FONT_TEXT)
    subsetter.subset(font)
    set_font_names(font)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    font.save(args.output)


if __name__ == "__main__":
    main()
