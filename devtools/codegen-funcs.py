#!/usr/bin/env python3
"""List the functions whose generated code differs between two builds.

Usage: codegen-funcs.py REFDIR NEWDIR      (directories with *.o files,
       e.g. from "devtools/codegen-check.sh -k")

Each function's disassembly is compared with addresses, raw bytes and
relocation offsets removed, so code that merely moved is not reported.
"""
import os, re, subprocess, sys

def functions(obj):
    out = subprocess.run(['objdump', '-d', '-r', '--no-show-raw-insn', obj],
                         capture_output=True, text=True).stdout
    funcs, name = {}, None
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', line)
        if m:
            name = m.group(1); funcs[name] = []; continue
        if name is None or not line.strip():
            continue
        line = re.sub(r'^\s*[0-9a-f]+:\s*', '', line)                 # address
        line = re.sub(r'\b[0-9a-f]+ <', '<', line)                     # branch targets
        line = re.sub(r'<([^>+]+)\+0x[0-9a-f]+>', r'<\1>', line)       # offsets within functions
        line = re.sub(r'^R_X86_64_\w+\s+', 'reloc ', line)
        funcs[name].append(' '.join(line.split()))
    # Before calling an unprototyped (or variadic) function, x86-64 code
    # loads %al with the number of vector registers used; with a prototype
    # that load is unnecessary.  %eax is never an argument register, so a
    # constant load into it directly before a call only serves this purpose.
    for n, ins in funcs.items():
        funcs[n] = [l for i, l in enumerate(ins)
                    if not (re.fullmatch(r'mov \$0x[0-9a-f]+,%eax', l)
                            and i + 1 < len(ins) and ins[i + 1].startswith('call'))]
    return funcs

def objects(top):
    return sorted(os.path.relpath(os.path.join(d, f), top)
                  for d, _, fs in os.walk(top) for f in fs if f.endswith('.o'))

ref, new = sys.argv[1], sys.argv[2]
total = 0
for o in objects(ref):
    if not os.path.exists(os.path.join(new, o)): continue
    a, b = functions(os.path.join(ref, o)), functions(os.path.join(new, o))
    diff = sorted(n for n in set(a) | set(b) if a.get(n) != b.get(n))
    if diff:
        total += len(diff)
        print(f'{o}: {" ".join(diff)}')
print(f'{total} functions differ')
