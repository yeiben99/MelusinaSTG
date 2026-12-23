#pragma once
#include "core.h"
constexpr int W=512,H=512;
U pixels[W*H];
int width,height,scrollX[256][4],tileX[256];
enum class GameSide {Left,Right,Off};
GameSide gameSide=GameSide::Left;
bool centered(){return gameSide==GameSide::Off;}
static U rgb(U col){
 auto ch=[&](int n){return (((col>>n)&31)*2+(col&1))*255/63;};
 return ch(6)<<16|ch(11)<<8|ch(1);
}
inline int pattern(int t,int x,int y,int size){
 if(t&0x4000)x=size-1-x;if(t&0x8000)y=size-1-y;
 int pos=(t&255)*(size==8?32:128)+4*y+(x&7)/2+(x&8?64:0);
 int i=m[0xeb8000+pos]>>(x%2?0:4)&15;
 return i?i+(t>>4&240):0;
}
int hudMode=0,mapZoom=4,backgroundOpacity=100;
void setGameSide(GameSide side);
void cycleSide(int delta=1){setGameSide(GameSide((int(gameSide)+delta+3)%3));}
void cycleHud(int delta=1){if(!centered())hudMode=(hudMode+delta+3)%3;}
bool gameplay(){
 return overlay==Game&&(m[0xe82601]&64)&&m[0xe82500]==0x12&&rw(0x381c2)<7;
}
bool outsideHud(){return !movies::playing()&&!centered()&&hudMode!=0&&gameplay()&&(m[0xe82601]&32);}
B hudPixels[256*32];
inline int tilePixel(int x,int y,int size,int bg){
 int bx=(x+tileX[y&255])&(size*64-1),by=(y+rw(0xeb0802))&(size*64-1);
 int tile=rw((bg&6?0xebe000:0xebc000)+2*(by/size*64+bx/size));
 return pattern(tile,bx%size,by%size,size);
}
inline uint16_t terrainColor(const U* source,int x,int y){
 int r=0,g=0,b=0;
 for(int j=0;j<4;j++)for(int i=0;i<4;i++){
  U c=source[(y+j)*width+x+i];
  r+=c>>16;g+=(c>>8)&255;b+=c&255;
 }
 return std::max(1,(r/128<<11)|(g/64<<5)|(b/128));
}
// The scene, offline map and live radar share the same plane priority,
// per-line scroll and solid tile lookup. Sprites and HUD are optional.
struct VideoPlanes {
 int c=m[0xe82601],pri=m[0xe82500],bg=m[0xeb0809],size=(m[0xeb0811]&3)?16:8;
 U colors[512],dimmed[256];
 collision::Terrain secondary{true};
 bool dim,mixed;
 explicit VideoPlanes(int opacity):dim(opacity<100),mixed(dim&&secondary.enabled()){
  for(int i=0;i<512;i++)colors[i]=rgb(rw(0xe82000+2*i));
  // All graphics pages (two 8-bit or four 4-bit planes) share a palette.
  // Attenuate once, before compositing the ship, tile layer and text.
  if(dim){
   int gain=opacity*256/100;
   for(int i=0;i<256;i++){
    U v=colors[i];
    dimmed[i]=(((v&0xff00ff)*gain>>8)&0xff00ff)|(((v&0xff00)*gain>>8)&0xff00);
   }
  }
 }
 inline U pixel(int x,int y,int terrainY=0,int s=0,int txt=0)const{
  int g=0;
  if((c&64)&&(bg&1)&&s<0x300){
   int v=tilePixel(x,y+terrainY,size,bg);if(v)s=v;
  }
  s&=255;
  bool solid=false;
  for(int i=0;i<4&&!g;++i)if(c&(1<<i)){
   int l=(m[0xe82501]>>(2*i))&3;
   int sx=(x+scrollX[y&255][l])&511,sy=(y+terrainY+rw(0xe8001a+4*l))&511;
   int a=0xc00000+sy*1024+sx*2;
   if(m[0xe82401]==1){if(i&1)continue;g=m[a+1+0x80000*(l/2)];}
   else g=m[a+1+0x80000*l]&15;
   if(mixed&&l==0&&g)solid=secondary.materialAt(sx,sy)!=0;
  }
  U col=dim&&!solid?dimmed[g]:colors[g];int best=g?pri&3:4;
  if(s&&(pri>>4&3)<=best){best=pri>>4&3;col=colors[256+s];}
  if(txt&&(pri>>2&3)<=best)col=colors[256+txt];
  return col;
 }
};
constexpr int radarOpacity(int stage){return stage==2?10:30;}
void draw(bool terrain=false,int terrainY=0){
 bool separate=!terrain&&outsideHud();
 int mode=m[0xe80029],c=m[0xe82601];
 width=(mode&3)?512:256;height=(mode&4)?512:256;
 VideoPlanes planes(terrain||(!movies::playing()&&gameplay()&&(c&32))?backgroundOpacity:100);
 int sp[256][256]={};
 if(!terrain&&(c&64))for(int j=127;j>=0;--j){
  int a=0xeb0000+8*j,p=m[a+7]&3;if(!p)continue;
  int sx=(rw(a)&1023)-16,sy=(rw(a+2)&1023)-16,t=rw(a+4);
  for(int y=std::max(0,-sy);y<16&&y+sy<256;y++)for(int x=std::max(0,-sx);x<16&&x+sx<256;x++){
   int i=pattern(t,x,y,16);if(i)sp[sy+y][sx+x]=(p<<8)|i;
  }
 }
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
  int txt=0;
  if(!terrain&&(c&32)){
   int tx=(x+rw(0xe80014))&1023,ty=(y+rw(0xe80016))&1023;
   int a=0xe00000+ty*128+tx/8;
   for(int i=0;i<4;i++)txt|=((m[a+0x20000*i]>>(7-tx%8))&1)<<i;
  }
  if(separate&&x<256&&(y<12||(y>=238&&y<254))){
   hudPixels[(y<12?y:16+y-238)*256+x]=txt;txt=0;
  }
  pixels[y*width+x]=planes.pixel(x,y,terrainY,x<256&&y<256?sp[y][x]:0,txt);
 }
 if(!terrain){lang::doubled=false;lang::composite(pixels,width,height);}
}
