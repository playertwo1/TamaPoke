#!/usr/bin/env python3
"""Consistency checks for i18n.cpp's translation tables.

Several strings in STRINGS[][] are used as snprintf() format strings
(e.g. T(S_FAREWELL_BTN) in a snprintf() call). Since they're not
literals at the call site, the compiler can't validate them with
-Wformat: a translation with a wrong, missing or extra %-specifier is
undefined behavior that only shows up in the affected language. This
script parses the four [language][id] tables straight out of the .cpp
source (no build step needed) and checks:

  - every language row has the same number of entries as every other
    row, and that count matches the number of enumerators in StrId
    (STR_COUNT) resp. MED_COUNT for the medal tables. STRINGS is
    declared with both array dimensions fixed
    ([LANG_COUNT][STR_COUNT]), so a row with too FEW strings does not
    fail to compile -- the remaining slots are silently
    zero-initialized (null pointers), which crashes or reads garbage
    at runtime the first time that StrId is used in the affected
    language. Too many *is* a compile error, so this mainly guards
    the silent case, but checks the count outright either way.
  - for every StrId, the sequence of %-format specifiers of every
    translation is identical to the English one, in the same order.
    A `nullptr` entry is "not translated yet": T() falls back to the
    English text, so it is skipped. English itself has no nullptr.
  - Latin-language entries (EN ES FR DE IT PT) are single-byte CP437:
    accents as octal escapes, never a UTF-8 multibyte sequence (the
    5x7 font is one byte per glyph and the UI centers with strlen*6).
  - CJK entries (ZH JA KO) are valid UTF-8 (U8g2 font). That every
    character is in the cut font is checked by test/test_tools.py.

Language rows are checked in enum Lang order, including the row count.

  python3 tools/test_i18n_formats.py
"""
import os
import re
import sys

HERE = os.path.dirname(__file__)
I18N_CPP = os.path.join(HERE, '..', 'i18n.cpp')

CJK = {'ZH', 'JA', 'KO'}
# one table entry: a string literal or nullptr (line comments are skipped)
ENTRY_RE = re.compile(r'//[^\n]*|"(?:[^"\\]|\\.)*"|\bnullptr\b')
ESCAPES = {'n': 10, 't': 9, 'r': 13, '\\': 92, '"': 34, "'": 39, '?': 63}
SPEC_RE = re.compile(
    r'%[-+ #0]*[\d.]*(?:l|h|ll|hh)?[diouxXeEfFgGaAcspn%]')


def extract_balanced_blocks(text, count):
    """Return the `count` top-level {...} blocks found in `text`.

    Assumes no nested braces inside a block (true for STRINGS/MED_*
    here: each block is a flat, comma-separated list of string
    literals).
    """
    blocks = []
    depth = 0
    start = None
    for i, ch in enumerate(text):
        if ch == '{':
            if depth == 0:
                start = i
            depth += 1
        elif ch == '}':
            depth -= 1
            if depth == 0:
                blocks.append(text[start + 1:i])
    if len(blocks) != count:
        raise ValueError(
            f'expected {count} top-level blocks, found {len(blocks)}')
    return blocks


def extract_table(source, var_name, count):
    """Find the `var_name[...][...] = { ... };` table and return its
    `count` per-language lists: each entry is the string literal as
    written in the source (quotes included), or None for nullptr."""
    m = re.search(
        rf'\b{re.escape(var_name)}\s*\[[^;{{]*\]\s*=\s*\{{', source)
    if not m:
        raise ValueError(f'table {var_name} not found')
    # body starts at the '{' the regex matched; extract_balanced_blocks
    # wants to see that opening brace as depth 0 -> 1, so start there.
    body_start = m.end() - 1
    depth = 0
    for i in range(body_start, len(source)):
        if source[i] == '{':
            depth += 1
        elif source[i] == '}':
            depth -= 1
            if depth == 0:
                body = source[body_start:i + 1]
                break
    else:
        raise ValueError(f'unterminated table {var_name}')
    lang_blocks = extract_balanced_blocks(body[1:-1], count)
    return [[None if t == 'nullptr' else t
             for t in ENTRY_RE.findall(block) if not t.startswith('//')]
            for block in lang_blocks]


def literal_bytes(literal):
    """Bytes a C string literal (as written in the source) holds."""
    body = literal[1:-1]
    out = bytearray()
    i = 0
    while i < len(body):
        c = body[i]
        if c != '\\':
            out += c.encode('utf-8')
            i += 1
            continue
        j = i + 1
        while j < len(body) and j < i + 4 and body[j] in '01234567':
            j += 1
        if j > i + 1:  # \ooo octal
            out.append(int(body[i + 1:j], 8) & 0xFF)
            i = j
        elif body[i + 1] == 'x':
            m = re.match(r'[0-9a-fA-F]+', body[i + 2:])
            out.append(int(m.group(0), 16) & 0xFF)
            i += 2 + len(m.group(0))
        else:
            out.append(ESCAPES[body[i + 1]])
            i += 2
    return bytes(out)


def utf8_multibyte(data):
    """True if `data` has a UTF-8 lead byte followed by a continuation byte."""
    return any(0xC2 <= a <= 0xF4 and 0x80 <= b <= 0xBF
               for a, b in zip(data, data[1:]))


def check_table(source, var_name, expected_len, label_for, langs):
    """Validate one [LANG_COUNT][N] table. Returns error strings."""
    errors = []
    rows = extract_table(source, var_name, len(langs))
    for lang, row in zip(langs, rows):
        if len(row) != expected_len:
            errors.append(
                f'{var_name}[{lang}] has {len(row)} entries, '
                f'expected {expected_len}')
    if errors:
        return errors  # zip() below assumes equal-length rows
    if None in rows[langs.index('EN')]:
        errors.append(f'{var_name}[EN] has a nullptr: English is the fallback')
        return errors

    for idx, texts in enumerate(zip(*rows)):
        ref = SPEC_RE.findall(texts[langs.index('EN')])
        for lang, t in zip(langs, texts):
            if t is None:
                continue
            where = f'{var_name}[{lang}][{label_for(idx)}] {t}'
            got = SPEC_RE.findall(t)
            if got != ref:
                errors.append(f'{where}: specifiers {got}, English has {ref}')
            data = literal_bytes(t)
            if lang in CJK:
                try:
                    data.decode('utf-8')
                except UnicodeDecodeError as e:
                    errors.append(f'{where}: not valid UTF-8 ({e})')
            elif utf8_multibyte(data):
                errors.append(f'{where}: looks like UTF-8; Latin accents '
                              'go as one CP437 byte (octal escape)')
    return errors


def enum_members(header_path, enum_name, terminator):
    """Return comma-separated enumerators before `terminator`."""
    src = open(header_path, encoding='utf-8').read()
    m = re.search(
        rf'enum\s+{enum_name}\s*(?::\s*\w+\s*)?\{{(.*?)\}};', src, re.S)
    if not m:
        raise ValueError(f'enum {enum_name} not found in {header_path}')
    # strip line comments first: they sit between enumerators, not just
    # at line ends, so a plain comma-split would swallow them into names
    body = re.sub(r'//[^\n]*', '', m.group(1))
    names = [
        n.strip().split('=')[0].strip()
        for n in body.split(',') if n.strip()
    ]
    if terminator not in names:
        raise ValueError(f'{terminator} not found in enum {enum_name}')
    return names[:names.index(terminator)]


def main():
    source = open(I18N_CPP, encoding='utf-8').read()
    i18n_hpp = os.path.join(HERE, '..', 'i18n.h')

    langs = [name.removeprefix('LANG_')
             for name in enum_members(i18n_hpp, 'Lang', 'LANG_COUNT')]
    str_count = len(enum_members(i18n_hpp, 'StrId', 'STR_COUNT'))
    med_count = 15  # MED_COUNT, #define'd in pet.h

    errors = []
    errors += check_table(
        source, 'STRINGS', str_count, lambda i: f'StrId {i}', langs)
    errors += check_table(
        source, 'MED_NAME', med_count, lambda i: f'medal {i}', langs)
    errors += check_table(
        source, 'MED_LBL', med_count, lambda i: f'medal {i}', langs)
    errors += check_table(
        source, 'MED_DSC', med_count, lambda i: f'medal {i}', langs)

    if errors:
        print(f'{len(errors)} i18n consistency error(s):')
        for e in errors:
            print(f'  - {e}')
        return 1

    print(
        f'OK: STRINGS ({str_count} ids) and the 3 medal tables '
        f'({med_count} medals) are consistent across all '
        f'{len(langs)} languages.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
