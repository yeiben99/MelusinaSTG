#pragma once
#include <tuple>
#include <sstream>
namespace ranked {
using namespace cabinet;
using extras::View;
using extras::label;
using extras::mid;
using extras::soft;
using extras::plate;
using extras::rail;
using extras::names;
using extras::fire;
struct Entry{
 string name; U score,ticks; int reached;
};
constexpr int rows=10;
vector<Entry> best[2];
int cursor=0,table=0,slot=-1,keyIndex=0;
string name,notice;
bool submitted=false;
int savedTab=0,savedRow=0;
int stage=0,stock=2,shield=-1,weapon=0;
constexpr int readyFrames=96,fadeFrames=36;
int ready=0,fade=0,resultFade=0;
constexpr int revealFrames=20;
bool option=true;
U ticks=0,points=0,high=0;
const char* const gameNames[]={"BOSS RUSH","1CC","RANKINGS"};
const char* const rewards[]={"VULCAN LV 2","WIDESHOT LV 2","LASER LV 2","HOMING LV 2","SHIELD","FLANK OPTION"};
constexpr View keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.";
bool valid(const string& s){return !s.empty()&&s.size()<=10&&s.find_first_not_of(keys)==string::npos;}
string clockText(U t){
 unsigned long long ms=uint64_t(t)*Audio::block*1000/Audio::sampleRate;
 char s[44];snprintf(s,sizeof s,"%02llu:%02llu.%03llu",ms/60000,ms/1000%60,ms%1000);
 return s;
}
string number(U n,int count=8){
 char s[32];snprintf(s,sizeof s,"%0*u",count,n);return s;
}
bool before(const Entry& a,const Entry& b,int tab){
 if(tab==0)return a.ticks<b.ticks;
 if(a.score!=b.score)return a.score>b.score;
 return a.reached>b.reached;
}
int add(int tab,const Entry& e){
 auto& list=best[tab];
 auto pos=std::upper_bound(list.begin(),list.end(),e,[tab](auto& a,auto& b){return before(a,b,tab);});
 int i=int(pos-list.begin());
 if(i>=rows)return -1;
 list.insert(pos,e);
 if(list.size()>rows)list.pop_back();
 return i;
}
void read(){
 for(auto& list:best)list.clear();
 ifstream in("rankings.txt");
 string line;
 while(getline(in,line)){
  istringstream row(line);Entry e{};int tab;
  if(!(row>>tab>>e.name)||!valid(e.name))continue;
  if(tab==0){
   if(!(row>>e.ticks))continue;
   // Old rows included points before the time and an ALL marker after it.
   row>>ws;
   if(!row.eof()&&(!(row>>e.ticks>>e.reached)||e.reached!=8))continue;
   e.reached=8;
   if(e.ticks)add(0,e);
  }else if(tab==1&&row>>e.score>>e.ticks>>e.reached&&e.score<=99999999&&
           e.reached>=1&&e.reached<=8&&!e.ticks)add(1,e);
 }
}
void submit(bool all){
 if(submitted||(mode==Rush&&!all))return;
 submitted=true;table=mode==Rush?0:1;
 Entry e{name,table?U(decimalPoints(points)):0,table?0:ticks,all?8:stage+1};
 read();slot=add(table,e);
 if(slot<0)return;
 ofstream out("rankings.txt",ios::app);
 if(table==0)out<<"0 "<<name<<" "<<ticks<<"\n";
 else out<<"1 "<<name<<" "<<e.score<<" 0 "<<e.reached<<"\n";
 out.close();
 if(!out){notice="COULD NOT SAVE RANKING";read();slot=-1;}
}
// Keep a normal game and its Continue independent of both challenges.
auto preferences(){
 return tie(gameSide,hudMode,backgroundOpacity,collision::small,collision::show,
  guide::enabled,guide::quickAdvance,alerts::enabled,flight::focusMove,flight::optionSelect,
  cheats::infinite,cheats::invincible,cheats::power,cheats::weapons,cheats::speed,
  archivePC::generator,archivePC::extraLives);
}
auto snapshotPrefs(){return apply([](auto... x){return make_tuple(x...);},preferences());}
struct Home {
 movies::SavedMenu saved;
 decltype(snapshotPrefs()) prefs=snapshotPrefs();
};
unique_ptr<Home> home;
void open(){
 screen=Choose;cursor=0;notice.clear();slot=-1;read();
}
void restore(){
 if(!home)return;
 preferences()=home->prefs;
 loadOverlay(Game);
 memcpy(m,home->saved.ram.data(),sizeof m);home->saved.state.sync<false>();
 home.reset();
 audio.available=audio.writePos=0;
 cheats::playing=cheats::loading=false;cheats::bootStage=cheats::nextStage=-1;cheats::saved={};
 buttons=0;extras::focused=extras::ExtraModes;extras::blocked=true;
}
void exitRun(Screen to){restore();screen=to;}
void fail(){
 notice="ARENA DATA MISSING OR INVALID";exitRun(Choose);
}
void equipmentCall(U entry){
 U resume=pc,flags=sr,regs[16];memcpy(regs,reg,sizeof reg);
 push(resume);pc=entry;
 for(int i=0;i<16000&&pc!=resume;i++)step();
 if(pc!=resume)stop("rush equipment");
 memcpy(reg,regs,sizeof reg);sr=flags;
}
void enterBoss(){
 if(!arena::load(stage)){fail();return;}
 screen=Play;
 cheats::playing=true;cheats::loading=false;cheats::fraction=cheats::pending=0;
 buttons=0;menuInput={};cleared=over=false;after=0;
 for(int i=0;i<4;i++)ww(0x6281a+2*i,i<stage?1:0);
 ww(0x62818,weapon);ww(0x62822,stock);
 if(stage==5)shield=128;
 if(stage==6)option=true;
 if(!option){equipmentCall(0x3a620);ww(0x62816,0xffff);}
 ww(0x6282c,shield);ww(0x62826,0);
 wl(0x627f4,points);wl(0x38ee4,points);wl(0x38ee8,0);wl(0x75b7e,high);
 // Arena snapshots contain Vulcan patterns. Run the game's own switch
 // after selecting the carried weapon, including its shot bank and HUD.
 equipmentCall(0x3956c);
 ww(0x3ef4c,0xffff);
 tick(); // refresh lives and raster. The first shot commits the pending bank.
 ready=readyFrames;fade=0;
}
void begin(){
 if(!valid(name)){notice="ENTER A NAME";return;}
 home=make_unique<Home>();
 home->saved.ram.assign(m,m+sizeof m);home->saved.state.sync<true>();
 cheats::infinite=cheats::invincible=cheats::power=cheats::weapons=false;
 cheats::speed=4;cheats::pending=cheats::fraction=0;cheats::nextStage=cheats::bootStage=-1;
 cheats::playing=cheats::loading=false;cheats::saved={};
 archivePC::generator=archivePC::extraLives=false;
 setGameSide(GameSide::Off);backgroundOpacity=100;
 if(mode==Rush)gameSide=GameSide::Left;
 buttons=0;menuInput={};flight::reset();alerts::reset();encounter::boss={};encounter::hold=0;
 stage=0;stock=2;shield=-1;option=true;weapon=0;ticks=points=0;high=0x68000;
 slot=-1;notice.clear();submitted=over=cleared=false;screen=Play;after=0;
 if(mode==Rush){enterBoss();return;}
 // Fresh normal boot retains the original briefing, starting stock and score extends.
 sr=0x2000;memset(m,0,sizeof m);memset(reg,0,sizeof reg);boot(Game);
 for(int i=0;i<100&&!extras::title();i++)tick();
 if(!extras::title()){fail();return;}
 tick(64);buttons=0;
}
// Keep the sound driver running while the battlefield and clock are held.
void transitionAudio(int gain,int delta){
 audio.generate(Audio::block);
 for(int i=0;i<Audio::block;i++){
  float volume=guide::smooth((gain+float(i)*delta/Audio::block)/fadeFrames);
  for(int j:{2*i,2*i+1})audio.pcm[j]=int16_t(audio.pcm[j]*volume);
 }
}
void fadeSurface(float brightness){
 int gain=int(256*guide::smooth(brightness));
 if(gain<256)for(U& c:surface)c=shade(c,gain);
}
float battleLight(){return float(fade?fade:readyFrames-ready)/fadeFrames;}
bool transition(){
 if(!ready&&!fade)return false;
 int x=guide::w/2,y=guide::h/2;
 float opacity=guide::smooth(battleLight());
 fill_n(guide::layer,GW*guide::h,U(255*(1-opacity))<<24);
 if(ready&&opacity==1){
  int alpha=int(255*guide::smooth(std::min(ready,readyFrames-ready-fadeFrames)/10.f));
  guide::rect(x-164,y-52,328,104,deep,alpha*9/10);
  guide::rect(x-164,y-52,328,3,cyan,alpha);
  guide::text(x-105,y-24,"READY",ink,6,alpha);
  int span=164*ready/(readyFrames-fadeFrames);
  guide::rect(x-164,y+49,328,3,edge,alpha);
  guide::rect(x-span,y+49,span*2,3,cyan,alpha);
 }
 return true;
}
void advance(){
 if(screen==Credits){
  buttons=0;tick();
  if(overlay!=Ending||pc==0x38032)exitRun(Scores);
  return;
 }
 if(screen!=Play)return;
 bool boss=mode==Rush;
 if(boss&&ready){
  buttons=0;transitionAudio(readyFrames-ready,1);--ready;return;
 }
 if(boss&&fade){
  buttons=0;transitionAudio(fade,-1);
  if(--fade)return;
  resultFade=revealFrames;
  if(stage==6){submit(true);exitRun(Scores);}
  else screen=Prize;
  return;
 }
 if(over){
  // Let the original GAME OVER animation, music and palette fade finish.
  // Leave as soon as the display blanks, before the Continue/title path.
  buttons=0;tick();
  if(!m[0xe82601]||pc==0x3815c||menuPage()!=Outside){
   resultFade=revealFrames;
   exitRun(boss?Lost:Scores);
  }
  return;
 }
 if(boss&&!after)ticks++;
 if(after)buttons=0;
 tick();
 if(overlay==Game){
  points=rl(0x627f4);
  if(cheats::playing&&rw(0x381c2)<7)stage=rw(0x381c2);
 }
 if(!after&&(over||(overlay==Game&&cheats::playing&&int16_t(rw(0x62822))<0))){
  over=true;
  if(!boss)submit(false);
  return;
 }
 if(!boss){
  if(overlay==Ending){submit(true);screen=Credits;}
  return;
 }
 auto b=encounter::boss;
 if(!after&&((b.kind==2&&!b.hp)||cleared)){
  stock=int16_t(rw(0x62822));shield=int16_t(rw(0x6282c));option=rw(0x62816)<4;
  weapon=std::min(3u,rw(0x62818));after=1;
 }else if(after)++after;
 // Show destruction at native speed. The Reactor leads into a playable
 // escape instead of an immediate stage clear, so stop as scroll resumes.
 if(after&&(cleared||(stage==4&&rl(0x6ad96)>7950)||after>=360)){
  high=std::max(high,points);
  fade=fadeFrames;
 }
}
void typed(char c){
 if(screen!=Names)return;
 if(c=='\b'){if(!name.empty())name.pop_back();}
 else if(name.size()<10&&keys.find(c)!=View::npos)name.push_back(c);
 notice.clear();
}
void input(int pressed,bool confirm,bool back,bool pause){
 if(resultFade){
  --resultFade;
  if(confirm||back||pause||pressed)resultFade=0;
 }
 int dir=pressed&(1|4)?-1:pressed&(2|8)?1:0;
 switch(screen){
 case Choose:
  if(back){screen=Closed;extras::blocked=true;return;}
  if(dir){cursor=(cursor+dir+3)%3;notice.clear();}
  else if(confirm){
   mode=Mode(cursor);notice.clear();slot=-1;submitted=false;
   if(mode==Board){table=0;read();screen=Scores;}
   else{keyIndex=0;name.clear();screen=Names;}
  }
  break;
 case Names:
  if(back){screen=Choose;notice.clear();return;}
  if(pressed&3)keyIndex=(keyIndex+dir*10+40)%40;
  else if(pressed&12)keyIndex=keyIndex/10*10+(keyIndex%10+dir+10)%10;
  else if(pause||(confirm&&keyIndex==39))begin();
  else if(confirm){typed(keyIndex==38?'\b':keys[keyIndex]);if(name.size()==10)keyIndex=39;}
  break;
 case Scores:
  if(back||confirm){screen=Choose;notice.clear();slot=-1;break;}
  if(dir)table^=1;
  break;
 case Play:
  if(!over&&(pause||back)){
   savedTab=guide::tab;savedRow=guide::selected;
   guide::tab=guide::Visual;guide::selected=guide::resumeRun;
   screen=Pause;
  }
  break;
 case Pause:{
  int row=guide::selected;
  if(back||pause||(confirm&&(row==guide::resumeRun||row==guide::quitRun))){
   guide::tab=savedTab;guide::selected=savedRow;
   if(!back&&!pause&&row==guide::quitRun)exitRun(Choose);
   else screen=Play;
  }else if(pressed&3){
   constexpr int count=std::size(guide::runRows);
   auto index=std::find(std::begin(guide::runRows),std::end(guide::runRows),row)-std::begin(guide::runRows);
   guide::selected=guide::runRows[(index+dir+count)%count];
  }else if(row!=guide::resumeRun&&row!=guide::quitRun){
   guide::pauseInput((pressed&12)|(confirm?64:0));
  }
  break;
 }
 case Prize:if(confirm||pause){stage++;enterBoss();}break;
 case Lost:if(confirm||back)screen=Choose;break;
 case Credits:if(confirm||back||pause)exitRun(Scores);break;
 default:break;
 }
}
void paintSide(){
 if(screen==Credits){
  panelKey(1114,668,92,guide::padPrompts?names().a:"ENTER");
  words(1212,673,"SKIP",sub,2,-2);return;
 }
 if(mode!=Rush)return;
 ox=952;oy=12;titleLogo();
 box(0,header,PW,GH-header,plate);outline(0,header,PW,GH-header,edge);
 center(107,"BOSS RUSH",cyan,3,-1);
 center(142,"BATTLE  0"+to_string(stage+1)+" / 07",ink);
 if(encounter::boss.kind){monitor();}
 center(449,"ELAPSED TIME",sub);
 center(485,clockText(ticks),cyan,3,-1);
 box(18,541,280,1,edge);
 if(!best[0].empty()){
  words(18,565,"BEST",sub,2,-2);
  auto record=clockText(best[0][0].ticks);
  words(298-14*int(record.size()),565,record,fire,2,-2);
 }
 words(18,610,"LIVES LEFT",sub,2,-2);
 words(270,610,number(std::max(0,int(int16_t(rw(0x62822)))+1),2),ink,2,-2);
 for(int i=0;i<7;i++)box(18+40*i,660,36,6,i<stage?fire:i==stage?cyan:rail);
 ox=oy=0;
 if(screen==Play&&(ready||fade))fadeSurface(battleLight());
}
void prompt(int x,View key,View title){
 panelKey(x,665,104,key);label(x+120,670,title);
}
void paint(){
 ox=oy=0;fill_n(surface,CW*CH,bg);
 box(18,16,1244,688,0x0a1724);outline(18,16,1244,688,edge);
 box(46,45,6,26,cyan);words(66,46,screen==Scores?"RANKINGS":"EXTRA MODES",ink,3,-1);
 ox=963;oy=22;titleLogo(false);ox=oy=0;
 box(44,103,1192,1,edge);box(44,651,1192,1,edge);
 View accept=names().a,back=names().b;
 if(screen==Choose){
  constexpr View subtitle[]={"SEVEN FINAL BOSSES","ONE CREDIT CLEAR","LOCAL RECORDS"};
  for(int i=0;i<3;i++){
   int y=133+i*163;bool focus=i==cursor;
   box(46,y,506,144,focus?rail:plate);box(46,y,5,144,focus?cyan:edge);
   if(i==Rush)extras::manualArt::bigeye(69,y+27);
   else extras::manualArt::card(69,y+27,i==Board?9:0,i==Board?0:2);
   words(245,y+36,gameNames[i],focus?ink:soft,3,-1);
   label(246,y+86,subtitle[i],focus?cyan:sub);
  }
  int x=607;
  label(x,152,cursor==Board?"RECORD BOOK":"RULES",cyan);
  words(x,195,gameNames[cursor],ink,4,-2);
  box(x,257,600,1,edge);
  const View details[][4]={
   {"3 LIVES FOR ALL 7 BOSSES","ALL WEAPONS AT LV 1 AND FLANK OPTION","UPGRADES AFTER EVERY VICTORY","ONLY COMPLETE RUNS ARE RANKED"},
   {"ORIGINAL RULES AND NORMAL DIFFICULTY","START ON STAGE 1","NO ASSISTS OR CONTINUES","YOUR SCORE AND LAST STAGE ARE SAVED"},
   {"BOSS RUSH  /  FASTEST TIME","1CC  /  HIGHEST SCORE","TOP 10 IN EACH MODE","ALL MARKS A COMPLETE 1CC RUN"}
  };
  for(int i=0;i<4;i++){box(x,301+i*52,7,7,i==3?orange:cyan);label(x+23,297+i*52,details[cursor][i],i==3?ink:soft);}
  if(!notice.empty())label(x,557,notice,orange);
  else if(cursor==Rush&&!best[0].empty())label(x,555,"BEST   "+clockText(best[0][0].ticks),fire);
  else if(cursor==Credit&&!best[1].empty())label(x,555,"BEST   "+number(best[1][0].score),fire);
  prompt(46,accept,cursor==Board?"VIEW":"SELECT");prompt(1008,back,"BACK");
 }else if(screen==Names){
  label(122,145,gameNames[mode],cyan);
  words(121,188,"PILOT NAME",ink,3,-1);
  label(926,193,"MAX 10 CHARACTERS",sub);
  for(int i=0;i<10;i++){
   int x=122+104*i;
   box(x,244,95,67,plate);box(x,309,95,3,i==int(name.size())?cyan:edge);
   if(i<int(name.size()))words(x+32,261,name.substr(i,1),ink,4,-1);
  }
  for(int i=0;i<40;i++){
   int x=122+104*(i%10),y=348+62*(i/10);
   bool focus=keyIndex==i;
   box(x,y,95,54,focus?cyan:rail);
   mid(x+47,y+19,i==39?"START":i==38?"DEL":keys.substr(i,1),focus?deep:i>=38?orange:ink);
  }
  mid(640,611,notice.empty()?"TYPE A NAME OR USE THE ON-SCREEN KEYBOARD":notice,notice.empty()?soft:orange);
  prompt(46,accept,extras::device==extras::Keys?"START":"INPUT");
  prompt(413,extras::device==extras::Keys?"BKSP":"START",extras::device==extras::Keys?"DELETE":"START RUN");prompt(1008,back,"BACK");
 }else if(screen==Scores){
  for(int i=0;i<2;i++){
   int x=46+i*598;
   box(x,120,590,56,i==table?rail:plate);if(i==table)box(x,174,590,3,cyan);
   mid(x+295,140,i?"1CC   /   SCORE":"BOSS RUSH   /   TIME",i==table?cyan:sub);
  }
  label(104,201,"RANK",sub);label(266,201,"PILOT",sub);if(table)label(666,201,"SCORE",sub);
  label(960,201,table?"STAGE":"TIME",sub);
  for(int i=0;i<rows;i++){
   int y=233+i*36;
   bool recent=submitted&&table==(mode==Credit)&&i==slot;
   if(recent||i%2==0)box(80,y-7,1120,32,recent?rail:plate);
   label(119,y,number(i+1,2),i==0?orange:sub);
   if(i>=int(best[table].size())){label(266,y,"-",edge);continue;}
   auto& e=best[table][i];U color=recent?cyan:ink;
   words(266,y,e.name,color,2,-2,true);if(table)label(666,y,number(e.score),color);
   label(960,y,table?(e.reached==8?"ALL":number(e.reached,2)):clockText(e.ticks),e.reached==8?fire:color);
  }
  if(!notice.empty())mid(640,610,notice,orange);
  else if(submitted&&table==(mode==Credit)){
   auto s=lang::tr(table&&over?"GAME OVER":"ALL")+"   "+name+"   "+(table?number(decimalPoints(points))+(over?"   "+lang::tr("STAGE")+" "+number(stage+1,2):""):clockText(ticks));
   if(lang::index)lang::paint(s,80,606,1120,24,[&](int i,int j){px(i,j,orange);},true);
   else mid(640,610,s,orange);
  }
  else mid(640,610,"LOCAL RANKINGS   /   TOP 10",sub);
  prompt(46,extras::device==extras::Keys?"ARROWS":"D-PAD","CHANGE MODE");prompt(1008,back,"BACK");
 }else{
  bool lost=screen==Lost;
  mid(640,162,gameNames[mode],cyan);
  View heading=lost?"GAME OVER":"BOSS DEFEATED";
  words(640-int(heading.size())*18,215,heading,lost?extras::swap:ink,5,-4);
  auto line=name+"    "+(mode==Rush?clockText(ticks):number(decimalPoints(points)));
  words(640-7*int(line.size()),303,line,soft,2,-2,true);
  if(lost){
   auto s=lang::tr("DEFEATED")+"   "+to_string(stage)+" "+lang::tr("/ 7    RUN NOT RANKED");
   if(lang::index)lang::paint(s,80,431,1120,24,[&](int i,int j){px(i,j,orange);},true);
   else mid(640,435,s,orange);
  }
  else{
   box(321,366,638,138,plate);box(321,366,5,138,fire);
   extras::manualArt::card(355,390,stage<4?3:stage==4?5:4,stage<4?stage:stage==4?1:0);
   label(536,401,"REWARD",fire);words(534,444,rewards[stage],ink,3,-1);
   mid(640,566,"NEXT    BOSS 0"+to_string(stage+2)+"   /   "+atlas::titles[stage+1],soft);
  }
  prompt(46,accept,lost?"BACK":"NEXT BOSS");
 }
 if(resultFade)fadeSurface(1.f-float(resultFade)/revealFrames);
}
}
