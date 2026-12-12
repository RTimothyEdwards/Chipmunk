#!/usr/bin/env python3
"""Compare the compiled code of two source trees, function by function.

Usage: codegen-asm.py OLDTREE NEWTREE [FUNCTION...]

Unlike codegen-check.sh this compares optimized assembly with every
constant replaced by its value, so it is not disturbed by functions,
variables or strings that were added or removed elsewhere in a file.
Lists the functions that differ; for each FUNCTION named, also shows how.
"""
import re,subprocess,sys,glob,os
from concurrent.futures import ThreadPoolExecutor
A,B=sys.argv[1:3]; show=sys.argv[3:]
FL='-O2 -w -S -o - -fno-inline -fno-ipa-sra -fno-ipa-cp -fno-ipa-ra -fno-ipa-icf -fno-ipa-pure-const -fno-ipa-modref -fno-reorder-functions -fno-partial-inlining -fno-asynchronous-unwind-tables -fno-section-anchors -fno-common'.split()
def funcs(root,f):
    r=subprocess.run(['gcc',*FL,'-Isrc','-Isrc/psys','-DLOGLIB="L"','-DCHIPLIB="L"','-DLOCAL_INIT=_local_p2c_init',f],capture_output=True,text=True,errors='replace',cwd=root)
    L=r.stdout.split('\n'); lc={}; out={}; cur=None
    for i,l in enumerate(L):
        m=re.match(r'(\.LC\d+|\.L\d+|[\w.]+):$',l)
        if m:
            c=[]; 
            for q in L[i+1:i+400]:
                if re.match(r'\s*\.(string|ascii|long|quad|value|byte|zero)\b',q): c.append(q.strip())
                elif q.strip().startswith('.') and not q.startswith('.L') : 
                    if c: break
                    if not re.match(r'\s*\.(align|size|type)',q): break
                else: break
            if c and m.group(1).startswith('.L'): lc[m.group(1)]=';'.join(c)
    for l in L:
        m=re.match(r'\s*\.type\s+([\w.]+), @function',l)
        if m: cur=m.group(1); out[cur]=[]; continue
        if cur and re.match(r'\s*\.size\s+'+re.escape(cur)+',',l): cur=None; continue
        if cur is not None and not re.match(r'\s*\.(section|text|p2align|align|loc|cfi)|\s*$',l): out[cur].append(l.strip())
    for k,b in out.items():
        n={}
        def lab(m):
            x=m.group(0)
            if x in lc and not re.search(r'\.L\d',lc[x]): return '{'+lc[x]+'}'
            return n.setdefault(x,f'L{len(n)}')
        out[k]=[re.sub(r'\b(\w+)\.\d+\b',r'\1.N',re.sub(r'\.LC?\d+',lab,l)) for l in b]
    return out
fs=[f[len(B)+1:] for f in glob.glob(B+'/src/**/*.c',recursive=True) if os.path.exists(A+f[len(B):])]
tot=same=0;gone=0
with ThreadPoolExecutor(8) as ex: R=list(ex.map(lambda f:(f,funcs(A,f),funcs(B,f)),sorted(fs)))
for f,a,b in R:
    d=[k for k in b if k in a and a[k]!=b[k]]; new=[k for k in b if k not in a]; gone+=len([k for k in a if k not in b]); tot+=len(b); same+=len(b)-len(d)-len(new)
    if d or new: print(f,'DIFF',d,'NEW' if new else '',new or '')
    for k in d:
        if k in show:
            import difflib; print('\n'.join(list(difflib.unified_diff(a[k],b[k],lineterm='',n=1))[:40]))
print('functions',tot,'identical',same,'removed',gone)
