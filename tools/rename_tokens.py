#!/usr/bin/env python3
"""Token-aware C identifier renamer.

Renames identifiers only; string/char literals and comments are left untouched.
Usage: rename_tokens.py <map.json> <file> [<file> ...]
map.json: {"old_token": "new_token", ...}  (exact identifier match)
Also supports "old.field" -> "new.field" entries applied as literal (non-token) text.
"""
import json
import re
import sys


def rewrite(src, token_map, substr_map):
    out = []
    i = 0
    n = len(src)
    while i < n:
        c = src[i]
        # line comment
        if c == '/' and i + 1 < n and src[i + 1] == '/':
            j = src.find('\n', i)
            if j == -1:
                j = n
            out.append(src[i:j])
            i = j
            continue
        # block comment
        if c == '/' and i + 1 < n and src[i + 1] == '*':
            j = src.find('*/', i + 2)
            j = n if j == -1 else j + 2
            out.append(src[i:j])
            i = j
            continue
        # string / char literal
        if c == '"' or c == "'":
            q = c
            j = i + 1
            while j < n:
                if src[j] == '\\':
                    j += 2
                    continue
                if src[j] == q:
                    j += 1
                    break
                j += 1
            out.append(src[i:j])
            i = j
            continue
        # identifier
        if c.isalpha() or c == '_':
            j = i
            while j < n and (src[j].isalnum() or src[j] == '_'):
                j += 1
            word = src[i:j]
            out.append(token_map.get(word, word))
            i = j
            continue
        out.append(c)
        i += 1
    text = ''.join(out)
    for old, new in substr_map:
        text = text.replace(old, new)
    return text


def main():
    with open(sys.argv[1], encoding='utf-8') as fh:
        spec = json.load(fh)
    token_map = spec.get('tokens', {})
    substr_map = [(k, v) for k, v in spec.get('substrings', {}).items()]
    changed = 0
    for path in sys.argv[2:]:
        with open(path, encoding='utf-8') as fh:
            src = fh.read()
        new = rewrite(src, token_map, substr_map)
        if new != src:
            with open(path, 'w', encoding='utf-8', newline='') as fh:
                fh.write(new)
            changed += 1
    print(f"rewrote {changed} file(s)")


if __name__ == '__main__':
    main()
