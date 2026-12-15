#!/usr/bin/env python3
"""List the file references of The House in Fata Morgana's scenarios that no archive holds.

usage: check_refs.py GAME_FOLDER [LANGUAGE]   (LANGUAGE: fr by default; en, jp, it, ko, pt-br, ru, zh)

Reads GAME_FOLDER/data.xp3 and GAME_FOLDER/data_<LANGUAGE>.xp3 from your own
copy of the game (unencrypted archives, read in place, nothing is written).
Every .ks scenario of the language archive is scanned for the attributes that
name a file (storage, rule, graphic, soundfile, file, frame); a name is
reported when no file of either archive carries it, with or without one of
the usual extensions. Lines that are comments, and values computed at run
time (starting with & or %), are skipped.

Not every reference reported is a defect: examples in comments inside
macros, macros that are never called and names assembled at run time also
show up. For the French script this tool found one real defect, a music cue
that names its track by a translated title (fixed by Override2.tjs).

Output: the number of names in the archives and of missing references, then
up to 60 of them, most frequent first, as
"count (tag, attribute, value) file:line".
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'common'))
import xp3lib  # noqa: E402

EXT = ['', '.png', '.jpg', '.tlg', '.bmp', '.ogg', '.wav', '.ks', '.tjs', '.asd', '.pbd', '.jpeg']
ATTR = re.compile(r'\b(storage|rule|graphic|soundfile|file|frame)\s*=\s*(?:"([^"]*)"|([^\s\]"]+))')
TAG = re.compile(r'[\[@]([^\[\]]*)')
NEWLINE = re.compile(r'\r\n|\r|\n')


def decode(data):
    """Scenario text as the game stores it: UTF-16 with a byte order mark here."""
    data = bytes(data)
    if data[:2] in (b'\xff\xfe', b'\xfe\xff'):
        return data.decode('utf-16')
    if data[:3] == b'\xef\xbb\xbf':
        return data[3:].decode('utf-8', 'replace')
    return data.decode('utf-8', 'replace')


def lines(text):
    """Lines as Python's text files give them (universal newlines)."""
    parts = NEWLINE.split(text)
    if parts and parts[-1] == '':
        parts.pop()
    return parts


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    game = sys.argv[1]
    lang = 'data_' + (sys.argv[2] if len(sys.argv) == 3 else 'fr')

    names = set()
    scenarios = []
    for arc in ('data', lang):
        with open(os.path.join(game, arc + '.xp3'), 'rb') as f:
            _, entries = xp3lib.read_index(f)
            for e in entries:
                n = e['name'].replace('\\', '/').split('/')[-1].lower()
                names.add(n)
                names.add(os.path.splitext(n)[0])
                if arc == lang and e['name'].lower().endswith('.ks'):
                    scenarios.append((e['name'].replace('\\', '/'), decode(xp3lib.read_raw(f, e))))

    missing = collections.Counter()
    where = {}
    for path, text in sorted(scenarios):
        for i, line in enumerate(lines(text)):
            if line.lstrip().startswith(';'):
                continue
            for t in TAG.finditer(line):
                body = t.group(1)
                tag = body.split(' ')[0].split('\t')[0]
                if not tag.isascii() or tag in ('eval', 'iscript', 'if', 'elsif', 'macro'):
                    continue
                for m in ATTR.finditer(body):
                    v = (m.group(2) if m.group(2) is not None else m.group(3)).strip()
                    if v.startswith('&') or v.startswith('%') or v in ('', 'true', 'false'):
                        continue
                    b = v.lower()
                    if not any((b + x) in names for x in EXT) and os.path.splitext(b)[0] not in names:
                        key = (tag, m.group(1), v)
                        missing[key] += 1
                        where.setdefault(key, f'{path}:{i + 1}')

    print(len(names), 'names in the archives;', len(missing), 'references not found')
    for k, c in missing.most_common(60):
        print(c, k, where[k])


if __name__ == '__main__':
    main()
