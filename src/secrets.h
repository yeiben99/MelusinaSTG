#pragma once
// Included inside extras. Selection never advances the title timer.
bool wink=false;
void setWink(bool on){
 wink=on;
 if(!on)archivePC::extraLives=false;
 if(!title())return;
 ww(0x75b60,on?0x8000:0);
 ww(0x75b5e,on?6:2);
 if(!on&&rw(0x75b6c)>2)ww(0x75b6c,0);
}
namespace vault {
#include "archive_text.h"
enum Item {Wink,Stock,Pods,Theater,Recorder,Library,Music,Logos,Manami,Sushi,Cuts,Count};
constexpr View titles[]={"WINK","WINK EXTRA","OPTION GENERATOR","DEMO THEATER","RECORDING MODE","MY REPLAYS","OPENING MUSIC","DISK ART","PILOT LETTERS","HIDDEN DIALOGUE","CUT CONTENT"};
static_assert(std::size(titles)==Count);
Item item=Wink;
int leaf[Count]={};
constexpr int pageCount[]={1,1,1,7,7,1,2,2,9,4,4};
static_assert(pageCount[Manami]+pageCount[Sushi]+pageCount[Cuts]==std::size(pages));
int count(){return item==Library?std::max(1,int(archivePC::takes.size())):pageCount[item];}
int& current(){
 if(item==Theater||item==Recorder)return archivePC::stage;
 if(item==Library)return archivePC::selected;
 return leaf[item];
}
void enter(){
 item=Wink;archivePC::status.clear();
 archivePC::scan();
}
void navigate(int pressed){
 using namespace archivePC;
 if(!pressed)return;
 int d=(pressed&4)?-1:(pressed&8)?1:0;
 bool ok=pressed&64;
 if(pressed&3){
  item=Item((int(item)+((pressed&1)?Count-1:1))%Count);
  status.clear();return;
 }
 if(!ok&&!d)return;
 if(item<=Pods){
  bool on=item==Wink?wink:item==Stock?extraLives:generator;
  on=d?d>0:!on;
  if(item==Wink)setWink(on);
  if(item==Stock){if(on&&!wink)setWink(true);extraLives=on;}
  if(item==Pods)generator=on;
  return;
 }
 if(item==Music&&d){extraMusic=d>0;return;}
 if(d||item>=Logos){
  current()=(current()+count()+(d?d:1))%count();status.clear();return;
 }
 if(item==Library&&takes.empty())return;
 request=item==Theater?Demo:item==Recorder?Record:item==Library?Replay:None;
 playMovie=true;
}
void paragraph(int y,View text){
 if(lang::index){
  auto translated=lang::get(text);
  int bottom=item>=Manami?568:item==Stock?525:y==247?378:y==460?580:y==396?528:y==406?535:y>=490?636:394;
  int height=24,spacing=30;
  auto rows=lang::wrap(translated,408);
  while(int(rows.size())*spacing>bottom-y&&height>15){
   --height;spacing=height+3;rows=lang::wrap(translated,816*12/height);
  }
  spacing=std::min(spacing,(bottom-y)/std::max(1,int(rows.size())));
  for(auto row:rows){
   lang::paint(row,412,y,816,std::min(height,spacing),[&](int i,int j){px(i,j,ink);},false,0,true);
   y+=row.empty()?spacing/2:spacing;
  }
  return;
 }
 while(!text.empty()){
  auto n=text.find('\n');
  if(n==View::npos)n=text.size();
  if(n>50)n=text.rfind(' ',50);
  if(n==View::npos)n=50;
  if(n){creators::body(412,y,text.substr(0,n));y+=36;}
  else y+=10;
  text.remove_prefix(std::min(n+1,text.size()));
 }
}
void heading(View source,View title){
 box(410,134,5,16,cyan);fitLabel(426,134,660,source,cyan);
 words(408,173,title,ink,3,-1);
 box(410,220,824,1,edge);
}
void selector(View a,View b,bool right){
 for(int i=0;i<2;i++){
  int x=908+i*168;
  box(x,153,158,52,i==right?cyan:rail);
  mid(x+79,171,i?b:a,i==right?deep:soft);
 }
}
void pageNumber(int n,int total){
 string s=to_string(n+1)+" / "+to_string(total);
 label(1232-int(s.size())*14,134,s,orange);
}
void keyLine(int x,int y,int w,View key,View text){
 panelKey(x,y,w,key);label(x+w+18,y+5,text,ink);
}
void footer(View change,View confirm){
 keyLine(46,665,110,device==Keys?"ARROWS":"D-PAD","UP/DOWN  FILE");
 if(lang::index)lang::paint(lang::tr("LEFT/RIGHT")+"  "+lang::tr(change),398,666,324,24,[&](int i,int j){px(i,j,soft);});
 else label(398,670,"LEFT/RIGHT  "+string(change),soft);
 if(!confirm.empty())keyLine(741,665,96,names().a,confirm);
}
void cheatsPage(){
 bool on=item==Wink?wink:item==Stock?archivePC::extraLives:archivePC::generator;
 heading(item==Wink?"X68000 CHEAT":"RECOVERED CODE  /  PC CONTROLS",item==Wink?"STAGE SELECT":item==Stock?"KEEP LIVES":"OPTION GENERATOR");
 selector("OFF","ON",on);
 if(item==Wink){
  paragraph(247,"Choose a starting stage in Configuration. WINK unlocks stages 4 to 7 and expands the rotation of title screen demos.");
  for(int i=0;i<7;i++){
   bool open=i<3||wink;int x=410+i*119;
   box(x,384,110,58,open?rail:plate);
   mid(x+55,405,"0"+to_string(i+1),open?ink:sub);
   box(x,439,110,3,open?(i<3?cyan:fire):edge);
  }
  fitLabel(412,471,812,"HOLD TOGETHER ON THE TITLE SCREEN",cyan);
  panelKey(412,510,94,"CTRL");
  int x=530;
  for(auto key:{"W","I","N","K"}){
   box(x-1,522,11,2,sub);box(x+4,517,2,12,sub);panelKey(x+30,510,46,key);x+=97;
  }
  if(wink&&rw(0x75b6c)>2)fitLabel(412,589,812,"TURNING WINK OFF RESETS THE STARTING STAGE TO 1.",orange);
  else fitLabel(412,589,812,"YAMAMOTO WAS A WINK FAN ACCORDING TO MANAMI.",soft);
 }else if(item==Stock){
  paragraph(247,"After a crash, the ASP returns without spending a life. You can still take damage and lose equipment.\n\nThe original code checks WINK and a second signal. Its original trigger is unknown. This switch supplies the signal during respawn.");
  manualArt::lives(493,549,3);
  label(605,540,"ENABLING THIS ALSO TURNS ON WINK.",orange);
  fitLabel(412,598,812,"SWITCHING WINK OFF ALSO DISABLES THIS TRICK.",soft);
 }else{
  paragraph(247,"A hidden routine reads the two Option keys on the X68000. Generate an Option before you collect one, then cycle through its formations.");
  for(int i=0;i<4;i++)manualArt::card(412+i*208,393,4,i);
  keyLine(412,513,88,device==Keys?"C":names().rb,"CREATE / CYCLE");
  keyLine(842,513,88,device==Keys?"V":device==PlayStation?"R3":"RS","REMOVE");
  fitLabel(412,588,812,"ALL WEAPONS KEEPS AN OPTION EQUIPPED.",soft);
 }
 footer("SET","TOGGLE");
}
void deckPage(){
 using namespace archivePC;
 bool library=item==Library,rec=item==Recorder;
 heading(rec?"ORIGINAL RECORDER  /  PC SAVE":library?"LOCAL RECORDINGS":"X68000  /  EXACT",titles[item]);
 if(library&&takes.empty()){
  paragraph(250,"No recordings yet. Choose Recording Mode, pick a stage and fly a sortie. Your saved runs will appear here.");
  manualArt::card(412,402,9,0);
  if(!status.empty())label(412,586,status,orange);
  footer("TAKE","");return;
 }
 pageNumber(current(),count());
 int i=library?takes[selected].stage:archivePC::stage;
 box(410,245,824,130,plate);
 manualArt::card(428,265,9,i==1?2:i==5?1:0);
 label(602,274,"STAGE 0"+to_string(i+1),cyan);
 words(600,313,atlas::titles[i],ink,3,-1);
 if(library){
  label(413,414,"TAKE "+to_string(int(takes.size())-selected),cyan);
  label(867,414,to_string(seconds(takes[selected].length))+" SECONDS",soft);
  paragraph(460,"Replay your recorded controls on this stage. Your saved takes are in the Replays folder beside Naious.exe.");
 }else if(rec){
  paragraph(396,"Fly with the original rules. Each take saves automatically at 8192 inputs, about 2 min 28 sec. Fire and switch weapons as usual.");
  keyLine(412,535,114,device==Keys?"ESC":"START","SAVE AND RETURN");
 }else{
  paragraph(406,"Watch the original demonstration for this stage. The game plays the controls recorded by EXACT on Disk 0.");
  keyLine(412,548,102,names().b,"RETURN DURING PLAYBACK");
 }
 if(!status.empty())label(412,594,status,status.starts_with("SAVED")?fire:orange);
 footer(library?"TAKE":"STAGE",rec?"RECORD":"PLAY");
}
void mediaPage(){
 if(item==Music){
  bool extra=archivePC::extraMusic;
  heading("SOUND TEST  /  DISK 0","OPENING MUSIC");selector("MUSIC 18","MUSIC 19",extra);
  manualArt::scene(549,354,"OPSC15_3",0x2ece,0,0,256,256,274,206);
  outline(411,250,276,208,edge);
  label(723,283,extra?"OPENING EXTRA VER.":"ORIGINAL OPENING",cyan);
  words(721,332,extra?"MUSIC 19":"MUSIC 18",ink,3,-1);
  label(723,406,extra?"ALTERNATE SCORE":"ORIGINAL SCORE",soft);
  paragraph(492,"The intro normally uses Music 18. Choose 19 to hear the alternate track at startup and in Cinema. Play the opening here to compare.");
  footer("TRACK","PLAY");return;
 }
 if(item==Logos){
  bool alt=leaf[Logos];
  heading("DISK 0  /  TITLE",alt?"NO COPY":"EXACT LOGO");pageNumber(alt,2);
  grid(410,242,824,225);
  box(637,264,370,182,0);
  manualArt::scene(822,355,alt?"EXTITLE2":"EXTITLE",0xfb2,0,0,184,120,368,180);
  paragraph(495,alt?"EXTITLE2 pairs a crossed-out floppy with a Japanese taunt meaning 'novice.' Both pictures survive in the original startup program.":"EXTITLE is the logo shown before the opening. The same disk also holds a second startup image. Turn the page to compare them.");
  footer("IMAGE","NEXT");return;
 }
 int index=(item==Manami?0:item==Sushi?9:13)+current();
 auto& p=pages[index];
 heading(p.source,p.title);pageNumber(current(),count());
 paragraph(246,p.body);
 box(412,573,820,1,edge);
 fitLabel(412,599,812,item==Cuts?"EDITORIAL NOTES  /  DOCUMENTED CUTS AND CHANGES":
       item==Manami?"MANAMI KATAGIRI  /  ENGLISH TRANSLATION":"ENGLISH TRANSLATION  /  HACHI AND THE BOSS",soft);
 footer("PAGE","NEXT");
}
void paint(){
 box(44,122,326,510,plate);
 fitLabel(64,142,226,"HIDDEN FILES",cyan);
 stripes(300,144,4,edge);
 for(int i=0;i<Count;i++){
  int y=176+i*41;
  if(i==item){box(44,y,326,39,rail);box(44,y,5,39,cyan);}
  string number=(i<9?"0":"")+to_string(i+1);
  label(62,y+12,number,i==item?orange:sub);
  fitLabel(107,y+12,235,titles[i],i==item?ink:soft);
  if((i==Wink&&wink)||(i==Stock&&archivePC::extraLives)||(i==Pods&&archivePC::generator)||(i==Music&&archivePC::extraMusic))
    box(348,y+16,7,7,fire);
 }
 if(item<=Pods)cheatsPage();
 else if(item<=Library)deckPage();
 else mediaPage();
}
}
