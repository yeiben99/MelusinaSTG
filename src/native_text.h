#pragma once
// The translated lines never replace executable bytes, timing markers or
// input data. Key them to the EX-DOS strings in each loaded overlay.
namespace lang {
struct Scene {Overlay which;U address;int count;S paragraph;};
constexpr Scene scenes[]={
#include "../i18n/native.inc"
};
std::map<U,S> lines;
using Bitmap=std::array<uint8_t,63*16>;
std::map<U,Bitmap> ending;
int prepared=-1;
Overlay preparedFor=Game;
void prepare(){
 if(prepared==index&&preparedFor==overlay)return;
 lines.clear();ending.clear();prepared=index;preparedFor=overlay;
 for(auto& scene:scenes){
  if(overlay!=scene.which)continue;
  auto s=get(scene.paragraph);
  int width=std::max(12,units(s)/scene.count);
  auto rows=wrap(s,width);
  while(int(rows.size())>scene.count)rows=wrap(s,width+=6);
  U a=scene.address;
  for(int row=0;row<scene.count;++row){
   auto line=row<int(rows.size())?rows[row]:S{};
   if(overlay==Ending){
    auto& bitmap=ending[a];
    paint(line,8,0,488,16,[&](int x,int y){bitmap[y*63+x/8]|=128>>(x%8);},true,24,true);
    a+=64;
   }else{
    lines[a]=line;
    while(m[a])++a;
    ++a;
   }
  }
 }
}
// The ending uses 8- and 16-dot ROM calls in the same 63-byte line.
// Supply the corresponding slice of the translated line to the original
// shadow, scrolling and palette routines, without changing its byte count.
U endGlyph(U cursor,U code,U fallback){
 if(!index||overlay!=Ending||cursor<0x39039||cursor>0x3b13c)return fallback;
 prepare();
 auto it=ending.lower_bound(cursor);if(it==ending.begin())return fallback;
 --it;
 int n=code<256?1:2;
 int col=int(cursor-it->first)-n;
 if(col<0||col+n>63)return fallback;
 constexpr U scratch=0x2ffc00;
 for(int y=0;y<16;y++)memcpy(m+scratch+n*y,it->second.data()+y*63+col,n);
 return scratch;
}
struct Stamp{
 int x,y,columns;
 U addr,hash;
 int color;
 std::string text;
};
std::vector<Stamp> written;
U fingerprint(const Stamp& b,int* palette=nullptr){
 U result=0;
 for(int j=0;j<8;j++)for(int i=0;i<b.columns;i++){
  int a=0xe00000+((b.y+j)&1023)*128+((b.x+i)&127);
  for(int plane=0;plane<4;++plane){
   B bits=m[a+plane*0x20000];
   result=result*31+bits;
   if(palette&&bits)*palette|=1<<plane;
  }
 }
 return result;
}
std::string plain(S s){
 std::string out;
 for(char ch:s)if(ch!=' '||(!out.empty()&&out.back()!=' '))out+=ch;
 if(!out.empty()&&out.back()==' ')out.pop_back();
 return out;
}
std::string translateNative(S raw){
 auto key=plain(raw);
 if(get(key)!=key)return tr(key);
 if(key=="THE NAIOUS")return "NAIOUS";
 if(key=="THE ASTER WAS A TRAP!")return tr(key);
 std::string result;
 for(size_t i=0;i<key.size();){
  int n=int(key.size()-i);
  while(n>0){
   auto part=S(key).substr(i,n);
   if(get(part)!=part&&(i+n==key.size()||!std::isalpha(B(key[i+n])))&&(!i||!std::isalpha(B(key[i-1])))){
    result+=get(part);break;
   }
   --n;
  }
  if(n)i+=n;else result+=key[i++];
 }
 return result;
}
// Observe the return from EX-DOS print after it restored A1. A line
// remains valid only while its original pixels still occupy the text page.
void stamped(){
 U a=reg[9]&0xffffff;
 if(!((overlay==Game&&((a>=0x3f6b4&&a<0x3f748)||(a>=0x5d380&&a<0x5fee0)||a==0x38ba4||a==0x38bb3))||
      (overlay==Opening&&a>=0x46bfe&&a<0x47c00)))return;
 prepare();
 std::string raw;
 for(U p=a;m[p]&&p<a+100;++p){
  if(m[p]==1){++p;continue;}
  if(m[p]<32||m[p]>=127)return;
  raw+=char(m[p]);
 }
 int n=int(raw.size());
 if(!n||n>64)return;
 int x=(rw(0x7cb0)-n)&127,y=rw(0x7cb2);
 if(x+n>=128)y=(y-8)&1023;
 std::erase_if(written,[&](const Stamp& b){return b.x==x&&b.y==y;});
 auto it=lines.find(a);
 auto text=it!=lines.end()?std::string(it->second):translateNative(raw);
 if(it==lines.end()&&(text.empty()||text==plain(raw)))return;
 Stamp b{x,y,n,a,0,0,std::move(text)};
 b.hash=fingerprint(b,&b.color);
 if(b.hash)written.push_back(std::move(b));
}
// Preserve the original scanline spacing when only the text resolution increases.
bool doubled=false;
void expand(U* screen,int& width,int& height){
 int sx=512/width,sy=512/height;
 doubled=sy==2;
 for(int j=511;j>=0;--j)for(int i=511;i>=0;--i)screen[j*512+i]=screen[j/sy*width+i/sx];
 width=height=512;
}
void composite(U* screen,int& width,int& height){
 if(!index||written.empty()||!(m[0xe82601]&32))return;
 std::erase_if(written,[](const Stamp& b){return fingerprint(b)!=b.hash;});
 if(written.empty())return;
 // Present 8-scanline messages at twice their vertical resolution so
 // the twelve-dot Japanese, Chinese and Korean glyphs remain distinct.
 int sx=512/width,sy=512/height;
 expand(screen,width,height);
 for(auto& b:written){
  int x=((b.x*8-rw(0xe80014))&1023)*sx;
  int y=((b.y-rw(0xe80016))&1023)*sy;
  if(x>=512||y>=512)continue;
  int w=std::min(b.columns*8*sx,512-x),h=std::min(8*sy,512-y);
  auto rgb16=rw(0xe82200+2*b.color);
  auto ch=[&](int n){return (((rgb16>>n)&31)*2+(rgb16&1))*255/63;};
  U color=ch(6)<<16|ch(11)<<8|ch(1);
  for(int r=y;r<y+h;r++)std::fill_n(screen+r*512+x,w,0u);
  paint(b.text,x,y,w,h,[&](int i,int j){if(i<x+w)screen[j*512+i]=color;},false,sx==1?16:24,lines.count(b.addr)!=0&&h>=16);
 }
}
}

