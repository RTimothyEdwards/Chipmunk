#!/usr/bin/env python3
"""Compare object files from two builds (see codegen-check.sh).

Usage: codegen-compare.py REFDIR NEWDIR

For each object file, the contents of the code and data sections and the
relocations (offset, type) must be identical.  Relocation targets (symbol
names) may differ only by a consistent renaming: each old name maps to
exactly one new name everywhere, the old name no longer exists in the new
build, and the new name did not exist in the reference build.  Anything
else -- such as a call redirected to a different, existing function -- is
reported as a difference.
"""
import os, re, subprocess, sys
from collections import defaultdict

SECTIONS = ['.text', '.data', '.rodata', '.rodata.str1.1', '.rodata.str1.8',
            '.rodata.cst8', '.rodata.cst16', '.bss']

def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True).stdout

def contents(obj):
    args = ['objdump', '-s']
    for s in SECTIONS:
        args += ['-j', s]
    return run(*args, obj).splitlines()[3:]

def relocs(obj):
    out = []
    for line in run('objdump', '-r', obj).splitlines():
        f = line.split()
        if len(f) == 3 and re.fullmatch(r'[0-9a-f]+', f[0]):
            out.append((f[0], f[1], f[2]))
        elif line.startswith('RELOCATION RECORDS'):
            out.append(('section', line, ''))
    return out

def symbols(objs):
    """All symbol names defined or referenced anywhere in a build."""
    names = set()
    for o in objs:
        for line in run('nm', o).splitlines():
            names.add(line.split()[-1])
    return names

def objects(top):
    return sorted(os.path.relpath(os.path.join(d, f), top)
                  for d, _, fs in os.walk(top) for f in fs if f.endswith('.o'))

def base(target):
    # "fclose-0x0000000000000004" -> "fclose"; ".rodata+0x10" -> ".rodata"
    return re.split(r'[-+]0x', target)[0]

def main(ref, new):
    status = 0
    ref_objs, new_objs = objects(ref), objects(new)
    for o in sorted(set(new_objs) - set(ref_objs)):
        print('NEW object (no reference):', o)
    renames = defaultdict(set)
    for o in ref_objs:
        a, b = os.path.join(ref, o), os.path.join(new, o)
        if not os.path.exists(b):
            print('MISSING in new build:', o); status = 1; continue
        ra, rb = relocs(a), relocs(b)
        if contents(a) != contents(b) or [r[:2] for r in ra] != [r[:2] for r in rb]:
            print('CODE DIFFERS:', o); status = 1; continue
        for (_, _, ta), (_, _, tb) in zip(ra, rb):
            if ta != tb:
                if re.split(r'[-+]0x', ta)[1:] != re.split(r'[-+]0x', tb)[1:]:
                    print(f'CODE DIFFERS: {o} (relocation {ta} -> {tb})'); status = 1
                renames[base(ta)].add((base(tb), o))
    if renames:
        ref_syms = symbols(os.path.join(ref, o) for o in ref_objs)
        new_syms = symbols(os.path.join(new, o) for o in new_objs)
        for old in sorted(renames):
            targets = {t for t, _ in renames[old]}
            where = sorted({o for _, o in renames[old]})
            bad = []
            if len(targets) > 1:
                bad.append('renamed inconsistently')
            if old in new_syms:
                bad.append(f'"{old}" is still used in the new build')
            for t in targets:
                if t in ref_syms:
                    bad.append(f'"{t}" already existed in the reference build')
            if bad:
                print(f'CODE DIFFERS: reference to {old} -> {", ".join(sorted(targets))} '
                      f'in {", ".join(where)}: {"; ".join(bad)}')
                status = 1
            else:
                print(f'renamed: {old} -> {", ".join(sorted(targets))}')
    return status

if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2]))
