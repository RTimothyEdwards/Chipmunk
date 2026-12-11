#!/usr/bin/env python3
"""Format C sources with clang-format, working around its handling of
old-style (K&R) function definitions.

clang-format recognizes "type name(a, b) decl; decl; {" as a function
definition only if the token before the name is '*' or one of a few type
keywords (char, short, int, long, unsigned, float, double) or an
identifier, and the first parameter declaration starts likewise.
"void", "const", "signed", "enum" and "volatile" are not accepted, so
such definitions get joined into one line.  This script hides those
keywords in function headers and K&R parameter declarations behind
placeholder identifiers while clang-format runs, then restores them and
indents the K&R parameter declarations by four spaces (as magic does).

Usage: devtools/format.py FILE...   (formats the files in place)

Once all definitions use ANSI prototypes, plain clang-format suffices.
"""
import re, subprocess, sys

HIDDEN = ('void', 'const', 'signed', 'enum', 'volatile')
MARK = 'KnR_hidden_'   # + keyword

# A K&R definition: header ending in ')' at column 0 (possibly over several
# lines, and possibly with the return type on the line before), then one or
# more parameter declarations ending in ';', then '{'.
KNR = re.compile(
    r'^(?P<head>(?:[ \t]*[A-Za-z_][^;{}()#\n]*\n)?'   # return type on its own line
    r'[ \t]*[A-Za-z_][^;{}#\n]*\([^;{}()]*\)[ \t]*\n)'
    r'(?P<decls>(?:[ \t]*[A-Za-z_][^;{}#\n]*;[ \t]*(?:/\*[^\n]*?\*/)?[ \t]*\n)+)'
    r'(?=(?:[ \t]*\n)*[ \t]*\{)', re.M)
HEAD_ONE_LINE = re.compile(  # clang-format output: "name(a, b)" then decls
    r'^(?P<head>[A-Za-z_]\w*\([^;{}()]*\)[ \t]*\n)'
    r'(?P<decls>(?:[ \t]*[A-Za-z_][^;{}#\n]*;[ \t]*(?:/\*[^\n]*?\*/)?[ \t]*\n)+)'
    r'(?=(?:[ \t]*\n)*\{)', re.M)

KEYWORDS = re.compile(r'\b(' + '|'.join(HIDDEN) + r')\b')

def hide(m):
    return KEYWORDS.sub(lambda k: MARK + k.group(1), m.group('head') + m.group('decls'))

def indent_decls(m):
    decls = ''.join('    ' + l.lstrip() + '\n' for l in m.group('decls').splitlines())
    return m.group('head') + decls

def format_file(path):
    src = open(path, encoding='latin-1').read()
    if MARK in src:
        sys.exit(f'{path}: already contains {MARK}')
    tmp = KNR.sub(hide, src)
    out = subprocess.run(['clang-format', '--assume-filename=' + path], input=tmp,
                         capture_output=True, text=True, encoding='latin-1', check=True).stdout
    out = re.sub(MARK + r'(' + '|'.join(HIDDEN) + r')\b', r'\1', out)
    out = HEAD_ONE_LINE.sub(indent_decls, out)
    if out != src:
        open(path, 'w', encoding='latin-1').write(out)

for p in sys.argv[1:]:
    format_file(p)
