import json,sys,collections
q=[json.loads(l) for l in open(sys.argv[1],encoding='utf-8')]
s=[json.loads(l) for l in open(sys.argv[2],encoding='utf-8')]
print("lines",len(q),len(s))
def norm(v):
    if isinstance(v,float): return round(v,9)
    if isinstance(v,list): return [norm(x) for x in v]
    if isinstance(v,dict): return {k:norm(x) for k,x in v.items()}
    return v
d=collections.Counter(); sm={}
for a,b in zip(q,s):
    a,b=norm(a),norm(b)
    if a==b: continue
    for k in a:
        if k=='embedded' and k in b:
            for kk in a[k]:
                if a[k][kk]!=b[k].get(kk): d['embedded.'+kk]+=1; sm.setdefault('embedded.'+kk,(a['src'],a[k][kk],b[k].get(kk)))
        elif a[k]!=b.get(k): d[k]+=1; sm.setdefault(k,(a['src'],a[k],b.get(k)))
print(dict(d))
for k,(src,x,y) in sm.items(): print(' -',k,'|',src,'| qt:',json.dumps(x,ensure_ascii=False)[:120],'| sillage:',json.dumps(y,ensure_ascii=False)[:120])
print('IDENTICAL' if not d else 'DIFFERENT')
