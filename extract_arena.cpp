// Standalone build step, like extract_maps. Run once per stage.
#define main releaseMain
#include "src/main.cpp"
#undef main
#include "src/arena.h"
int main(int argc,char** argv){
 if(argc!=3)return 2;
 int s=atoi(argv[1]);if(U(s)>=7)return 2;
 limit=1;init();
 // Keep layout/palette events. Suppress incoming waves and drops around
 // the arena, including the escape sequence following the Reactor.
 const char* scripts[]={"COL_SCL","SEN_SCL","AKU_SCL","DOU_SCL","SEA_SCL","CTY_SCL","PIP_SCL"};
 auto& src=files[0].at(scripts[s]);
 constexpr int entry[]={11424,13193,6009,8704,7720,17920,14337};
 constexpr int id[]={17,17,9,22,16,16,3};
 auto word=[&](size_t p){return src.at(p)*256+src.at(p+1);};
 for(size_t p=word(6);p+12<=src.size()&&src[p]<128;p+=12){
  int type=word(p+10),d=(src[p+1]<<16)|word(p+2);
  if(d>=entry[s]-(s==4?630:1700)&&type<0x2000&&!(d==entry[s]&&type==id[s]))src[p]=0;
 }
 cheats::jump(s);
 cheats::invincible=cheats::weapons=cheats::power=true;
 for(int n=0;n<31000;n++){
  int d=rl(0x6ad96);
  bool near=cheats::playing&&d>=entry[s]-(s==4?470:530);
  buttons=near?0:64;
  if(near){
   cheats::weapons=cheats::power=false;
   ww(0x627ea,collision::panX()+48);ww(0x627ee,collision::panY()+128);
   ww(0x6282c,0xffff);
  }
  tick();
  if(encounter::boss.kind!=2)continue;
  if(!flight::manual()||rw(0x62816)!=0||!near)stop("boss ship");
  printf("stage %d d%u hp%d org%d,%d player%d,%d pc%x frame%d ",s,d,encounter::boss.hp,collision::panX(),collision::panY(),collision::shipX(),collision::shipY(),pc,n);
  for(U p=rl(0x6915c+100),i=0;i<64&&p>=0x692fc&&p<0x6acfc;i++,p=rl(p+100))printf("%x ",rl(p+22));
  puts("");
  arena::Header h{};
  memcpy(h.regs,reg,sizeof reg);h.ip=pc;h.flags=sr;
  memcpy(h.timers,audio.time,sizeof h.timers);h.wait=audio.waitClocks;
  h.pos=audio.pos;h.remain=audio.remain;h.rate=audio.rate;h.pan=audio.pan;
  h.level=audio.level;h.index=audio.index;h.fraction=audio.fraction;
  h.z1=audio.z1;h.z2=audio.z2;h.z3=audio.z3;h.dc=audio.adDC;
  vector<B> fm;ymfm::ymfm_saved_state state(fm,true);audio.chip.save_restore(state);
  if(audio.bus.size()>256||fm.size()>sizeof h.fm||fm.size()!=audio.initialFM.size())stop("audio sizes");
  h.fmSize=fm.size();h.events=audio.bus.size();
  copy(fm.begin(),fm.end(),h.fm);copy(audio.bus.begin(),audio.bus.end(),h.queue);
  vector<B> raw(arena::bytes),pack(compressBound(arena::bytes));
  memcpy(raw.data(),&h,sizeof h);memcpy(raw.data()+sizeof h,m,sizeof m);
  uLongf len=pack.size();
  if(compress2(pack.data(),&len,raw.data(),raw.size(),6)!=Z_OK)return 1;
  ofstream out(argv[2],ios::binary);
  out.write((char*)&len,4);out.write((char*)pack.data(),len);out.close();return !out;
 }
 fprintf(stderr,"Failed at %d d%u\n",s,rl(0x6ad96));return 1;
}
