from pathlib import Path
import struct,hashlib,re,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(Path(__file__).resolve().parent/'i18n'))
from pack import glyphs
def files(d):
 out={}
 for i in range(0x2010,0x2c00,16):
  name,n,x,y=struct.unpack_from('>8sIHH',d,i)
  if not name[0]:break
  out[name.rstrip(b'\0').decode('cp932')]=d[x*1024:x*1024+n]
 return out
def revise(v,old,new):
 old=old.encode('cp932');new=new.encode()
 assert old in v and len(new)<=len(old),(old,new)
 v[:]=v.replace(old,new.ljust(len(old)))
def lines(v,at,script):
 for row in script.split('|'):
  end=v.index(0,at)
  old=v[at:end]
  colors=re.findall(b'\x01.',old)
  assert len(old)-2*len(colors)==36 and len(row)<=36,(hex(at),row,old)
  # Preserve color commands, the fixed stride and all branch targets.
  dest=iter(row.ljust(36).encode())
  v[at:end]=re.sub(rb'\x01.|.',lambda m:m[0] if len(m[0])==2 else bytes([next(dest)]),bytes(old),flags=re.S)
  at=end+1
def localize(k,v):
 if k=='TEST':
  for a,b in [('Nutral','Normal'),('Secand','Second'),('Speed  ','SPEED  '),('LEFT   ','LIVES  '),('THE TOTAL HIGHT','HEIGHT'),('THE TOTAL LENGTH','LENGTH'),('THE TOTAL WIDTH','WIDTH'),('THE FIREPOWER','FIREPOWER'),('THE EFFICIENCY OF THE ASTER','   ASTER SPECIFICATIONS'),('THE EFFICIENCY OF THE ZEPHYR','   ZEPHYR SPECIFICATIONS'),('CONTEMPLATION OF ATTACK THE NAIOUS','      NAIOUS ATTACK OPTIONS'),('A WAY           SUCCESS.R','PLAN         SUCCESS RATE'),('AN ATTACK BY FRONT','FRONTAL ASSAULT'),('AN ATTACK BY SIDE','FLANK ATTACK'),('AN ATTACK THE TRUNCK','STRIKE THE CORE'),('A RAID THE INTERIOR','INFILTRATE NAIOUS'),('A CALCULATE VELOCITY','PROCESSING SPEED'),('A MEMORY CAPACITY','MEMORY CAPACITY'),('A INFORMATION VALUE','DATA VOLUME'),('A CULTURE LEVEL','CULTURE LEVEL'),('AN ACCOUNT OF THE NAIOUS CONDITIONS','       NAIOUS SYSTEM STATUS'),('MAIN FLAME GATE OPEN','MAINFRAME GATE OPEN')]:
   revise(v,a,b)
  for off,s in {
  0x25408:" OUR FIRST MISSION IS TO RETAKE THE|MELUSINA, THE FIRST SPACE COLONY|BUILT IN ORBIT AROUND THE PLANET|JUPITER.",
  0x25519:" IN 2073, HUMANITY BEGAN DEVELOPING|JUPITER. THE FIRST STEP WAS TO FIND|A SOURCE OF LIGHT AND HEAT. THE PLAN|WAS TO TURN THE GIANT PLANET INTO|A DIM STAR, A SECOND SUN. THE IDEA|CAME FROM DR. BRONKS, WHO FIRST|PROPOSED IT IN 2063.| MELUSINA WAS COMPLETED IN 2075.|THE FIRST SETTLERS ARRIVED ONE YEAR|LATER.",
  0x25714:" NOW WE FEAR THAT EVERYONE IN THE|COLONY MAY BE DEAD. REPORTS BLAME|AN UPRISING LED BY THE GUARDIAN|BIGEYE. DESIGNED TO PROTECT THE|COLONY, IT WAS MODELED ON NALBORN,|A NATIVE LIFE FORM.",
  0x25d47:" THE ASTER, A MOBILE BASE ROAMING|THE SOLAR SYSTEM, IS CLOSING IN!",
  0x25dbc:" IT APPEARS TO BE HEADING FOR PLUTO.|WE CANNOT REACH IT THROUGH THE|COMPUTER NETWORK. WE HAVE NO CHOICE|BUT TO DESTROY IT.",
  0x2626c:"       THE ASTER WAS A TRAP!",
  0x262b8:" THE ASTER HAS WARPED SPACE AROUND|US. WE ARE CAUGHT IN THE DISTORTION.|OUR BEST CHANCE IS TO HOLD COURSE,|ENTER SUBSPACE AND HEAD STRAIGHT|FOR EARTH.",
  0x26999:" PLAN 4 OFFERS THE BEST CHANCE OF|SUCCESS. WE WILL NOW DESCEND TO|EARTH AND PROCEED TO THE LOCATION|OF NAIOUS.",
  0x26dc0:" BEFORE WE CAN ENTER NAIOUS, WE MUST|CUT ITS POWER SUPPLY. OUR TARGET IS|THE SOURCE OF THAT POWER, THE|UNDERWATER REACTOR SHOWN IN THE|DIAGRAM ABOVE.",
  0x26eac:" HIT THE CENTER OF THE REACTOR TO|ACCELERATE THE CHAIN REACTION.|THE CORE WILL OVERHEAT AND THE|REACTOR WILL BREAK APART.| THE BASE IS A MAZE OF PASSAGES.|STAY ALERT.",
  0x27351:" NAIOUS TOWN WAS BUILT TO HOUSE THE|CREWS WHO CONSTRUCTED NAIOUS. THE|WORKERS ARE NOW BUILDING A SYSTEM|CALLED ZEPHYR TO SUPPORT OPERATIONS|ON THE SURFACE.",
  0x2748b:" ZEPHYR WILL SUPPORT NAIOUS AND|UNIFY THE SURFACE NETWORK. IT CAN|REASON ON ITS OWN THANKS TO A|PROCESSOR THAT USES RESONANCE|IN A NON-VON NEUMANN COMPUTING|ARCHITECTURE."}.items():lines(v,off+28,s)
 if k=='OPMAIN':
  for a,b in [('I CONSIDER YOU TO BE A RIGHT PILOT','PILOT IDENTITY CONFIRMED'),('NOW SYSTEM SET-UP & PILOT CHECK','SYSTEM SETUP AND PILOT CHECK'),('LUXEMBROUG','LUXEMBOURG'),('THE REPORT OF STRICKEN AREA','DAMAGE REPORT'),('SPECIFICATIONS OF THE NAIOUS','NAIOUS SYSTEM OVERVIEW')]:revise(v,a,b)
  lines(v,0x786e," NAIOUS IS THE HEART OF AN AMBITIOUS|PROJECT LAUNCHED IN 2120 BY THE|UNITED EARTH BUREAU. THE GOAL WAS|TO HALT POLLUTION ON EARTH AND|ENTRUST ALL ENVIRONMENTAL CONTROL|TO A NEW KIND OF COMPUTER.| AFTER YEARS OF RESEARCH, A NON-VON|NEUMANN COMPUTER WAS FINALLY READY|FOR PRACTICAL USE.| THE MAIN TOWER OF NAIOUS WAS|COMPLETED IN 2137. TODAY IT MANAGES|ENVIRONMENTAL CONDITIONS ACROSS THE|SOLAR SYSTEM THROUGH THE|SOLAR SYSTEM NETWORK. WORK IS ALSO|UNDER WAY ON A SECONDARY SYSTEM|TO SUPPORT NAIOUS.")
 if k=='ENDING':
  revise(v,'ファイルがないじゃろ！','FILE NOT FOUND!')
  import unicodedata
  off=0x1059
  groups=[" At last, Manami Katagiri|and her ASP had destroyed|Naious. The human race had|narrowly escaped total|extinction."," An analysis of the memory|crystals revealed the truth.|Naious had acted of her own|free will. She had reached|a single, devastating|conclusion."," The human race pollutes|everything it touches, both|on Earth and beyond, deep|in space."," The survivors were horrified|by the truth. They could|scarcely believe what they|had brought upon themselves."," Yet it would not be long|before humanity forgot what|had happened..."]
  # Replace text by paragraph, keeping the original line sizes and pauses.
  rows=[r for group in groups for r in group.split("|")];i=0
  for m in re.finditer(rb'[^\0]+',bytes(v[off:0x1750])):
   z=m[0]
   if z.strip(b' ') and len(z)>32:
    row=rows[i].strip();i+=1
    # Ending uses the game's full-width Latin glyphs.
    enc=''.join('　' if c==' ' else chr(ord(c)+0xfee0) for c in row).encode('cp932')
    assert len(enc)<=len(z),row
    v[off+m.start():off+m.end()]=enc.center(len(z),b' ')
  assert i==len(rows)
  credits={0x1b98:'Hiroshi Yamamoto',0x1f58:'Hiroyuki Saegusa',0x2158:'Kazunori Toyoda',0x2318:'Toshimitsu Ohira',0x2458:'Yoshiyuki Igarashi',0x2598:'Yukio Watanabe'}
  for i,name in enumerate(['Junichiro Ueno','Chieko Ueno','Junichi Horinouchi','Yuji Kurokawa','Ikuo Haruyama','Hitoshi Sakata','Kazuhiro Ishiyama','Kazumi Nishiyama','Kazuyo Saga','Akiko Nakamura','Yoshihiro Inaba','Hiroyuki Yoshikawa','Katsuya Niida','Hiroshi Maruoka','Nishimaki Chin-Chin','Kamikura Chin-Chin','Nobuyuki Suda','Yusuke Watanabe','Everyone at SIN-NET','Toshiyuki Fujiwara (SHARP)']):
   credits[0x28d8+64*i]=name
  for m in re.finditer(rb'[^\x00]{63}',bytes(v[0x1a98:0x3118])):
   off=m.start()+0x1a98
   s=credits.get(off,unicodedata.normalize("NFKC",m[0].decode("cp932")).strip())
   if not s:continue
   s=s.replace('・','').replace('Music Compose','Music Composition').replace('Music Arrange','Music Arrangement').replace('SE Work','Sound Effects').replace('Cooperration','Cooperation')
   enc=''.join('　' if c==' ' else chr(ord(c)+0xfee0) for c in s).encode('cp932')
   assert len(enc)<=63
   v[off:off+63]=enc.center(63,b' ')
if len(sys.argv)!=3:raise SystemExit('Select both X68000 disk images.')
paths=list(map(Path,sys.argv[1:]))
hashes=Path(__file__).with_name('disks.txt').read_text(encoding='ascii').splitlines()
images={}
for p in paths:
 if p.stat().st_size!=1261568:raise SystemExit('Expected a 1,261,568-byte XDF.')
 raw=p.read_bytes()
 images[hashlib.sha256(raw).hexdigest()]=raw
if set(images)!=set(hashes):raise SystemExit('Expected one supported copy of disk 0 and disk 1.')
with (root/'PC'/'Naious.dat').open('wb') as out:
 for n,digest in enumerate(hashes):
  data=images[digest]
  for k,raw in files(data).items():
   v=bytearray(raw)
   localize(k,v)
   assert len(v)==len(raw)
   out.write(struct.pack('<B8sI',n,k.encode('cp932'),len(v))+v)
 # EX-DOS uses an 8x16 or 16x16 bitmap per glyph. Build this table
 # from Fusion Pixel instead of requiring a third system ROM.
 faces=glyphs('ja')
 font=bytearray(4*65536)
 def glyph(k,char,wide):
  struct.pack_into('>I',font,4*k,0x200000+len(font))
  width,*rows=struct.unpack('<B12H',faces.get(char,faces['?']))
  stride=2 if wide else 1
  for y in range(16):
   bits=rows[y-2] if 2<=y<14 else 0
   bits >>= (16-8*stride)+(8*stride-width)//2
   font.extend(bits.to_bytes(stride,'big'))
 for c in range(32,127):glyph(c,chr(c),False)
 for i in range(3*94):
  try:
   c=bytes([0xa1+i//94,0xa1+i%94]).decode('euc_jp')
   k=int.from_bytes(c.encode('cp932'),'big')
   glyph(k,c,True)
  except UnicodeError:pass
 out.write(struct.pack('<B8sI',0,b'LATIN',len(font))+font)

