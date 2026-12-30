#!/usr/bin/env python3
# Copyright 2026 MetalSharp
# SPDX-License-Identifier: AGPL-3.0-only

"""text-tables.py OUTPUT: writes the code pages and what each UTF-16 unit is, as assembly.

Python's copies of the Unicode Consortium's data files are the source: its mapping tables for code pages and
UnicodeData.txt. Nothing comes from Windows."""

import sys
import unicodedata

PAGES = {437: "cp437", 737: "cp737", 775: "cp775", 850: "cp850", 852: "cp852", 855: "cp855", 857: "cp857", 858: "cp858",
         860: "cp860", 861: "cp861", 862: "cp862", 863: "cp863", 865: "cp865", 866: "cp866", 869: "cp869", 874: "cp874",
         1250: "cp1250", 1251: "cp1251", 1252: "cp1252", 1253: "cp1253", 1254: "cp1254", 1255: "cp1255", 1256: "cp1256",
         1257: "cp1257", 1258: "cp1258", 20866: "koi8_r", 21866: "koi8_u", 28591: "iso8859_1", 28592: "iso8859_2",
         28595: "iso8859_5", 28597: "iso8859_7", 28599: "iso8859_9", 28605: "iso8859_15"}
# The pages of East Asia, where two bytes from 0x81 on may be a character: Python's name, what bytes that are none become (the third field
# of CPINFO in the Unicode Consortium's bestfit files), and what Python's copies leave out of those files: single bytes, and the rows of
# the user's own characters, each with its first and last lead byte, its first and last second byte, and its first unit.
DOUBLE = {932: ("cp932", 0x30FB, {}, []),
          936: ("gbk", 63, {0x80: 0x20AC, 0xFF: 0xF8F5},
                [(0xAA, 0xAF, 0xA1, 0xFE, 0xE000), (0xF8, 0xFE, 0xA1, 0xFE, 0xE234), (0xA1, 0xA7, 0x40, 0xA0, 0xE4C6)]),
          949: ("cp949", 63, {0x80: 0x80, 0xFF: 0xF8F7}, [(0xC9, 0xC9, 0xA1, 0xFE, 0xE000), (0xFE, 0xFE, 0xA1, 0xFE, 0xE05E)]),
          950: ("cp950", 63, {0x80: 0x80, 0xFF: 0xF8F8},
                [(0xFA, 0xFE, 0x40, 0xFE, 0xE000), (0x8E, 0xA0, 0x40, 0xFE, 0xE311), (0x81, 0x8D, 0x40, 0xFE, 0xEEB8), (0xC6, 0xC6, 0xA1, 0xFE, 0xF6B1),
                 (0xC7, 0xC8, 0x40, 0xFE, 0xF70F)])}
LINES = {0x2550: 0xF9F9, 0x255E: 0xF9E9, 0x2561: 0xF9EB, 0x256A: 0xF9EA}
# The bits that the page of GetStringTypeW gives for CT_CTYPE1.
UPPER, LOWER, DIGIT, SPACE, PUNCT, CNTRL, BLANK, XDIGIT, ALPHA, DEFINED = (1 << i for i in range(10))


def kind(c):
    category = unicodedata.category(c)
    if category in ("Cn", "Cs", "Co"):
        return 0
    bits = DEFINED
    if category[0] == "L":
        bits |= ALPHA
    if category in ("Lu", "Lt"):
        bits |= UPPER
    if category == "Ll":
        bits |= LOWER
    if category == "Nd":
        bits |= DIGIT
    if c in "\t\n\v\f\r \x85\xa0" or category == "Zs":
        bits |= SPACE
    if c in "\t \xa0" or category == "Zs":
        bits |= BLANK
    if category[0] in "PS":
        bits |= PUNCT
    if category == "Cc":
        bits |= CNTRL
    if c in "0123456789abcdefABCDEF":
        bits |= XDIGIT
    return bits


def single(text, c):
    return ord(text) if len(text) == 1 and ord(text) < 0x10000 else ord(c)


def shorts(out, name, values):
    out.write(f".globl {name}\n.p2align 3\n{name}:\n")
    for i in range(0, len(values), 24):
        out.write(".short " + ",".join(str(it) for it in values[i:i + 24]) + "\n")


def unit(codec, *text):
    """The unit that bytes are in one of Python's codecs, or 0."""
    try:
        c = bytes(text).decode(codec)
    except UnicodeDecodeError:
        return 0
    return ord(c) if len(c) == 1 and ord(c) < 0x10000 else 0


def double(page):
    """A page of East Asia: the units of its bytes from 0x80 on, 0 for a lead byte; those of each lead byte from 0x81 on with each second
    byte from 0x40 on, 0 for none; and the way back, 256 places of blocks and then the blocks, of 256 units each, with the bytes of
    each unit, the lead byte above, or 0."""
    codec, _, more, own = DOUBLE[page]
    singles = [more.get(i) or unit(codec, i) for i in range(0x80, 0x100)]
    pairs = [0 if singles[a - 0x80] or b in (0x7F, 0xFF) else unit(codec, a, b) for a in range(0x81, 0xFF) for b in range(0x40, 0x100)]
    for first, last, low, high, to in own:
        for a in range(first, last + 1):
            for b in range(low, high + 1):
                # The bytes from 0x7F to 0xA0 are no second ones in Big5, nor is 0x7F in GBK.
                if b == 0x7F or page == 950 and 0x7F < b < 0xA1:
                    continue
                pairs[(a - 0x81) * 192 + b - 0x40] = to
                to += 1
    if page == 936:
        # The places in between that GBK leaves free are the user's too, in their order.
        to = 0xE766
        for i, c in enumerate(pairs):
            a, b = 0x81 + i // 192, 0x40 + i % 192
            if not c and a >= 0xA1 and b not in (0x7F, 0xFF):
                pairs[i] = to
                to += 1
    back = {}
    for i, c in enumerate(pairs):
        a, b = 0x81 + i // 192, 0x40 + i % 192
        # A character that is there twice is written as the first, but for those that NEC took from IBM's rows, 0xED and 0xEE in 932, which
        # are written as IBM's. For 950's ten Python knows which, except for four lines that Windows writes from 0xF9.
        if c and c in back and page == 950:
            back[c] = LINES.get(c) or int.from_bytes(chr(c).encode(codec), "big")
        elif c and (c not in back or page == 932 and back[c] >> 8 in (0xED, 0xEE)):
            back[c] = a << 8 | b
    for i, c in enumerate(singles):
        if c:
            back[c] = 0x80 + i
    blocks, places = [[0] * 256], []
    for high in range(256):
        block = [back.get(high << 8 | low, 0) for low in range(256)]
        places.append(len(blocks) if any(block) else 0)
        if any(block):
            blocks.append(block)
    return singles + pairs + places + [i for block in blocks for i in block]


def main():
    units = [chr(i) for i in range(0x10000)]
    with open(sys.argv[1], "w") as out:
        out.write(f"// Made by tools/text-tables.py from Unicode {unicodedata.unidata_version}.\n.section __TEXT,__const\n")
        pages = []
        for number, codec in PAGES.items():
            pages.append(number)
            for i in range(128, 256):
                # A byte with no meaning stays as it is for the pages below 1250 to 1258, as Windows's pages say.
                try:
                    pages.append(ord(bytes([i]).decode(codec)))
                except UnicodeDecodeError:
                    pages.append(i)
        shorts(out, "_mast_code_pages", pages + [0])
        # First four units for each page: its number, what bytes that are no character become, and how many units after the start of
        # all this it is, the lower half first. Then a 0.
        doubles, tables = [], []
        for number in DOUBLE:
            at = 4 * len(DOUBLE) + 1 + len(tables)
            doubles += [number, DOUBLE[number][1], at & 0xFFFF, at >> 16]
            tables += double(number)
        shorts(out, "_mast_double_pages", doubles + [0] + tables)
        shorts(out, "_mast_upper", [single(c.upper(), c) if not 0xD800 <= ord(c) < 0xE000 else ord(c) for c in units])
        shorts(out, "_mast_lower", [single(c.lower(), c) if not 0xD800 <= ord(c) < 0xE000 else ord(c) for c in units])
        shorts(out, "_mast_kinds", [kind(c) for c in units])


main()
