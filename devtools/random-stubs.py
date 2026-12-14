#!/usr/bin/env python3
"""random-stubs.py TREE OUTDIR -- graphics stubs for random-test.sh

Write OUTDIR/stubs.c with a replacement for every graphics (m_*) and text
window (nc_*) function that the programs in the built source tree TREE use.
Instead of drawing, each prints its name and arguments, so that the output
of two versions of a program can be compared.  The functions that give
input or a result are written by hand, in random-common.c.

OUTDIR/xstubs.c has the few X library calls that are made directly.
"""
import glob, os, re, subprocess, sys

tree, outdir = sys.argv[1:3]
psys = tree + '/src/psys'
headers = ('p2c', 'mylib', 'newcrt', 'newkbd', 'newci')
# older versions have the headers in a directory of their own
subdir = 'p2c/' if os.path.exists(psys + '/p2c/p2c.h') else ''
includes = ''.join('#include <%s%s.h>\n' % (subdir, h) for h in headers)

# written by hand in random-common.c
byhand = set('''m_waitpen m_readpen m_inkey m_inkeyn m_pollkbd m_testkey
    m_strwidth m_colormode m_init_screen m_saveclip nc_printf
    nc_fprintf nc_gets nc_fgets nc_fputs nc_puts nc_putc nc_putchar
    nc_getXY m_hitcount'''.split())

numbers = set('int long short char schar uchar boolean unsigned'.split())


def undefined():
    """Names that the objects use and do not define themselves"""
    objs = glob.glob(tree + '/src/*.o') + glob.glob(tree + '/src/analog/*.o')
    objs += [o for o in glob.glob(psys + '/*.o') if not
             re.search(r'(mylib|newcrt|newkbd)\.o$', o)]
    out = subprocess.run(['nm'] + objs, capture_output=True, text=True).stdout
    return {l.split()[1] for l in out.split('\n') if l.split()[:1] == ['U']}


def prototypes():
    return subprocess.run(['cc', '-E', '-P', '-I', psys, '-'], input=includes,
                          capture_output=True, text=True).stdout


def stub(name, result, arglist):
    args = [a.strip() for a in arglist.split(',')]
    if args in ([''], ['void']):
        args = []
    decl = []
    body = ['    printf("%s(");' % name]
    for i, a in enumerate(args):
        a = re.sub(r'(\w+)\s+\w*\s*\[.*\]$|(\w+)\[\]$',
                   lambda m: (m[1] or m[2]) + ' *', a)
        # drop the name of the parameter, if there is one
        words = re.findall(r'\w+', a)
        if len(words) > 1 and words[-1] not in numbers and words[-1] != 'const':
            a = re.sub(r'\w+$', '', a).strip()
        decl.append('%s a%d' % (a, i))
        kind = a.replace('const', '').replace(' ', '')
        if kind == 'char*':
            body.append('    printf("<%%s>,", a%d ? a%d : "");' % (i, i))
        elif name == 'm_fillpoly' and kind == 'long*':
            body.append('    for (long i = 0; i < a0; i++)')
            body.append('\tprintf("%%ld,", a%d[i]);' % i)
        elif kind == 'double':
            body.append('    printf("%%g,", a%d);' % i)
        elif set(re.findall(r'\w+', a)) <= numbers and '*' not in a:
            body.append('    printf("%%ld,", (long)a%d);' % i)
        # addresses are not the same in two programs: do not print them
    body.append('    printf(")\\n");')
    body.append('    drawn("%s");' % name)
    if result != 'void':
        body.append('    return 0;')
    return '#undef %s\n%s\n%s(%s)\n{\n%s\n}\n' % (
        name, result, name, ', '.join(decl) or 'void', '\n'.join(body))


text = prototypes()
used = undefined()
with open(outdir + '/stubs.c', 'w') as f:
    f.write(includes)
    f.write('#undef printf\n#undef putchar\n')
    f.write('#ifdef QUIET\n#define printf(...) 0\n#endif\n')
    f.write('extern void drawn(const char *name);\n\n')
    for name in sorted(used - byhand):
        m = re.search(r'extern\s+([\w \*]+?)\b%s\s*\(([^;]*)\);' % name, text)
        if re.match(r'(m|nc)_', name) and m:
            s = stub(name, m[1].strip(), m[2])
            if name == 'nc_putChars':   # this string has no terminator
                s = s.replace('printf("<%s>,", a3 ? a3 : "")',
                              'printf("<%.*s>,", (int)a2, a3)')
            f.write(s + '\n')
with open(outdir + '/xstubs.c', 'w') as f:
    for name in ('XRebindKeysym', 'XFlush', 'XSync'):
        f.write('int %s() { return 0; }\n' % name)
    f.write('unsigned long XStringToKeysym() { return 1; }\n')
