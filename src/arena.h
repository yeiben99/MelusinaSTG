#pragma once
#include <zlib.h>
// Fixed-format starter states produced by extract_arena.cpp from each disk.
// Never store pointers, preferences, controller state or a C++ container.
namespace arena {
struct Header {
 U regs[16],ip,flags;
 int timers[2],wait,pos,remain,rate,pan,level,index,fraction;
 double z1,z2,z3,dc;
 U events,fmSize;
 Audio::Event queue[256];
 B fm[4096];
};
constexpr size_t bytes=sizeof(Header)+sizeof(m);
bool load(int stage){
 ifstream f("Naious.rush",ios::binary);
 char magic[8];
 if(!f.read(magic,8)||memcmp(magic,"NAIRUSH1",8))return false;
 U size=0;
 for(int i=0;i<=stage;i++){
  if(!f.read((char*)&size,4)||!size||size>bytes)return false;
  if(i<stage)f.seekg(size,ios::cur);
 }
 vector<B> packed(size),raw(bytes);
 uLongf n=bytes;
 if(!f.read((char*)packed.data(),size)||uncompress(raw.data(),&n,packed.data(),size)!=Z_OK||n!=bytes)return false;
 Header h;
 memcpy(&h,raw.data(),sizeof h);
 if((h.ip!=0x38282&&h.ip!=0x38288)||h.events>256||h.rate<0||h.rate>4||
    h.fmSize!=audio.initialFM.size()||h.fmSize>sizeof h.fm)return false;
 boot(Game);
 memcpy(m,raw.data()+sizeof h,sizeof m);
 memcpy(reg,h.regs,sizeof reg);pc=h.ip;sr=h.flags;
 memcpy(audio.time,h.timers,sizeof h.timers);audio.waitClocks=h.wait;
 audio.pos=h.pos;audio.remain=h.remain;audio.rate=h.rate;audio.pan=h.pan;
 audio.level=h.level;audio.index=h.index;audio.fraction=h.fraction;
 audio.z1=h.z1;audio.z2=h.z2;audio.z3=h.z3;audio.adDC=h.dc;
 audio.bus.assign(h.queue,h.queue+h.events);
 vector<B> fm(h.fm,h.fm+h.fmSize);
 ymfm::ymfm_saved_state state(fm,false);audio.chip.save_restore(state);
 // Start the arrangement at READY, including snapshots that still
 // have the stage theme playing in the native driver.
 constexpr int bossMusic[]={8,14,10,11,12,13,9};
 audio.music.command(2,bossMusic[stage]);
 audio.music.clock.rushIntro=stage==1||stage>=4;
 encounter::boss={};encounter::hold=0;encounter::update();
 return rw(0x381c2)==U(stage)&&encounter::boss.kind==2&&flight::manual();
}
}
