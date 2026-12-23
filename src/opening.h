#pragma once
#include <memory>
// Archive and Cinema both run in an isolated machine. Restore the exact
// menu, including Continue, scores and the current sound driver.
namespace movies {
struct SavedMenu {
 int endFrames=0;
 timeline::State state;
 std::vector<B> ram;
 archivePC::Action action=archivePC::None;
 int stage=0;
 U base=0,length=0;
 bool small=collision::small;
};
std::unique_ptr<SavedMenu> menu;
bool playing(){return inIntro()||bool(menu);}
bool recording(){return menu&&menu->action==archivePC::Record;}
bool deck(){return menu&&menu->action!=archivePC::None;}
U position(){
 if(!deck()||!menu->base)return 0;
 return std::min(menu->length,rl(0x8348)-menu->base);
}
bool completed(){
 if(!menu)return false;
 if(deck())return !rw(0x8346)||position()>=menu->length||++menu->endFrames>18000;
 if(overlay==Game)return true;
 return overlay==Ending&&pc==0x38032&&
        ++menu->endFrames*Audio::block>=4*Audio::sampleRate;
}
void finish(){
 if(!menu){
  returnToTitle();
  return;
 }
 if(recording()&&menu->base){
  U size=position();
  archivePC::status=!size?"NO INPUT RECORDED":
   archivePC::storeTake(menu->stage,m+menu->base,size)?"SAVED IN MY REPLAYS":"SAVE FAILED / CHECK REPLAYS FOLDER";
 }
 collision::small=menu->small;
 loadOverlay(Game);
 memcpy(m,menu->ram.data(),sizeof m);
 menu->state.sync<false>();
 menu.reset();
 audio.available=audio.writePos=0;
 extras::opened=true;extras::blocked=true;
 buttons=0;
}
U enterDemo(){
 ww(0x75b66,menu->stage);ww(0x75b70,recording()?0xffff:1);
 return 0x38034;
}
void replay(){
 using namespace archivePC;
 auto action=request;request=None;
 int index=archivePC::stage;
 vector<B> data;
 if(action==Replay){
  Take info;
  if(U(selected)>=takes.size()||!readTake(takes[selected].path,info,&data)){
   status="UNREADABLE REPLAY";scan();return;
  }
  index=info.stage;
 }
 menu=std::make_unique<SavedMenu>();
 menu->ram.assign(m,m+sizeof m);
 menu->state.sync<true>();
 menu->action=action;menu->stage=index;
 extras::opened=false;
 buttons=0;menuInput={};sr=0x2000;
 memset(m,0,sizeof m);memset(reg,0,sizeof reg);
 if(!deck()){
  boot(extras::section==extras::Secrets?DiskLogo:extras::movie);return;
 }
 status.clear();
 collision::small=false;
 boot(Game);
 // Use TEST's own demo loader. Bypass only the title wait and briefing.
 compiled[0x3802e/2]=enterDemo;
 compiled[0x388d8/2]=[]()->U{return 0x388dc;};
 for(int n=0;n<480;n++){
  tick();
  if(!rw(0x8346))continue;
  U base=rl(0x6bd36);
  if(rw(0x381c2)!=U(index)||base<0x80000||base>0x100000-capacity||
     rl(0x6bd3a)!=capacity||rl(0x8348)!=base||rl(0x834c)!=capacity)break;
  menu->base=base;menu->length=capacity;
  if(action==Replay){
   memcpy(m+base,data.data(),data.size());
   menu->length=U(data.size());wl(0x834c,menu->length);
  }
  return;
 }
 status="DEMO LOAD FAILED";finish();
}
void deckOverlay(){
 using namespace cabinet;
 if(!deck())return;
 bool rec=recording();
 auto key=guide::padPrompts?(rec?"START":extras::names().a):(rec?"ESC":"ENTER");
 panelKey(1124,665,98,key);
 extras::mid(1173,625,rec?"SAVE":"BACK",cyan);
 char count[16];snprintf(count,sizeof count,"%u",position()*Audio::block/Audio::sampleRate);
 extras::mid(1173,48,rec?"REC":menu->action==archivePC::Demo?"DEMO":"REPLAY",rec?extras::swap:cyan);
 extras::mid(1173,84,string(count)+" SEC",ink);
 box(1119,118,108,4,edge);
 box(1119,118,108*position()/menu->length,4,rec?extras::swap:cyan);
}
}
