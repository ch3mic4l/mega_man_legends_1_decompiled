# Union config/release_milestones.yaml for an open merge: HEAD's blocks, theirs' new ids, theirs' edits to ids HEAD left alone.
import subprocess, yaml, sys
def show(r): return subprocess.run(['git','show',f'{r}:config/release_milestones.yaml'],capture_output=True,text=True,check=True).stdout
ours, theirs = show('HEAD'), show('MERGE_HEAD')
base = show(subprocess.run(['git','merge-base','HEAD','MERGE_HEAD'],capture_output=True,text=True).stdout.strip())
def blocks(t):
    L=t.split('\n'); i=L.index('milestones:'); out=[]; cur=None
    for ln in L[i+1:]:
        if ln.startswith('- id:'): cur=[ln]; out.append(cur)
        elif cur is not None: cur.append(ln)
    return L[:i+1], out
bid=lambda b: b[0].split(':',1)[1].strip()
ho,bo=blocks(ours); ht,bt=blocks(theirs); _,bb=blocks(base)
po={bid(b):b for b in bo}; pb={bid(b):b for b in bb}; pt={bid(b):b for b in bt}
def full(t): return {e['id']:e for e in yaml.safe_load(t)['milestones']}
Fo,Ft,Fb=full(ours),full(theirs),full(base)
mod_t=[i for i in pt if i in pb and Ft[i]!=Fb[i] and i in po]
both=[i for i in mod_t if Fo[i]!=Fb[i] and Fo[i]!=Ft[i]]
gone_t=[i for i in pb if i not in pt and i in po]
print('theirs modified:', mod_t, 'CONFLICTING:', both, 'theirs removed:', gone_t, 'hdr same:', ho==ht)
new=[b for b in bt if bid(b) not in po]
bo2=[pt[bid(b)] if bid(b) in mod_t and bid(b) not in both and Fo[bid(b)]!=Ft[bid(b)] else b for b in bo]
def strip(b):
    while b and b[-1]=='': b=b[:-1]
    return b
body=[]
for b in bo2+new: body+=strip(b)
text='\n'.join(ho+body)+'\n'; open('config/release_milestones.yaml','w').write(text)
ids=[e['id'] for e in yaml.safe_load(text)['milestones']]; print(len(ids),len(set(ids)),'new:',[bid(b) for b in new])
sys.exit(1 if both or gone_t or ho!=ht else 0)
