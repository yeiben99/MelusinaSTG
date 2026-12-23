#pragma once
#include <vector>
namespace collision {
enum View {Off=0,Outline=1,Filled=2};
View show=Off;
bool small=false;
constexpr U pilot=0x44fff1,enemy=0xff606c,bullet=0xffba39,shot=0x91dcff,wall=0xc298ff,option=0x86eb86;
struct Box {int x,y,w,h;U color;};
struct Probe{
 Box box;
 U slot;
 int dx,dy;
};
std::vector<Probe> checks;
int word(U a){return int16_t(rw(a));}
int panX(){return word(0x6af8c);}
int panY(){return word(0x6af90);}
int shipX(){return word(0x627ea);}
int shipY(){return word(0x627ee);}
int snap(int p,U origin){return p-((p-word(origin))&7);}
int gridX(int x){return snap(x,0x6afd4);}
int gridY(int y){return snap(y,0x6afd6);}
int cell(int x,int y){
 return (((x-word(0x6afd4)+128)>>3)&63)+(((y-word(0x6afd6)+256)<<3)&0x1fc0);
}
Box shipBox(){
 int x=shipX(),y=shipY();
 return small?Box{x,std::max(y+1,gridY(y+2)),2,2,pilot}:Box{gridX(x-3),gridY(y+2),16,8,pilot};
}
// Presentation only. A grid sample identifies the cell containing the
// point. Centre the drawn cell on that point instead of flooring it to 8.
// Keep shipBox(), cell() and the original damage checks on the real grid.
constexpr int halfCell=4;
Box visibleShip(){
 int x=shipX(),y=shipY();
 return small?Box{x,y+1,2,2,pilot}:Box{x-3-halfCell,y+2-halfCell,16,8,pilot};
}
struct Alignment{
 int dx,dy;
 U cable=0;
 int cableWidth=0;
};
Alignment enemyOffsets[256];
void beginFrame(){
 checks.clear();
 if(show)std::fill_n(enemyOffsets,256,Alignment{});
}
void observeGrid(U caller){
 // Most writers own A6. The Big Cave spawner sets up its child in A1.
 U a=caller==0x4e052?reg[9]:reg[14];
 if(a<0x692fc||a>=0x6acfc)return;
 int x=int16_t(reg[1]),y=int16_t(reg[2]);
 auto& offset=enemyOffsets[rb(a+1)];
 offset={x-gridX(x)-halfCell,y-gridY(y)-halfCell};
 // The two cables in Naious Town each share an ID with their moving end.
 if(caller==0x58d36||caller==0x58fe2){
  offset.cable=a;offset.cableWidth=caller==0x58d36?24:16;
 }
}
Box visibleEnemy(Box b,int id){
 auto offset=enemyOffsets[id];
 if(offset.cable&&b.w==offset.cableWidth){
  // Follow the line between the two current endpoints. The original grid
  // approximates the slope by jumping one column at a time.
  U a=offset.cable;
  int x1=word(a+0x2e),y1=word(a+0x30),x2=word(a+0x32),y2=word(a+0x34);
  int y=b.y+(b.h-8)/2;
  if(y1<=y&&y<y2-(b.w==16?24:8)){
   int x=x1-8+(x2-x1)*(y-y1)/(y2-y1);
   if(std::abs(x-b.x)<=12){b.x=x;return b;}
  }
 }
 b.x+=offset.dx;b.y+=offset.dy;
 return b;
}
// The two tile collision layers use different camera offsets and different
// attribute tables. Coordinates here are local to the same plane as the ship.
struct Terrain {
 U attrs,map;
 int dx,dy;
 bool second;
 explicit Terrain(bool alt):second(alt){
  int delta=alt?0xe0:0;
  attrs=rl(0x6b0ee + delta);map=rl(0x6b0f2+delta);
  dx=word(alt?0x6aee4:0x6aedc)-word(alt?0x6af94:0x6af8c);
  dy=word(alt?0x6aee8:0x6aee0)-word(alt?0x6af98:0x6af90);
 }
 bool enabled()const{return !rw(0x6afec)&&attrs&&map;}
 U tileAt(int u,int v)const{return map+((U(v)<<4)&0x1f80)+((U(u)>>2)&126);}
 U address(int x,int y)const{return tileAt(x+dx,y+dy);}
 int materialAt(int u,int v)const{
  U a=tileAt(u,v);
  return rb(attrs+(second?((rw(a)-256)&511):rb(a+1)));
 }
 int material(int x,int y)const{return materialAt(x+dx,y+dy);}
};
bool overlaps(Box b,Box p){return p.x<b.x+b.w&&p.x+p.w>b.x&&p.y<b.y+b.h&&p.y+p.h>b.y;}
bool onCore(int x,int y){return overlaps(shipBox(),{x,y,1,1,bullet});}
void mark(Box b){if(show)checks.push_back({b,0,0,0});}
// Shots are checked before their movement routine, then drawn afterwards.
// Retain the tested offsets relative to the sprite at draw time.
void shotProbe(Box b){
 if(!show)return;
 U a=reg[14];
 checks.push_back({b,a,b.x-word(a+2),b.y-word(a+6)});
}
Box visible(const Probe& p){
 Box b=p.box;
 if(p.slot){
  b.x=word(p.slot+2)+p.dx;b.y=word(p.slot+6)+p.dy;
  if(b.color==shot){b.x-=halfCell;b.y-=halfCell;}
 }
 return b;
}
// Direct contact tests bypass the grids. These are the bounds tested against
// the ship's origin, including the original contact margin on each side.
struct Contact{U start;int rx,ry,dy;};
constexpr Contact contacts[]={
 {0x41b7c,44,6,0},{0x4389e,28,6,0},{0x442d8,18,9,0},
 {0x44c84,-10,7,2},{0x4c212,-12,6,0},{0x4c808,12,-3,0},
 {0x4cd86,20,11,0},{0x4d45e,12,-3,0},{0x4ee02,32,5,2},
 {0x4fc76,-12,8,2},{0x54fb0,-12,5,3},{0x56150,-12,23,3},
 {0x56bc2,-12,16,3},{0x56f3e,18,7,3},{0x578b6,-12,8,2}
};
Box contactBox(Contact c,U a){
 int rx=c.rx<0?rb(a+0x56)-c.rx:c.rx,ry=c.ry<0?rb(a+0x57)-c.ry:c.ry;
 // Keep at least one sample on either side of very thin hazards.
 int dx=small?std::min(rx-1,7):0,dy=small?std::min(ry-1,3):0;
 return {word(a+2)-rx+dx,word(a+6)-c.dy-ry+dy,2*(rx-dx),2*(ry-dy),enemy};
}
void playerShot(U caller){
 int w=2,h=1;
 switch(caller){
  case 0x39aee:break;
  case 0x39b10:w=4;h=2;break;
  case 0x39b5c:w=6;h=2;break;
  case 0x39bbc:w=1;h=2;break;
  case 0x39be2:h=4;break;
  case 0x39c36:h=6;break;
  case 0x39c90:h=2;break;
  case 0x3a236:w=1+int16_t(reg[3]);h=1+int16_t(reg[4]);break;
  default:return;
 }
 shotProbe({int16_t(reg[1]),int16_t(reg[2]),8*w,8*h,shot});
}
// Installed only on the game's compiled entry points, never over the intro
// or ending which share these addresses. Unmodified instructions still call
// the native translation in tableTEST.
U observe(){
 auto original=[](){return tableTEST[(pc-0x38000)/2]();};
 if(!show&&!small)return original();
 U a=reg[14];
 switch(pc){
 case 0x39620:
  if(show){
   U caller=rl(reg[15]);
   if(caller>=0x3b000)observeGrid(caller);
   else playerShot(caller);
  }
  break;
 case 0x39064: // Terrain. Restrict destructive tiles to those the core touches.
  if(small){
   auto p=shipBox();
   for(bool second:{false,true}){
    Terrain t(second);if(!t.enabled())continue;
    int x=shipX()-panX(),y=shipY()+2-panY();
    if(!second&&(U(x-11)>=240||U(y)>=256))continue;
    for(int j=p.y;j<p.y+2;j++)for(int i=p.x;i<p.x+2;i++){
     if(int attr=t.material(i,j)){
      if(!second&&attr!=1)ww(t.address(i,j),0x100);
      return 0x3908a;
     }
    }
   }
   return pop();
  }
  break;
 case 0x39090: // Ship against the enemy occupancy grid.
  if(small){
   auto p=shipBox();
   for(int j=p.y;j<p.y+2;j++)for(int i=p.x;i<p.x+2;i++){
    if(int id=m[0x6282e + cell(i,j)]){reg[0]=id;return 0x390ae;}
   }
   return pop();
  }
  break;
 case 0x42a70:case 0x44b2a:case 0x5c94c:case 0x5cab6:case 0x5cc2a:case 0x5cd60:{
  int x=word(a+2),y=word(a+6);
  shotProbe({x,y,1,1,bullet});
  // These projectiles probe a single point. Preserve option interception
  // (cell value 2) and the original invulnerability window.
  if(small&&rb(reg[8])==1&&!onCore(x,y)){
   reg[0]&=~255u;sr=(sr&~15u)|4;return pc+2; // MOVE.B of empty cell
  }
  break;
 }
 case 0x4a186:
  // The Aster's mine only reaches this block while its blast is live.
  // Damage tests the ship origin with |dx| < 24 and |dy| < 19.
  mark({word(a+2)-23,word(a+6)-18,47,37,enemy});
  break;
 case 0x568e8:{
  bool hit=false;
  for(int n=-16;n<=16;n+=8){
   Box b{gridX(word(a+2)+n),gridY(word(a+6)+n),8,8,enemy};
   mark({word(a+2)+n-halfCell,word(a+6)+n-halfCell,8,8,enemy});
   hit|=overlaps(b,shipBox());
  }
  if(small&&!hit)return 0x5690e;
  break;
 }
 case 0x43ab2:{
  int radius=small?13:20;
  mark({word(a+2)-18-radius,word(a+6)-2-radius,radius*2,radius*2,enemy});
  break;
 }
 case 0x43ad6:if(small&&reg[1]>=13*13)return 0x43af8;break;
 default:
  for(auto c:contacts)if(pc==c.start){
   Box b=contactBox(c,a);mark(b);
   if(small&&!overlaps(b,{shipX(),shipY(),1,1,pilot}))return pop();
   break;
  }
 }
 return original();
}
void install(){
 for(U address:{0x39620,0x39064,0x39090,0x42a70,0x44b2a,0x5c94c,0x5cab6,0x5cc2a,0x5cd60,0x4a186,0x568e8,0x43ab2,0x43ad6})
  compiled[address/2]=observe;
 for(auto c:contacts)compiled[c.start/2]=observe;
}
}
