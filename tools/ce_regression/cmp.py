import sys,os,re,glob
from PIL import Image, ImageChops
A,B=sys.argv[1],sys.argv[2]  # labels
base=os.environ.get('RUNS', os.getcwd())
def timing(log):
    t=[];r=[]
    for l in open(log,errors='replace'):
        m=re.search(r'frame-timing: game tick (\d+).*?\| ticks [\d.]+ ms/frame ([\d.]+) ms/tick \| render ([\d.]+)',l)
        if m and int(m.group(1))>300: t.append(float(m.group(2))); r.append(float(m.group(3)))
    return (sum(t)/len(t) if t else 0, sum(r)/len(r) if r else 0, len(t))
def errs(log):
    out=[]
    for l in open(log,errors='replace'):
        if re.search(r'assert|EXCEPTION|error|warning|fail|missing|could not|couldn\'t|sound',l,re.I) and 'frame-timing' not in l:
            out.append(re.sub(r'\d+','#',l.strip())[:140])
    return out
for d in sorted(glob.glob(f'{base}/{A}-*')):
    sc=d[len(f'{base}/{A}-'):]; e=f'{base}/{B}-{sc}'
    if not os.path.isdir(e): continue
    ta=timing(d+'/run.log'); tb=timing(e+'/run.log')
    print(f'== {sc}: tick {ta[0]:.2f}->{tb[0]:.2f} ms  render {ta[1]:.2f}->{tb[1]:.2f} ms  (n {ta[2]}/{tb[2]})')
    for s in sorted(os.listdir(d+'/shots')):
        p=e+'/shots/'+s
        if not os.path.exists(p): print('   shot',s,'MISSING in',B); continue
        a=Image.open(d+'/shots/'+s).convert('RGB'); b=Image.open(p).convert('RGB')
        if a.size!=b.size: print('   shot',s,'size',a.size,b.size); continue
        df=ImageChops.difference(a,b).convert('L'); h=df.histogram(); n=sum(h)
        big=sum(h[40:])/n*100; mean=sum(i*c for i,c in enumerate(h))/n
        print(f'   shot {s}: mean diff {mean:.2f}, >40: {big:.1f}%')
    for s in sorted(os.listdir(e+'/shots')):
        if not os.path.exists(d+'/shots/'+s): print('   shot',s,'only in',B)
    ea=set(errs(d+'/run.log')); eb=set(errs(e+'/run.log'))
    for x in sorted(eb-ea)[:25]: print('   +',x)
    for x in sorted(ea-eb)[:10]: print('   -',x)
