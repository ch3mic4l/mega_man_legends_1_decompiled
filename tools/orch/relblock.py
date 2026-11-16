#!/usr/bin/env python3
"""Block merge of config/release_milestones.yaml (orchestrator 2026-11-13): result = HEAD's entries, minus the ones THEIRS removed
since BASE, with THEIRS' changed blocks, plus THEIRS' added blocks after their predecessor. A line merge had twice brought back
entries master retired. Exit 1 when both sides changed one entry (the orchestrator merges it). Usage: relblock.py BASE THEIRS OURS"""
import subprocess, sys
P='config/release_milestones.yaml'
def show(r): return subprocess.run(['git','show',f'{r}:{P}'],capture_output=True,text=True,check=True).stdout
def blocks(t):
    L=t.splitlines(keepends=True); S=[i for i,l in enumerate(L) if l.startswith('- id: ')]
    return ''.join(L[:S[0]]), [(L[s].split()[2], ''.join(L[s:(S[k+1] if k+1<len(S) else len(L))])) for k,s in enumerate(S)]
base,theirs,ours=sys.argv[1:4]
_,b=blocks(show(base)); _,t=blocks(show(theirs)); hh,h=blocks(show(ours))
bd,td,hd=dict(b),dict(t),dict(h)
changed={i for i in td if i in bd and td[i]!=bd[i]}
added=[i for i,_ in t if i not in bd]; removed={i for i in bd if i not in td}
ours_removed={i for i in bd if i not in hd}
conf=[i for i in changed if i in hd and hd[i]!=bd[i]]
print('theirs changed',len(changed),'added',len(added),'removed',sorted(removed),file=sys.stderr)
print("BOTH CHANGED",conf,file=sys.stderr)
if conf: sys.exit(1)
print('theirs changed but ours removed',sorted(changed&ours_removed),file=sys.stderr)
res=[[i,(td[i] if i in changed and i not in conf else x)] for i,x in h if i not in removed]
order=[i for i,_ in t]
for i in added:
    k=order.index(i); prev=None
    for j in reversed(order[:k]):
        if any(r[0]==j for r in res): prev=j; break
    pos=0 if prev is None else [r[0] for r in res].index(prev)+1
    res.insert(pos,[i,td[i]])
open(P,'w').write(hh+''.join(x for _,x in res))
print('wrote',len(res),'entries',file=sys.stderr)
