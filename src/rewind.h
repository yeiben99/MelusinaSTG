#pragma once
#include <type_traits>

// One entry per presented audio block, including half-speed repeats and
// double-speed pairs. A held trigger stops at the oldest available state.
namespace timeline {
constexpr int capacity=10*Audio::sampleRate/Audio::block;
struct Change { U address; B before[64]; };
struct State {
 std::vector<Change> undo;
 U registers[16],ip,flags;
 int clock,cycles,drive,input,subframe,pending,halves[2];
 bool changeOption,removeOption,held;
 MenuInput menu;
 int rasterX[256][4],tile[256];
 encounter::Meter boss;
 int hold;
 guide::Hint hints[2];
 int stage,x,y,sx,sy;
 float vx,vy;
 bool present;
 int warningStage;
 U previous;
 std::vector<int> issued;
 std::vector<alerts::Mark> marks;
 std::vector<collision::Probe> checks;
 collision::Alignment offsets[256];
 std::vector<B> fm;
 int timers[2],wait,pos,remain,rate,pan,level,index,fraction;
 double z1,z2,z3,dc;
 Audio::Mixer mixer;
 Band::Clock cue;
 bool pcmEffect;
 std::vector<Audio::Event> bus;
 // Copy simulation state only. Live preferences and physical input remain
 // under player control, including any changes made while paused.
 template<bool saving> void sync(){
  auto field=[]<class T>(T& active,T& stored){
   static_assert(std::is_trivially_copyable_v<T>);
   if constexpr(saving)std::memcpy(&stored,&active,sizeof(T));
   else std::memcpy(&active,&stored,sizeof(T));
  };
  field(reg,registers);field(pc,ip);field(sr,flags);field(cycle,cycles);
  field(frame,clock);field(disk,drive);field(buttons,input);field(menuInput,menu);
  field(cheats::fraction,subframe);field(cheats::pending,pending);
  field(flight::half,halves);field(flight::held,held);field(flight::cyclePending,changeOption);field(flight::removePending,removeOption);
  field(scrollX,rasterX);field(tileX,tile);
  field(encounter::boss,boss);field(encounter::hold,hold);
  field(guide::hints,hints);field(guide::stage,stage);
  field(guide::lastX,x);field(guide::lastY,y);field(guide::vx,vx);field(guide::vy,vy);
  field(guide::shipX,sx);field(guide::shipY,sy);field(guide::shipPresent,present);
  field(alerts::stage,warningStage);field(alerts::previous,previous);
  if(warningStage>=0){
   auto& events=alerts::waves[warningStage];
   if constexpr(saving)issued.resize(events.size());
   for(size_t i=0;i<events.size();++i)field(events[i].issued,issued[i]);
  }
  field(collision::enemyOffsets,offsets);
  field(audio.time,timers);field(audio.waitClocks,wait);
  field(audio.pos,pos);field(audio.remain,remain);field(audio.rate,rate);
  field(audio.pan,pan);field(audio.level,level);field(audio.index,index);
  field(audio.music.clock,cue);field(audio.pcmEffect,pcmEffect);
  field(audio.fraction,fraction);field(audio.live,mixer);
  field(audio.z1,z1);field(audio.z2,z2);field(audio.z3,z3);field(audio.adDC,dc);
  ymfm::ymfm_saved_state state(fm,saving);
  audio.chip.save_restore(state);
  if constexpr(saving){
   bus.assign(audio.bus.begin(),audio.bus.end());
   marks=alerts::marks;checks=collision::checks;
  }else{
   audio.bus.assign(bus.begin(),bus.end());
   // Truncate the pause preview at the restored playhead.
   if(!audio.recent.empty()){
    int size=int(audio.recent.size());
    audio.writePos=(audio.writePos+size-Audio::block)%size;
    audio.available=std::max(0,audio.available-Audio::block);
   }
   alerts::marks=marks;collision::checks=checks;
   if(!alerts::enabled)alerts::reset();
   if(!guide::enabled)guide::reset();
  }
 }
};
class Buffer {
 std::deque<State> states;
 std::vector<B> mirror;
 int stage=-1;
public:
 int depth()const{return std::max(0,int(states.size())-1);}
 void clear(){states.clear();stage=-1;cabinet::rewound=0;}
 void capture(){
  if(!cheats::playing||overlay!=Game||cheats::loading||rw(0x75b70)){
   if(!states.empty())clear();
   return;
  }
  if(stage!=int(rw(0x381c2))){clear();stage=rw(0x381c2);}
  auto& now=states.emplace_back();
  now.sync<true>();
  if(states.size()==1)mirror.assign(m,m+sizeof m);
  else{
   // Scan full pages, then retain only changed cache lines. Includes
   // DMA, the original text planes, sprite patterns and direct writes.
   for(U page=0;page<sizeof m;page+=4096){
    if(!memcmp(m+page,mirror.data()+page,4096))continue;
    for(U p=page;p<page+4096;p+=64){
     auto old=mirror.data()+p;
     if(!memcmp(m+p,old,64))continue;
     auto& diff=now.undo.emplace_back();
     diff.address=p;memcpy(diff.before,old,64);memcpy(old,m+p,64);
    }
   }
  }
  if(depth()>capacity)states.pop_front();
 }
 bool stepBack(){
  if(!depth())return false;
  for(const auto& diff:states.back().undo){
   memcpy(m+diff.address,diff.before,64);
   memcpy(mirror.data()+diff.address,diff.before,64);
  }
  states.pop_back();
  states.back().sync<false>();
  return true;
 }
};
}
