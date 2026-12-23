#pragma once
namespace guide {inline bool quickAdvance=false;}
namespace flight {
bool focusMove=false,optionSelect=false;
bool held=false,cyclePending=false,removePending=false;
int half[2]={};
void reset(){held=cyclePending=removePending=false;half[0]=half[1]=0;}
bool manual(){
 // Ignore automatic launch, respawn, stage clear and attract mode.
 return overlay==Game&&!rw(0x75b70)&&m[0x627e8]==1&&rl(0x62804)==0x38f46;
}
void input(bool focus,bool change,bool remove=false){
 if(!manual()){reset();return;}
 held=focusMove&&focus;
 if(!held)half[0]=half[1]=0;
 if(change&&(archivePC::generator||(optionSelect&&rw(0x62816)<4)))cyclePending=true;
 if(remove&&archivePC::generator)removePending=true;
}
void halve(int axis){
 // Cardinal speed is 3 px/tick, diagonals are 2 px per axis.
 // Retain signed half pixels, including across direction reversals.
 U& delta=reg[2+axis];
 int twice=int16_t(delta)+half[axis];
 delta=U(twice/2);half[axis]=twice%2;
}
}
namespace cheats {
void jump(int index);
int nextStage=-1;
// Session controls. Never persist an advantage in the display preferences.
bool infinite=false,invincible=false,weapons=false,power=false;
int speed=4; // quarter steps
int stage=0,bootStage=-1;
// Graphics enable bits also toggle during the loading animation. Only
// accelerate between entry into the player loop and its exit branches.
bool playing=false,loading=false;
bool inRun(){return playing&&int16_t(rw(0x62822))>=0;}
// The original loop at 38760 sets this byte while waiting for input.
// The game also uses it during cutscenes, outside the playable loop.
bool originalPaused(){return playing&&m[0x3879e]!=0;}
struct Carry {
 U lives=0,difficulty=0,shot=0,high=0,firstStage=0;
 bool active=false;
 U score=0,previous=0,earned=0,shield=0;
 B equipment[14]{}; // Option, current weapon, four levels and spare lives
 void capture(){
  *this={};
  if(overlay!=Game||rw(0x75b70)||rw(0x75b72)<2||rw(0x75b72)>4)return;
  firstStage=rw(0x75b6c);lives=rw(0x75b72);difficulty=rw(0x75b74);shot=rw(0x75b76);high=rl(0x75b7e);
  active=inRun();if(!active)return;
  score=rl(0x627f4);previous=rl(0x38ee4);earned=rl(0x38ee8);shield=rw(0x6282c);
  memcpy(equipment,m+0x62816,sizeof equipment);
 }
 void restore()const{
  if(!active)return;
  wl(0x627f4,score);wl(0x38ee4,previous);wl(0x38ee8,earned);ww(0x6282c,shield);
  memcpy(m+0x62816,equipment,sizeof equipment);
 }
} saved;
// Both pickup paths (42cde and 42e3a) stop at internal level 1.
// Levels -1, 0 and 1 mean missing, LV 1 and LV 2 respectively.
constexpr U maxWeaponLevel=1;
void maxWeapons(){
 for(U slot=0x6281a;slot<0x62822;slot+=2){
  if(rw(slot)==maxWeaponLevel)continue;
  ww(slot,maxWeaponLevel);
  m[0x3ef4a]=0xff; // refresh the original HUD
 }
}
U intercept(){
 auto original=[](){return tableTEST[(pc-0x38000)/2]();};
 if(pc==0x3801e&&loading&&saved.lives){
  ww(0x75b6c,saved.firstStage);
  ww(0x75b72,saved.lives);ww(0x75b74,saved.difficulty);ww(0x75b6e,saved.difficulty);
  ww(0x75b76,saved.shot);wl(0x75b7e,saved.high);
 }
 if(pc==0x3802e&&bootStage>=0){
  // The program has initialized the player and loaded the shared assets.
  saved.restore();
  ww(0x381c2,bootStage);ww(0x75b6a,bootStage);ww(0x75b70,0);
  bootStage=-1;
  return 0x3805c;
 }
 if(rw(0x75b70))return original(); // attract mode
 switch(pc){
  case 0x38156:playing=true;loading=false;break;
  // Drop the frozen hitboxes just as the game's pause loop exits.
  case 0x38796:collision::beginFrame();break;
  case 0x383da: // Stage clear, before the victory sequence. Keep the ending.
   if(ranked::running())ranked::cleared=true;
   if(ranked::rush()){cycle=16000;return pc;} // end on the last battle frame
   if(guide::quickAdvance&&inRun()&&rw(0x381c2)<6){
    nextStage=rw(0x381c2)+1;
    cycle=16000;return pc; // unwind the native step before replacing the overlay
   }
   playing=false;break;
  case 0x38324:
   if(ranked::running())ranked::over=true;
   [[fallthrough]];
  case 0x3815c:playing=false;break;
  case 0x38ea4:if(ranked::rush())return pop();break; // no score extends
  // Let the game remove both Option sprites during the explosion. Keep
  // the formation ID and rebuild the pair only after positioning the ship.
  case 0x39000:if(weapons)return 0x39006;break;
  case 0x38d00:
   if(ranked::rush())return 0x38d1c; // keep exactly the earned upgrades on respawn
   if(weapons){
    maxWeapons();
    return 0x38d1c; // skip the level loss and forced switch to Vulcan
   }
   break;
  case 0x38d32:
   if(weapons&&rw(0x62816)==0xffff)ww(0x62816,0);
   if(rw(0x62816)<4)return 0x3a672; // tail call, including a toggle during death
   break;
  case 0x39046:
   // Feed the recovered respawn branch only, never the rest of the keyboard.
   if(archivePC::extraLives&&playing){
    if(rw(0x75b60)==0)return 0x3905e; // fresh overlay after a stage jump
    m[0x810]|=16;
   }
   break;
  case 0x3905e:if(archivePC::extraLives)m[0x810]&=~16;break;
  case 0x39058:if(infinite)return 0x3905e;break; // respawn without spending stock
  case 0x38fcc:if(invincible||(ranked::rush()&&ranked::after))return 0x38fda;break; // normal no-damage path
  case 0x391ba:case 0x391d8:case 0x391f4:case 0x39226:
   if(flight::held&&playing&&flight::manual())flight::halve(pc>=0x391f4);
   break;
  case 0x38e84:
   if(archivePC::generator&&playing&&flight::manual()&&(flight::removePending||flight::cyclePending)){
    bool remove=flight::removePending;
    flight::removePending=flight::cyclePending=false;
    if(!remove||(!weapons&&rw(0x62816)<4)){
     // Run the dormant OPT.1 / OPT.2 routine with a single rising edge.
     m[0x80e]=(m[0x80e]&~12)|(remove?8:4);m[0x3a5ee]=0;
     push(pc);return 0x3a5aa;
    }
   }
   if(archivePC::generator)m[0x80e]&=~12;
   if(flight::cyclePending){
    flight::cyclePending=false;
    if(flight::optionSelect&&playing&&flight::manual()&&rw(0x62816)<4){
     ww(0x62816,(rw(0x62816)+1)&3);
     push(pc);return 0x3a672;
    }
   }
   if(weapons&&m[0x627e8]==1){
    maxWeapons();
    if(rw(0x62816)==0xffff){
     ww(0x62816,0);
     push(pc);return 0x3a672; // native Option pair, sprites and movement history
    }
   }
   break;
  case 0x39cb2:case 0x3a256:
   if(power){
    // Accumulate by enemy ID only after a real projectile or beam contact.
    // Saturate on repeated hits to keep signed damage positive.
    U next=original();
    ww(0x6acfc+(reg[0]&0xffff),0x7000);
    return next;
   }
 }
 return original();
}
void install(){
 for(U addr:{0x3801e,0x3802e,0x38156,0x38324,0x383da,0x3815c,0x38ea4,0x38796,0x39000,0x38d00,0x38d32,0x39046,0x3905e,0x39058,0x38fcc,0x38e84,0x391ba,0x391d8,0x391f4,0x39226,0x39cb2,0x3a256})compiled[addr/2]=intercept;
}
}
