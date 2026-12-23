from pathlib import Path
import ast,json,re,struct,unicodedata as ud
p=Path(__file__).parent
a=ast.parse((p.parent/'prepare.py').read_text(encoding='utf-8-sig'))
def entry(off,s,kind):
 t=' '.join(s.replace('|',' ').split())
 return '{'+kind+','+hex(off)+','+str(s.count('|')+1)+','+json.dumps(t)+'},\n'
output=''
for e in ast.walk(a):
 if isinstance(e,ast.Dict) and any(getattr(k,'value',0)==0x25408 for k in e.keys):
  for off,s in ast.literal_eval(e).items():output+=entry(off+0x38000,s,'Game')
 if isinstance(e,ast.Call) and getattr(e.func,'id','')=='lines' and getattr(e.args[1],'value',0)==0x786e:
  output+=entry(0x40000+0x786e-28,e.args[2].value,'Opening')
 if isinstance(e,ast.Assign) and getattr(e.targets[0],'id',None)=='groups':
  for off,t in zip([0x1055,0x11d5,0x1395,0x14d5,0x1615],ast.literal_eval(e.value),strict=True):output+=entry(0x38000+off-28,t,'Ending')
f=open(p.parent.parent/'PC/Naious.dat','rb')
while s:=f.read(13):
 d,n,l=struct.unpack('<B8sI',s);v=f.read(l)
 if n.strip(b'\0')==b'ENDING':break
for m in re.finditer(rb'[^\x00]{63}',v[0x1a98:0x3118]):
 off=m.start()+0x1a98
 if off in [0x1b98,0x1f58,0x2158,0x2318,0x2458,0x2598] or 0x28d8<=off<=0x2d98:continue
 t=ud.normalize('NFKC',m[0].decode('cp932')).strip()
 if t:output+=entry(0x38000+off-28,t,'Ending')
(p/'native.inc').write_text(output,encoding='utf8')

