#pragma once
namespace encounter {
// Object list used by 3b536. Some cores keep byte zero clear until they
// become vulnerable, so do not scan the allocation pool or test that flag.
struct Meter{
 int stage=-1,kind=0,hp=0,total=0,parts=0,count=0;
 bool operator==(const Meter&)const=default;
};
Meter boss;
// Mission designations, with descriptive callsigns for the unnamed fights.
const char* name(){
 constexpr const char* main[]={"BIGEYE","ASTER ENGINE","MIRROR ASP","CRIMSON TALON","REACTOR CORE","ZEPHYR","NAIOUS"};
 if(boss.kind==1)return boss.stage==1?"TWIN SENTRIES":boss.stage==3?"CAVE GUARD":"BASE GUARD";
 return main[boss.stage];
}
int hold=0;
bool active(){return gameplay()&&rl(0x6ad96)>0;}
void update(){
 if(!active()){boss={};hold=0;return;}
 int index=rw(0x381c2);
 if(boss.stage!=index){boss={};hold=0;}
 Meter now;
 now.stage=index;
 bool core=false,pairDown=false;
 for(U p=rl(0x6915c+100),i=0;i<64&&p>=0x692fc&&p<0x6acfc;i++,p=rl(p+100)){
  U task=rl(p+22);
  bool mid=false;
  switch(index){
   case 0:if(task!=0x426a6)continue;break;
   case 1:
    if(task==0x49820)pairDown=true;
    mid=task==0x497c4;
    if(task==0x4aade)core=true;
    else if(!mid&&task!=0x4a33e&&task!=0x4a5c0&&task!=0x4a8f0)continue;
    break;
   case 2:if(task!=0x4479c)continue;break;
   case 3:mid=task==0x4e718||task==0x4e7cc;if(!mid&&task!=0x4faba&&task!=0x4faae)continue;break;
   case 4:mid=task==0x53b50;if(!mid&&task!=0x546a2)continue;break;
   case 5:if(task!=0x59096&&task!=0x5908a)continue;break;
   case 6:if(task!=0x5b662&&task!=0x5aea8&&task!=0x5a9fc&&task!=0x5a1e2)continue;break;
   default:continue;
  }
  // The damage routines use BPL after SUB.W. Zero is still alive.
  int hp=int16_t(rw(p+10))+1;
  if(hp<=0)continue;
  now.kind=mid?1:2;
  // Either of The Aster's paired sentries ends this encounter on death.
  if(index==1&&mid&&now.parts){now.hp=std::min(now.hp,hp);continue;}
  now.hp+=hp;now.parts++;
 }
 if(pairDown || (index==1&&now.kind==1&&boss.kind==1&&!boss.hp))now={};
 if(index==1&&now.kind==2&&!core){
  // The fourth target is spawned after all three outer parts disappear.
  now.hp+=1+rw(0x4ab76+2*std::min(2u,rw(0x75b74)));now.parts++;
 }
 if(now.kind){
  if(now.kind==boss.kind){
   now.total=boss.total;now.count=boss.count;
  }
  now.total=std::max(now.hp,now.total);
  now.count=std::max(now.parts,now.count);
  boss=now;hold=0;
 }else if(boss.kind){
  // The Aster switches objects across consecutive ticks.
  if(index==1&&boss.kind==2&&boss.parts>=2&&hold++<3)return;
  boss.hp=boss.parts=0;
  if(++hold>65){boss={};hold=0;}
 }
}
}
