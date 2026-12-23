"""Pack UTF-8 catalogs and only the pixel glyphs used by this build."""
import json,re,struct,unicodedata as ud,sys
from pathlib import Path
here=Path(__file__).resolve().parent
font=here/'fonts'
def get(n):
 p=here/(n+'.json')
 return json.loads(p.read_text(encoding='utf-8-sig')) if p.exists() else {}
def norm(t):
 return ud.normalize('NFC',t.translate(str.maketrans({'\u00a0':' ','\u202f':' ','\u200b':'','\u3000':' ','−':'-','’':"'",'“':'"','”':'"','–':'-','…':'...','\r':''})))
langs=['en','ja','es','fr','it','de','zh-CN','zh-TW','ko','pt-BR']
titles=['ENGLISH','日本語','ESPAÑOL','FRANÇAIS','ITALIANO','DEUTSCH','简体中文','繁體中文','한국어','PORTUGUÊS (BR)']
def glyphs(locale):
 p=font/('fusion-pixel-12px-monospaced-'+locale+'.bdf')
 data={}
 for b in p.read_text(encoding='utf8').split('STARTCHAR ')[1:]:
  k=int(b.split('ENCODING ')[1].split()[0])
  if k<0:continue
  wide=int(b.split('DWIDTH ')[1].split()[0])
  w,h,x,y=map(int,b.split('BBX ')[1].split('\n')[0].split())
  rows=[0]*12
  for i,s in enumerate(b.split('BITMAP\n')[1].split('ENDCHAR')[0].split()):
   j=i+10-h-y
   if 0<=j<12:rows[j]=(int(s,16)<<16)>>(len(s)*4+x)&65535
  data[chr(k)]=struct.pack('<B12H',wide,*rows)
 return data
def write():
 global out
 source=get('source')
 glyphCache={}
 output=bytearray()
 def integer(n):output.extend(struct.pack('<I',n))
 def string(s):output.extend(s.encode()+b'\0')
 for code,title in zip(langs,titles):
  translations=get(code)
  if code!='en':
   translations.update(get('fixes').get(code,{}))
   missing=sorted(set(source)-set(translations)-set(get('unchanged')))
   if missing and '--preview' not in sys.argv:raise ValueError((code,missing))
  entries={s:norm(t) for s,t in translations.items() if s!=t}
  string(code);string(title);integer(len(entries))
  for s,t in entries.items():string(s);string(t)
  chars=set(''.join(entries.values())+title+''.join(chr(x) for x in range(32,127)))
  chars.discard('\n')
  script={'ja':'ja','zh-CN':'zh_hans','zh-TW':'zh_hant','ko':'ko'}.get(code,'latin')
  if script not in glyphCache:glyphCache[script]=glyphs(script)
  g=glyphCache[script]
  unknown=chars-g.keys()
  if unknown:
   print('UNSUPPORTED',code,repr(unknown))
   if '--preview' not in sys.argv:raise ValueError(code)
  integer(len(chars-unknown))
  for c in sorted(chars-unknown):integer(ord(c));output.extend(g[c])
  print(code,len(entries),len(chars))
 (here/'local.bin').write_bytes(output)
if __name__=='__main__':write()
