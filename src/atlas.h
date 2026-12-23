#pragma once
#include <fstream>
namespace atlas {
// The game changes the local Y origin when it opens a taller corridor.
// The range can change while the distance counter is stopped for a frame.
// After Melusina's lock only the boss plane advances, not the corridor.
constexpr int melusinaLock=11424;
struct Offset{int x,y;};
Offset projection(int stage,int d,bool tall){
 if(stage==0 && (d>8736 || (d==8736&&tall)))
  return {std::min(0,melusinaLock-d),-256};
 if(stage==4 && d>=7296 && d<=8064 && tall)return {0,-128};
 return {0,0};
}
Offset currentProjection(int stage,int d){
 return projection(stage,d,rw(0x6afda)>256);
}
struct Point{int d,x,y;};
struct Pickup{int d,x,y,type,mask;U next;};
struct Stage {
 int x,y,w,h;
 std::vector<Point> path;
 std::vector<Pickup> objects;
 std::vector<uint16_t> texture;
 int end()const{return path.back().d;}
};
Stage stages[7];
// The Aster stores its pistons on two independently scrolled 512-line
// planes. Keep the strips separately for parts beyond the camera edges.
// X is world space, not the scroll counter (the route turns vertically).
struct Corridor {
 int left,right,top;
 std::vector<uint16_t> layers;
 int width()const{return (right-left)/4;}
 int cells()const{return width()*128;}
 int sample(int x,int y,int front,int rear)const{
  int col=(x-left)/4,row=y-top;
  int tile=layers[((row+front)&511)/4*width()+col];
  if(tile)return tile;
  return layers[cells()+((row+rear)&511)/4*width()+col];
 }
};
Corridor corridors[]={{3248,4464,-768,{}},{6000,7600,0,{}}};
const char* titles[]={"MELUSINA","THE ASTER","SUBSPACE","BIG CAVE","REACTOR","NAIOUS TOWN","NAIOUS"};
// The original SCL dispatcher at 3b44c uses a 24-bit scroll threshold,
// a difficulty mask and four 16-bit operands per event. Only 1xxx
// dispatches to the pickup routines at 42ae6.
void readObjects(Stage& a,int index){
 constexpr const char* scripts[]={"COL_SCL","SEN_SCL","AKU_SCL","DOU_SCL","SEA_SCL","CTY_SCL","PIP_SCL"};
 auto& src=files[0].at(scripts[index]);
 auto word=[&](size_t p){return src.at(p)*256+src.at(p+1);};
 // 3b458 skips masked entries, then stops at the first unmet threshold.
 // A later record can request a smaller distance but cannot pass it.
 int held[3]={};
 for(U p=word(6);p+12<=src.size()&&src[p]<128;p+=12){
  int type=word(p+10),d=src[p+1]*65536+word(p+2);
  int x=int16_t(word(p+4)),y=int16_t(word(p+6));
  for(int i=0;i<3;i++)if(src[p]&(1<<i))held[i]=std::max(held[i],d);
  if(type<0x1000){
   for(int pending=src[p]&7;pending;){
    int at=held[(pending&1)?0:(pending&2)?1:2],mask=0;
    for(int i=0;i<3;i++)if(held[i]==at)mask|=pending&(1<<i);
    alerts::add(index,type,at,mask,x,y,int16_t(word(p+8)),0x80000+p+12);
    pending&=~mask;
   }
   continue;
  }
  type-=0x1000;
  if(type>8)continue;
  if(d>a.end())stop("item beyond map");
  auto it=std::lower_bound(a.path.begin(),a.path.end(),d,[](Point q,int v){return q.d<v;});
  // A carrier crosses the screen for 32 ticks before dropping an option.
  // Its actual moving capsule takes over from this projection on screen.
  if(type==0){x=128;y=24;}
  a.objects.push_back({d,it->x+x,it->y+y,type,src[p]&7,0x80000+p+12});
 }
}
struct Contact{int x,y,type;bool active;bool carrier=false;int trigger=0;bool operator==(const Contact&)const=default;};
int difficulty(bool live){
 U bit=rw(0x3b4ba);
 return live&&bit>=24&&bit<=26?bit-24:std::min(rw(0x75b74),2u);
}
std::vector<Contact> contacts(const Stage& a,bool live,int level){
 std::vector<Contact> result;
 // Use the SCL cursor instead of a timer. Records with the same threshold
 // are separate events and may be skipped independently on other levels.
 U cursor=live?rl(0x3b448):0;
 for(auto& p:a.objects)if((p.mask&(1<<level))&&p.next>cursor)
  result.push_back({p.x,p.y,p.type,false,false,p.d});
 if(!live)return result;
 // Slots are cleared by the original routines on pickup or despawn.
 int x=int16_t(rw(0x6af04)),y=int16_t(rw(0x6af08));
 for(U slot=0x76a42;slot<0x76a42+16*0x56;slot+=0x56){
  if(!m[slot])continue;
  int id=rw(slot+16),type=id-8;
  if(id==13)type=6;
  if(id==14)type=5;
  if(id==0x45){
   if(rl(slot+28)<=0x42b84)result.push_back({x+int16_t(rw(slot+2)),y+int16_t(rw(slot+6)),0,true,true});
   continue;
  }
  if(type<0||type>7)continue;
  result.push_back({x+int16_t(rw(slot+2)),y+int16_t(rw(slot+6)),type,true});
 }
 return result;
}
void load(){
 std::ifstream in("Naious.map",std::ios::binary);
 char magic[8];if(!in.read(magic,8)||memcmp(magic,"NAIMAP01",8))stop("Naious.map");
 auto read=[&](){int v=0;if(!in.read((char*)&v,4))stop("map header");return v;};
 for(auto& a:stages){
  a.x=read();a.y=read();a.w=read();a.h=read();int n=read();
  if(n<2||n>16000||a.w<64||a.w>5000||a.h<64||a.h>1024)stop("map dimensions");
  a.path.resize(n);a.texture.resize(a.w*a.h);
  for(auto& p:a.path)p={read(),read(),read()};
  if(a.end()<=0||a.end()>65535)stop("map length");
  readObjects(a,int(&a-stages));
  for(int j=0;j<a.h;j++){
   int x=read(),w=read();
   if(x<0||x>a.w||w<0||w>a.w-x||
    !in.read((char*)&a.texture[j*a.w]+x*2,w*2))stop("map row");
  }
 }
 // Older maps still get the live 256x256 view.
 if(in.read(magic,8)&&!memcmp(magic,"NAIPLAN1",8)){
  for(auto& q:corridors){
   q.layers.resize(2*q.cells());
   if(!in.read((char*)q.layers.data(),q.layers.size()*2))stop("map planes");
  }
 }
}
}
