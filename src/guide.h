#pragma once
// Draw only to the 4:3 presentation layer, never to the emulated video planes.
namespace guide {
using cabinet::GW;
using cabinet::GH;
bool enabled=false;
U layer[GW*GH];
struct Hint {
 int type=-1;
 float x=0,y=0,fade=0,preview=0;
 bool matched=false;
};
Hint hints[2];
int stage=-1,lastX=0,lastY=0;
float vx=0,vy=0;
int shipX=0,shipY=0;
bool shipPresent=false;
float smooth(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
void reset(){
 for(auto& h:hints)h=Hint{};
 stage=-1;vx=vy=0;shipPresent=false;
}
// World coordinates are sampled once per game tick. Camera panning within
// a multi-height sector changes projection, not the velocity of the stage.
void update(){
 if(!enabled||!gameplay()){reset();return;}
 int index=rw(0x381c2);
 int x=int16_t(rw(0x6af04)),y=int16_t(rw(0x6af08));
 if(index!=stage||abs(x-lastX)>64||abs(y-lastY)>64){
  reset();stage=index;lastX=x;lastY=y;
 }
 vx=.80f*vx+.20f*(x-lastX);vy=.80f*vy+.20f*(y-lastY);
 lastX=x;lastY=y;
 int cx=x+int16_t(rw(0x6af8c)),cy=y+int16_t(rw(0x6af90));
 auto pilot=cabinet::pilot(true);
 shipX=pilot.x-cx;shipY=pilot.y-cy;
 shipPresent=pilot.visible&&shipX>=0&&shipX<256&&shipY>=0&&shipY<256;
 for(auto& h:hints)h.matched=false;
 struct Candidate{int type,x,y;float rank;bool preview;};
 std::vector<Candidate> choices;
 if(shipPresent){
  auto& a=atlas::stages[index];
  int level=atlas::difficulty(true);
  for(auto p:atlas::contacts(a,true,level)){
   int u=p.x-cx,v=p.y-cy;
   // The item loop emits each sprite before advancing its slot (42b28).
   // Undo that tick for drawing, especially in the high-speed final stage.
   if(p.active&&!p.carrier){
    if(p.type==0)v--;
    else{u+=int16_t(rw(0x6afd0));v+=int16_t(rw(0x6afd2));}
   }
   // An option is collectible only after the carrier drops it.
   if(p.carrier){u=128;v=24;}
   int margin=std::max({-u,-v,u-255,v-255,0});
   int lead=std::clamp(int(38+14*(std::abs(vx)+std::abs(vy))),48,120);
   if(margin>lead)continue;
   if(!p.active){
    if(p.type==0){
     if(abs(u-128)>lead||abs(v-24)>lead)continue;
     u=128;v=24;
    }else if((u>263&&vx<=0)||(v>263&&vy<=0)||(v< -7&&vy>=0))continue;
   }
   float dx=u-shipX,dy=v-shipY;
   float range=std::hypot(dx,dy);
   // Estimate the time left before a trailing edge passes the object.
   // Include pickup radius. A disappearing slot also starts the fade.
   float exit=1000;
   if(vx>.2f)exit=std::min(exit,(u+8)/vx);
   if(vx<-.2f)exit=std::min(exit,(263-u)/-vx);
   if(vy>.2f)exit=std::min(exit,(v+8)/vy);
   if(vy<-.2f)exit=std::min(exit,(263-v)/-vy);
   // A fast scroll brings an item ahead of us closer, but carries one
   // behind us away. Intersect the two axes' reachable time intervals.
   float earliest=0,latest=exit;
   auto axis=[&](float gap,float speed,float radius){
    constexpr float shipSpeed=3;
    auto bound=[&](float distance,float rate){
     if(rate>0.01f)earliest=std::max(earliest,distance/rate);
     else if(rate<-.01f)latest=std::min(latest,distance/rate);
     else if(distance>0)latest=-1;
    };
    bound(gap-radius,shipSpeed+speed);
    bound(-gap-radius,shipSpeed-speed);
   };
   axis(dx,p.type==0?0:vx,20);
   axis(dy,p.type==0?-1:vy,16);
   if(p.active&&!p.carrier&&(latest<earliest||(p.type==0&&v>245&&dy>30)))continue;
   float rank=range+margin*1.5f-(p.type==5?500:0)-(p.active?50:0);
   for(auto& h:hints)if(h.type==p.type&&std::hypot(h.x-u,h.y-v)<24)rank-=30;
   choices.push_back({p.type,u,v,rank,!p.active||p.carrier||margin>0});
  }
 }
 std::sort(choices.begin(),choices.end(),[](auto& a,auto& b){return a.rank<b.rank;});
 // Keep each object's own fade across the handoff from script to live slot.
 // Never recycle a visible circle for a different pickup.
 for(int i=0;i<std::min(2,int(choices.size()));i++){
  auto p=choices[i];Hint* best=nullptr;float limit=38;
  for(auto& h:hints)if(!h.matched&&h.type==p.type){
   float d=std::hypot(h.x-p.x,h.y-p.y);
   if(d<limit){best=&h;limit=d;}
  }
  if(!best)for(auto& h:hints)if(h.type<0){best=&h;break;}
  if(!best)continue;
  auto& h=*best;
  if(h.type<0)h.preview=p.preview?1.f:0.f;
  h.type=p.type;h.x=p.x;h.y=p.y;h.matched=true;
  h.preview=std::clamp(h.preview+(p.preview?.18f:-.18f),0.f,1.f);
 }
 for(auto& h:hints)if(h.type>=0){
  if(h.matched)h.fade=std::min(1.f,h.fade+1.f/15);
  else{
   h.x-=vx;h.y-=vy;
   h.fade-=1.f/12;
   if(h.fade<.001f)h=Hint{};
  }
 }
}
int w,h;
void pixel(int x,int y,U rgb,int alpha){
 if(U(x)>=U(w)||U(y)>=U(h)||alpha<=0)return;
 layer[y*GW+x]=rgb|(U(std::min(alpha,255))<<24);
}
void rect(int x,int y,int width,int height,U rgb,int alpha=255){
 for(int j=0;j<height;j++)for(int i=0;i<width;i++)pixel(x+i,y+j,rgb,alpha);
}
void text(int x,int y,std::string_view s,U color,int scale=2,int alpha=255){
 if(lang::index&&s.size()>1&&s.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=s.npos){
  lang::label(s,x,y,scale,7*scale,[&](int i,int j){pixel(i,j,color,alpha);});return;
 }
 for(unsigned char c:s){
  for(int j=0;j<8;j++)for(int i=0;i<8;i++)
   if(cabinet::glyph(c,i,j))rect(x+i*scale,y+j*scale,scale,scale,color,alpha);
  x+=7*scale;
 }
}
enum Tab {Visual,Gameplay,Sound,Cheats,TabCount};
constexpr const char* tabs[]={"VISUAL","ASSISTS","AUDIO","CHEATS"};
// Size the frame for the longest tab. Only the rows change on LB/RB.
constexpr int pauseWidth=688,pauseHeight=548,visualRows=9,backgroundRow=6;
int tab=Visual,selected=0;
enum Prompt {NoPrompt,StagePrompt,TitlePrompt};
Prompt prompt=NoPrompt;
bool yes=false;
bool canReturn(){return menuPage()!=Title||pc!=0x3f95e;}
int full=0,vsync=1;
constexpr const char* cheatNames[]={"INFINITE LIVES","INVINCIBILITY","GO TO STAGE","ALL WEAPONS","BIG POWER","GAME SPEED"};
bool* const switches[]={&cheats::infinite,&cheats::invincible,nullptr,&cheats::weapons,&cheats::power,nullptr};
int rows(){return tab==Cheats?6:tab==Gameplay?optionCount:tab==Visual?visualRows:6;}
constexpr int rowHeight(){return 30;}
int rowY(int row){
 // One row grid for all tabs. Only dividers and section titles add space.
 constexpr int step=33;
 if(tab==Gameplay)return 140+step*row+37*(row/3);
 int separators=tab==Visual?(row>=4)+(row>=7):tab==Sound?(row>=2)+(row>=5):0;
 return 107+step*row+7*separators;
}
int* soundVolume(int row){
 if(row==2)return &audio.volume;
 if(row==3)return audio.music.enabled?&audio.music.volume:&audio.fmVolume;
 if(row==4)return audio.music.enabled?&audio.music.fxVolume:&audio.adpcmVolume;
 return nullptr;
}
int* slider(){
 if(tab==Visual&&selected==1)return &crt::strength;
 if(tab==Visual&&selected==backgroundRow)return &backgroundOpacity;
 return tab==Sound?soundVolume(selected):nullptr;
}
void changeTab(int delta){
 tab=(tab+delta+TabCount)%TabCount;
 selected=0;audio.listen(false);
 if(tab==Cheats)cheats::stage=gameplay()?rw(0x381c2):0;
}
// Ranked runs share the display controls, but never expose game layout,
// background visibility or gameplay settings. The two endpoints are actions.
constexpr int resumeRun=-1,quitRun=visualRows;
constexpr int runRows[]={resumeRun,0,1,2,3,7,8,quitRun};
bool runPause(){return ranked::screen==ranked::Pause;}
bool runFilter(int row){return row>=0&&row<=3;}
bool lockedRow(int row){
 if(tab==Sound)return (row==1&&audio.music.enabled)||(row==0&&!audio.music.available());
 return centered()&&(tab==Gameplay||(tab==Visual&&row==5));
}
Prompt confirmChoice(int pressed){
 if(pressed&32)prompt=NoPrompt;
 else if(pressed&15)yes=(pressed&8)&&!(pressed&4);
 else if(pressed&64){
  Prompt result=yes?prompt:NoPrompt;
  prompt=NoPrompt;
  return result;
 }
 return NoPrompt;
}
void pauseInput(int pressed){
 if(pressed&3){
  int count=rows()+int(canReturn());
  selected=(selected+(pressed&1?count-1:1))%count;
  return;
 }
 if(selected==rows()){
  if(canReturn()&&(pressed&64)){audio.listen(false);yes=false;prompt=TitlePrompt;}
  return;
 }
 if(lockedRow(selected)||!(pressed&(4|8|64)))return;
 int delta=pressed&4?-1:1;
 auto toggle=[&](bool on){return pressed&4?false:pressed&8?true:!on;};
 if(tab==Cheats){
  if(auto setting=switches[selected])*setting=toggle(*setting);
  else if(selected==2){
   if(pressed&64){yes=false;prompt=StagePrompt;}
   else cheats::stage=(cheats::stage+delta+7)%7;
  }else cheats::speed=pressed&64?4:std::clamp(cheats::speed+delta,2,8);
  return;
 }
 if(tab==Gameplay){options[selected].change(pressed);return;}
 if(int* value=slider()){
  int initial=tab==Visual?(selected==1?55:100):selected==2?80:100;
  int step=value==&backgroundOpacity?25:5;
  *value=pressed&64?initial:std::clamp(*value+delta*step,0,100);
 }else if(tab==Visual){
  switch(selected){
   case 0:crt::scan=(crt::scan+delta+3)%3;break;
   case 2:crt::mask=(crt::mask+delta+3)%3;break;
   case 3:crt::curve=(crt::curve+delta+3)%3;break;
   case 4:cycleSide(delta);break;
   case 5:cycleHud(delta);break;
   case 7:full=toggle(full);break;
   case 8:vsync=toggle(vsync);break;
  }
 }else if(selected==0){
  audio.music.enabled=!audio.music.enabled;
 }else if(selected==1){
  audio.profile=(audio.profile+delta+Audio::ProfileCount)%Audio::ProfileCount;
 }else audio.listen(toggle(audio.listening));
}
void pauseMenu(){
 using namespace cabinet;
 constexpr int margin=24,indent=44,mid=pauseWidth/2,rightEdge=pauseWidth-margin;
 constexpr int footer=460,footerH=68,infoLeft=88;
 constexpr U panel=0x0b1927,well=0x07121d,muted=0x9ab3c5;
 int x=(w-pauseWidth)/2,y=(h-pauseHeight)/2;
 std::fill_n(layer,GW*h,0x8103070eu);
 auto box=[&](int left,int top,int width,int height,U color){
  rect(x+left,y+top,width,height,color);
 };
 auto print=[&](int left,int top,std::string_view s,U color){
  if(lang::index&&left==infoLeft&&top>=footer){
   lang::paint(lang::dynamic(s),x+left,y+top-4,rightEdge-left-10,24,[&](int i,int j){pixel(i,j,color,255);});
  }else text(x+left,y+top,s,color);
 };
 auto centerText=[&](int cx,int top,std::string_view s,U color){
  if(lang::index){
   int width=cx==540?184:top==67?120:std::max(80,14*int(s.size()));
   int height=lang::asian()?20:24;
   lang::paint(lang::dynamic(s),x+cx-width/2,y+top+8-height/2,width,height,[&](int i,int j){pixel(i,j,color,255);},true);
  }else print(cx-7*int(s.size()),top,s,color);
 };
 auto keycap=[&](int left,int top,int width,std::string_view key){
  cabinet::keycap(left,top,width,key,box,print);
 };
 box(0,0,pauseWidth,pauseHeight,edge);box(1,1,pauseWidth-2,pauseHeight-2,panel);
 box(margin,18,5,24,cyan);box(margin+9,18,5,24,cyan);
 text(x+indent+6,y+18,"PAUSED",ink,3);
 bool run=runPause();
 if(run){
  std::string_view mode=ranked::mode==ranked::Rush?"BOSS RUSH":"1CC";
  print(rightEdge-20-int(mode.size())*14,22,mode,cyan);
  auto action=[&](int row,int top,std::string_view s){
   bool focus=selected==row;
   box(margin,top,rightEdge-margin,36,focus?0x173445:well);
   if(focus)box(margin,top,4,36,cyan);
   print(indent,top+10,s,focus?ink:muted);
  };
  action(resumeRun,62,"RESUME");
  action(quitRun,395,"QUIT RUN");
  print(indent,124,"DISPLAY",cyan);
  box(162,132,rightEdge-182,1,edge);
  box(indent,289,rightEdge-20-indent,1,edge);
 }else if(canReturn()&&!prompt){
  bool focused=selected==rows();
  int left=rightEdge-284;
  box(left,12,284,34,focused?cyan:edge);
  box(left+2,14,280,30,focused?0x173445:panel);
  // A single Up from the top row reaches this shared action.
  for(int j=0;j<7;j++)box(left+20-j,23+j,2*j+1,1,focused?cyan:sub);
  box(left+19,30,3,6,focused?cyan:sub);
  print(left+51,21,"RETURN TO TITLE",focused?ink:muted);
 }
 if(!run){
 constexpr int tabLeft=margin+64,tabW=(pauseWidth-2*tabLeft)/TabCount;
 keycap(margin,62,48,padPrompts?"LB":"Q");
 keycap(rightEdge-48,62,48,padPrompts?"RB":"E");
 box(tabLeft,94,tabW*TabCount,1,edge);
 for(int i=0;i<TabCount;++i){
  int left=tabLeft+i*tabW;
  if(i==tab){box(left,56,tabW,38,0x123142);box(left,92,tabW,3,cyan);}
  centerText(left+tabW/2,67,tabs[i],i==tab?cyan:sub);
 }
 }
 // Informational content has its own well, separate from the focus bar.
 // The second line can contain a shortcut, a note or the hitbox legend.
 auto info=[&](std::string_view message,bool two=false,bool caution=false){
  U accent=caution?orange:0x84bfdc;
  box(margin,footer,rightEdge-margin,footerH,well);
  box(margin,footer,rightEdge-margin,1,edge);
  int cx=indent+8,cy=footer+footerH/2;
  for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){
   int r=i*i+j*j;
   if(r<=144&&r>=100)pixel(x+cx+i,y+cy+j,accent,255);
  }
  box(cx-1,cy-7,3,caution?9:3,accent);
  box(cx-1,cy+(caution?4:-2),3,caution?3:9,accent);
  box(infoLeft-13,footer+13,1,footerH-26,0x22394b);
  print(infoLeft,footer+(two?11:26),message,caution?orange:muted);
 };
 auto note=[&](std::string_view s){print(infoLeft,footer+39,s,muted);};
 int hintX=infoLeft;
 auto hint=[&](std::string_view key,std::string_view action){
  int width=std::max(32,14*int(key.size())+16);
  keycap(hintX,footer+33,width,key);
  print(hintX+width+10,footer+38,action,ink);
  hintX+=width+10+14*int(action.size())+28;
 };
 const char* accept=padPrompts?"A":"ENTER";
 auto preview=[&](){hint(padPrompts?"X":"SHIFT","HOLD TO PREVIEW");};
 if(prompt){
  bool leave=prompt==TitlePrompt;
  char question[32];snprintf(question,sizeof question,"JUMP TO STAGE %02d?",cheats::stage+1);
  centerText(mid,157,leave?"KEEP SETTINGS AND HIGH SCORE":question,orange);
  std::string_view target=leave?"RETURN TO TITLE?":atlas::titles[cheats::stage];
  text(x+mid-int(target.size())*14,y+201,target,ink,4);
  for(int i=0;i<2;++i){
   int cx=mid+(i?104:-104);bool focus=i==yes;
   box(cx-88,309,176,52,focus?cyan:edge);
   box(cx-86,311,172,48,focus?0x173445:deep);
   centerText(cx,327,i?"YES":"NO",focus?cyan:sub);
  }
  info(leave?"CURRENT RUN AND REWIND WILL BE LOST":cheats::inRun()?"CURRENT STAGE PROGRESS WILL BE LOST":"START A NEW RUN AT THIS STAGE",true,true);
  hint(accept,"CONFIRM");hint(padPrompts?"B":"ESC","CANCEL");
  return;
 }
 static constexpr const char* displayNames[]={"SCANLINES","INTENSITY","PHOSPHOR MASK","CURVATURE","GAME SIDE","HUD","BACKGROUND OPACITY","FULLSCREEN","V-SYNC"};
 static constexpr const char* soundNames[]={"SOUNDTRACK","PROFILE","MASTER VOLUME","FM VOLUME","ADPCM VOLUME","PREVIEW"};
 if(tab==Gameplay){
  auto heading=[&](int row,std::string_view label){
   int top=rowY(row)-27;
   print(indent,top,label,0x78a9bf);
   int line=indent+14*int(label.size())+16;
   box(line,top+8,rightEdge-20-line,1,edge);
  };
  heading(0,"ON-SCREEN GUIDES");
  heading(3,"SHIP AND CONTROLS");
  heading(6,"STAGE TRANSITION");
 }
 if(!run&&(tab==Visual||tab==Sound)){
  for(int row:{tab==Visual?4:2,tab==Visual?7:5}){
   int line=(rowY(row-1)+rowHeight()+rowY(row))/2;
   box(indent,line,rightEdge-20-indent,1,0x21384a);
  }
 }
 for(int row=0;row<rows();row++){
  if(run&&!runFilter(row)&&row!=7&&row!=8)continue;
  int top=run?(row<4?150+33*row:300+33*(row-7)):rowY(row),cy=top+rowHeight()/2;
  bool focus=row==selected,dim=false,left=true,right=true;
  const char* name;
  std::string_view label;
  char number[16];
  int value=-1;
  if(tab==Gameplay){
   const auto& option=options[row];
   name=option.name;label=option.label();dim=!option.active();
   if(option.toggle){left=!dim;right=dim;}
  }else if(tab==Visual){
   name=displayNames[row];
   if(row==0){label=crt::scans[crt::scan];dim=!crt::scan;}
   if(row==1)value=crt::strength;
   if(row==2){label=crt::masks[crt::mask];dim=!crt::mask;}
   if(row==3){label=crt::curves[crt::curve];dim=!crt::curve;}
   if(row==4)label=centered()?(lang::index?"CENTER":"OFF"):gameSide==GameSide::Right?"RIGHT":"LEFT";
   if(row==5)label=modes[hudMode];
   if(row==backgroundRow)value=backgroundOpacity;
   if(row>=7){left=row==7?full:vsync;right=dim=!left;label=dim?"OFF":"ON";}
  }else if(tab==Cheats){
   name=cheatNames[row];
   if(auto setting=switches[row]){
    left=*setting;right=dim=!left;label=dim?"OFF":"ON";
   }else if(row==2){
    snprintf(number,sizeof number,"STAGE %02d",cheats::stage+1);label=number;
   }else{
    snprintf(number,sizeof number,"%d%%",cheats::speed*25);label=number;
    left=cheats::speed>2;right=cheats::speed<8;
   }
  }else{
   name=soundNames[row];
   if(audio.music.enabled&&row==3)name="MUSIC VOLUME";
   if(audio.music.enabled&&row==4)name="SFX VOLUME";
   if(row==0)label=audio.music.enabled?"BIG BAND":"X68000";
   else if(row==1)label=Audio::names[audio.profile];
   else if(row==5){
    left=audio.listening;right=audio.available&&!left;dim=!left;
    label=!audio.available?"NO AUDIO":left?"PLAYING":"OFF";
   }else{
    value=*soundVolume(row);
   }
  }
  if(value>=0){
   snprintf(number,sizeof number,"%d%%",value);label=number;
   left=value>0;right=value<100;dim=value==0;
   if(tab==Visual&&row==backgroundRow&&dim)label="OFF";
  }
  bool locked=lockedRow(row);
  if(locked)dim=true;
  if(focus){
   box(margin,top,rightEdge-margin,rowHeight(),locked?0x14293a:0x173445);
   box(margin,top,4,rowHeight(),cyan);
  }
  U tint=locked?0x688597:focus?ink:0xb0c6d6;
  if(lang::index)lang::paint(lang::get(name),x+indent,y+cy-12,value>=0?262:364,24,[&](int i,int j){pixel(i,j,tint,255);});
  else print(indent,cy-8,name,tint);
  if(value>=0){
   int segments=tab==Visual&&row==backgroundRow?4:20;
   int step=100/segments;
   for(int i=0;i<segments;i++)
    box(316+i*step,cy-5,step-(segments==4?4:2),10,i*step<value?cyan:edge);
  }
  constexpr int valueCenter=540,arrowGap=102;
  centerText(valueCenter,cy-8,label,locked?0x688597:dim?sub:cyan);
  if(focus&&!locked)for(int i=0;i<8;i++){
   box(valueCenter-arrowGap+i,cy-i,2,2*i+1,left?cyan:edge);
   box(valueCenter+arrowGap-i,cy-i,2,2*i+1,right?cyan:edge);
  }
 }
 if(run&&selected==resumeRun){
  info("RESUME THE CURRENT RUN",true);
  hint(accept,"RESUME");
 }else if(run&&selected==quitRun){
  info("THIS RUN WILL NOT BE SAVED",true,true);
  hint(accept,"QUIT RUN");
 }else if(selected==rows()){
  info("RETURN WITHOUT CLOSING NAIOUS",true);
  hint(accept,"SELECT");
 }else if(tab==Sound&&lockedRow(selected)){
  info(selected==0?"BIG BAND NOT INSTALLED":"PROFILES APPLY TO X68000 ONLY");
 }else if(lockedRow(selected)){
  info(tab==Gameplay?"GAME SIDE OFF DISABLES ALL ASSISTS":
       "CENTERED VIEW USES THE ORIGINAL HUD",true,true);
  note("SET GAME SIDE TO LEFT OR RIGHT");
 }else if(tab==Visual){
  constexpr const char* tips[]={
   "SIMULATE CRT SCANLINES","ADJUST SCANLINE STRENGTH","SIMULATE THE CRT PHOSPHOR PATTERN",
   "ADJUST THE CURVE OF THE SCREEN",nullptr,"PLACE THE HUD INSIDE OR OUTSIDE",
   "DIM ONLY THE PARALLAX BACKGROUNDS",
   "USE THE ENTIRE DISPLAY","SYNC FRAMES TO THE DISPLAY REFRESH"
  };
  if(selected==4){
   info(centered()?"CENTERED VIEW WITH ORIGINAL HUD":"OFF CENTERS THE GAME WITH HUD IN",true,true);
   note(centered()?"SIDE PANEL AND ALL ASSISTS DISABLED":"OFF DISABLES SIDE PANEL AND ASSISTS");
  }else if(selected==1&&!crt::scan){
   info("ENABLE SCANLINES TO SEE INTENSITY",true);
   hint(accept,"RESET");
  }else{
   info(tips[selected],selected<7);
   if(selected<7)preview();
   if(slider())hint(accept,"RESET");
  }
 }else if(tab==Gameplay){
  switch(selected){
   case 0:info("MARK NEARBY ITEMS AND EXTRA LIVES");break;
   case 1:{
    info("HITBOX COLORS",true);
    int pos=infoLeft;
    auto key=[&](std::string_view name,U color){
     box(pos,footer+42,10,10,color);
     print(pos+18,footer+39,name,ink);
     pos+=18+14*int(name.size())+20;
    };
    key("SHIP",collision::pilot);key("SHOTS",collision::shot);key("ENEMIES",collision::enemy);
    key("BULLETS",collision::bullet);key("WALLS",collision::wall);
    break;
   }
   case 2:
    info("WARN OF INCOMING WAVES AND TRAPS",true);
    note("ABOUT 2 SEC AHEAD   EXCLUDES BULLETS");break;
   case 3:
    info("REDUCE THE AREA THAT CAN BE HIT",true);
    note(collision::small?"REDUCED TARGET   2 X 2 CORE":"ORIGINAL HITBOX");break;
   case 4:
    info("SLOW ONLY YOUR SHIP",true);
    hint(padPrompts?"LB":"SHIFT","HOLD FOR HALF SPEED");break;
   case 5:
    info(archivePC::generator?"ARCHIVE GENERATOR ACTIVE":"REQUIRES AN EQUIPPED OPTION",true);
    hint(padPrompts?"RB":"C","CYCLE OPTION FORMATION");break;
   case 6:
    info("START THE NEXT STAGE IMMEDIATELY",true);
    note("SKIP CLEAR SCREEN AND BRIEFING");break;
  }
 }else if(tab==Sound){
  constexpr const char* profiles[]={"STEREO LINE OUTPUT","BUILT-IN MONO SPEAKER","STEREO MONITOR SPEAKERS","FRONT HEADPHONE JACK","RAW CHIP MIX"};
  constexpr const char* mix[]={"ADJUST OVERALL OUTPUT LEVEL","ADJUST THE FM SYNTHESIZER LEVEL","ADJUST THE SAMPLED AUDIO LEVEL"};
  if(selected==0)info("CHOOSE THE GAME SOUNDTRACK");
  else if(selected==1)info(profiles[audio.profile]);
  else if(selected==5)info(audio.available?"LOOP RECENT GAME AUDIO":"AUDIO PREVIEW UNAVAILABLE");
  else{
   const char* text=mix[selected-2];
   if(audio.music.enabled&&selected==3)text="ADJUST THE MUSIC LEVEL";
   if(audio.music.enabled&&selected==4)text="ADJUST THE SOUND EFFECTS LEVEL";
   info(text,true);hint(accept,"RESET VOLUME");
  }
 }else{
  constexpr const char* tips[]={"RESPAWN WITHOUT LOSING A LIFE","TAKE NO DAMAGE",nullptr,nullptr,"ONE HIT PER VULNERABLE TARGET","MUSIC KEEPS ITS NORMAL PITCH"};
  if(selected==2){info(atlas::titles[cheats::stage],true);hint(accept,"SELECT STAGE");}
  else if(selected==3){
   info("KEEP MAX WEAPONS AND OPTION ON DEATH",true);
   note("SHIELDS STILL REQUIRE PICKUPS");
  }
  else if(selected==5){info(tips[selected],true);hint(accept,"RESET TO 100%");}
  else info(tips[selected]);
 }
}
void hitboxes(){
 using namespace collision;
 int cx=panX(),cy=panY();
 auto outline=[&](Box b,int alpha){
  int l=((b.x-cx)*w+128)>>8,t=((b.y-cy)*h+128)>>8;
  // Scale moving boxes at a constant size. Static tiles share exact edges.
  int r=b.color==wall?((b.x+b.w-cx)*w+128)>>8:l+((b.w*w+128)>>8);
  int bottom=b.color==wall?((b.y+b.h-cy)*h+128)>>8:t+((b.h*h+128)>>8);
  if(b.color==bullet){--l;--t;++r;++bottom;}
  if(l>=w||t>=h||r<=0||bottom<=0||r<=l||bottom<=t)return;
  if(show==Filled){
   // Separate the amber point from bright yellow and orange bullet sprites.
   if(b.color==bullet){
    for(int y=std::max(t-1,0);y<=std::min(bottom,h-1);y++)
     for(int x=std::max(l-1,0);x<=std::min(r,w-1);x++)
      if((x<l||x==r||y<t||y==bottom)&&!layer[y*GW+x])pixel(x,y,cabinet::bg,146);
   }
   // One translucent layer. Keep guides and previous outlines legible
   // and never accumulate opacity where multiple boxes overlap.
   U opacity=b.color==wall?40:b.color==bullet?100:b.color==pilot?84:66;
   U fill=(opacity<<24)|b.color;
   int x0=std::max(l+1,0),x1=std::min(r-1,w);
   for(int y=std::max(t+1,0);y<std::min(bottom-1,h);y++){
    U* row=layer+y*GW;
    for(int x=x0;x<x1;x++)if((row[x]>>24)<=opacity)row[x]=fill;
   }
   alpha=std::min(alpha,195);
  }
  rect(l,t,r-l,1,b.color,alpha);rect(l,bottom-1,r-l,1,b.color,alpha);
  rect(l,t,1,bottom-t,b.color,alpha);rect(r-1,t,1,bottom-t,b.color,alpha);
 };
 // Coalesce equal runs vertically too. This keeps large solid walls and
 // multi-cell cores legible without drawing internal grid lines.
 auto grid=[&](int left,int top,auto at,U color,int alpha){
  struct Run{Box b;int id;};
  auto emit=[&](Run r){outline(color==enemy?visibleEnemy(r.b,r.id):r.b,alpha);};
  // Include one extra cell wherever a shifted box can cross the viewport.
  int margin=color==enemy?8:0;
  Run prev[35],next[35];int count=0;
  for(int y=top-margin;y<cy+256+margin;y+=8){
   int n=0;
   for(int x=left-margin;x<cx+256+margin;){
    int id=at(x,y);
    if(!id){x+=8;continue;}
    int first=x;do{x+=8;}while(x<cx+256+margin&&at(x,y)==id);
    Box b{first,y,x-first,8,color};
    for(int k=0;k<count;k++)if(prev[k].id==id&&prev[k].b.x==first&&prev[k].b.w==b.w){
     b.y=prev[k].b.y;b.h+=prev[k].b.h;prev[k].id=0;break;
    }
    next[n++]={b,id};
   }
   for(int k=0;k<count;k++)if(prev[k].id)emit(prev[k]);
   std::copy_n(next,n,prev);count=n;
  }
  for(int k=0;k<count;k++)emit(prev[k]);
 };
 for(bool second:{false,true}){
  Terrain layer(second);if(!layer.enabled())continue;
  grid(cx-((cx+layer.dx)&7),cy-((cy+layer.dy)&7),
       [&](int x,int y){return layer.material(x,y);},wall,183);
 }
 grid(gridX(cx),gridY(cy),[](int x,int y){return m[0x6282e + cell(x,y)];},enemy,225);
 for(auto& check:checks){
  Box b=visible(check);outline(b,b.color==shot?208:255);
 }
 if(m[0x627e8]==1)outline(visibleShip(),rl(0x627fe)==0x38fb6?255:116);
}
void icon(int x,int y,int type,U tint,int opacity){
 if(type==5){
  constexpr int heart[]={0x66,0xff,0xff,0xff,0x7e,0x3c,0x18};
  for(int j=0;j<7;j++)for(int i=0;i<8;i++)if(heart[j]&(128>>i))
   rect(x-12+3*i,y-10+3*j,3,3,tint,opacity);
 }else text(x-11,y-11,std::string_view(cabinet::labels[type],1),tint,3,opacity);
}
void drawHint(const Hint& hint){
 const U tint=cabinet::colors[hint.type];
 const float opacity=smooth(hint.fade);
 const float sx=w/256.f,sy=h/256.f;
 int radius=w/32+3;
 int edge=radius+4,top=edge+(outsideHud()?0:int(12*sy)),bottom=h-edge-(outsideHud()?0:int(18*sy));
 int x=std::clamp(int(hint.x*sx+.5f),edge,w-edge);
 int y=std::clamp(int(hint.y*sy+.5f),top,bottom);
 float off=std::max(std::abs(x-hint.x*sx),std::abs(y-hint.y*sy));
 float preview=std::max(hint.preview,smooth((off-5)/15));
 // Begin just beyond the ship and leave space around the ring. Never
 // draw across the HUD, and soften the guide as the ship arrives.
 float u=shipX*sx,v=shipY*sy;
 float dx=x-u,dy=y-v,dist=std::hypot(dx,dy);
 if(shipPresent&&dist>radius+46){
  float tx=dx/dist,ty=dy/dist;
  float start=std::hypot(tx*16*sx,ty*9*sy)+4;
  for(float k=start;k<dist-radius-8;k+=17){
   float a=opacity*smooth((k-start+12)/35);
   int cx=int(std::round(u+k*tx)),cy=int(std::round(v+k*ty));
   // Rounded dashes with a faint keyline on bright terrain.
   for(int j=cy-6;j<=cy+6;j++)for(int i=cx-6;i<=cx+6;i++){
    if(j<=top-edge+2||j>=bottom+edge-2)continue;
    float t=std::clamp((i-cx)*tx+(j-cy)*ty,-3.f,3.f);
    float d=std::hypot(i-cx-t*tx,j-cy-t*ty);
    if(d<1.6f)pixel(i,j,tint,int(138*a*std::min(1.f,1.6f-d)));
    else if(d<2.4f)pixel(i,j,cabinet::deep,int(64*a*(2.4f-d)));
   }
  }
 }
 // The prediction has a dark translucent well. Once inside the frame,
 // the original item sprite is the icon; its centre stays unobstructed.
 for(int j=-radius-3;j<=radius+3;j++)for(int i=-radius-3;i<=radius+3;i++){
  float r=std::sqrt(float(i*i+j*j)),d=std::abs(r-radius);
  if(d<1.6f)pixel(x+i,y+j,tint,int(212*opacity*std::min(1.f,1.6f-d)));
  else if(d<3)pixel(x+i,y+j,cabinet::deep,int(90*opacity*(3-d)));
  else if(r<radius&&preview>0)pixel(x+i,y+j,cabinet::deep,int(152*opacity*preview));
 }
 if(preview>0)icon(x,y,hint.type,tint,int(240*opacity*preview));
}
// Screen-space assistance. Only the anchor follows the tube curvature.
// The badge, punctuation and pointer stay upright and free of CRT filtering.
void drawWarning(const alerts::Mark& mark,float prior,bool curved){
 using namespace alerts;
 bool inside=mark.edge==Inside,launch=mark.kind==Launch;
 bool closing=mark.kind==Wall||mark.kind==Press;
 float t=mark.seconds;
 float fade=mark.alpha*smooth((2.f-t)/.18f)*smooth((t+.14f)/.16f);
 if(fade<=0)return;
 float focus=inside||closing||mark.kind==Fall?1.f:smooth((.15f-prior)/.24f);
 // Extra spacing and a stronger colour pulse as the danger approaches.
 float urgent=smooth((1.1f-t)/.95f);
 float pulse=.5f+.5f*std::cos(9.f*t-3.f*urgent+3.f);
 float scale=w/928.f;
 int r=int((inside?16:19)*scale+.5f),pad=r+6;
 int x=std::clamp((mark.x*w+128)/256,pad,w-pad);
 int y=std::clamp((mark.y*h+128)/256,pad+(outsideHud()?0:h*12/256),h-pad-(outsideHud()?0:h*18/256));
 if(curved){
  float u=2.f*x/w-1,v=2.f*y/h-1;
  float bend=crt::tubeBend(crt::curve),zoom=crt::tubeZoom(bend);
  x=int(.5f*w*(1+u*(1-bend*v*v)/zoom)+.5f);
  y=int(.5f*h*(1+v*(1-.85f*bend*u*u)/zoom)+.5f);
 }
 constexpr U ink=0x100c19,white=0xffffff;
 U red=0xe21138+U(23*pulse)*0x10000+U(24*pulse)*256;
 // Smooth the two contrasting outlines even when the game uses nearest scaling.
 auto mix=[](U a,U b,float t){
  U k=U(std::clamp(t,0.f,1.f)*256);
  return ((((a&0xff00ff)*(256-k)+(b&0xff00ff)*k)>>8)&0xff00ff)
        |((((a&0xff00)*(256-k)+(b&0xff00)*k)>>8)&0xff00);
 };
 auto paint=[&](int px,int py,float d,float opacity,U fill){
  if(d>=3.5f)return;
  U color=mix(mix(fill,white,d+1.5f),ink,d-1.f);
  pixel(px,py,color,int(255*opacity*std::min(1.f,3.5f-d)));
 };
 // A broad, soft pulse draws the eye without flashing the glyph. The
 // narrow warm rim lights first, followed by a wider red bloom.
 float core=11.f+(r-11)*focus;
 float reach=scale*(18+10*pulse+7*urgent);
 float intensity=fade*(.62f+.38f*focus)*(.62f+.38f*pulse);
 int radius=int(core+reach+5);
 int top=outsideHud()?0:h*12/256,bottom=outsideHud()?h:h-h*18/256;
 for(int j=std::max(-radius,top-y);j<=std::min(radius,bottom-y-1);j++){
  float band=outsideHud()?1.f:smooth(std::min(y+j-top,bottom-1-y-j)/10.f);
  for(int i=std::max(-radius,-x);i<=std::min(radius,w-x-1);i++){
   float dx=std::max(0.f,std::abs(i)-core*.5f);
   float dy=std::max(0.f,std::abs(j)-core*.5f);
   float dist=std::sqrt(dx*dx+dy*dy)-core*.5f-3;
   if(dist>reach)continue;
   float halo=std::max(0.f,1.f-std::max(0.f,dist)/reach);
   float rim=smooth(1.f-std::abs(dist)/8.f);
   U a=U(band*intensity*(170*halo*halo+76*rim));
   // Never erase a brighter pulse, the direction symbol or another guide.
   U& dst=layer[(y+j)*GW+x+i];
   if(a>(dst>>24))dst=(a<<24)|mix(0xff0729,0xff9372,rim*(.44f+.56f*pulse));
  }
 }
 if(closing){
  // Striped tabs distinguish moving terrain from an enemy entrance.
  for(int side:{-1,1})for(int i=r;i<=r+18;i++)for(int j=-5;j<=5;j++){
   int stripe=(i+j/2+8)%9;
   U col=abs(j)>=4||i>=17+r?ink:stripe<5?red:white;
   pixel(x+i*side,y+j,col,int(246*fade));
  }
 }
 if(!inside||launch){
  int dx=(mark.edge==Left)-(mark.edge==Right)-int(launch);
  int dy=(mark.edge==Top)-(mark.edge==Bottom);
  float offset=(r+8+(2+2*urgent)*pulse)*focus;
  // Later lanes retain a high-contrast chevron until their badge opens.
  for(int j=-14;j<=14;j++)for(int i=-12;i<=14;i++){
   float along=i-5.f+std::abs(j)*.78f;
   float d=std::max(std::abs(along)*.79f-3.5f,std::abs(j)-10.f);
   int pos=i+int(offset+.5f);
   paint(x+dx*pos+dy*j,y+dy*pos+dx*j,d,fade,red);
  }
  if(focus==0)return;
 }
 // A rounded red tile with a bold white exclamation mark, independent of
 // the original bitmap font. Keep the centre solid on busy backgrounds.
 float corner=r*.46f;
 for(int j=-r-4;j<=r+4;j++)for(int i=-r-4;i<=r+4;i++){
  float u=std::max(0.f,std::abs(i)-r+corner),v=std::max(0.f,std::abs(j)-r+corner);
  float d=std::sqrt(u*u+v*v)-corner;
  float stem=std::max(std::abs(i)-.16f*r,std::abs(j+.235f*r)-.345f*r);
  float dot=std::sqrt(i*i+(j-.435f*r)*(j-.435f*r))-.17f*r;
  paint(x+i,y+j,d,fade*focus,mix(red,white,.5f-std::min(stem,dot)));
 }
}
// If the CRT has already consumed world-space guides, reuse their upload
// buffer for a flat final pass. Otherwise draw on the existing overlay.
bool overlay(bool menu,bool filtered,bool guides){
 if(movies::playing())return false;
 if(menu)return guides;
 if(ranked::rush()&&ranked::transition())return true;
 bool keep=guides&&!filtered;
 if(centered()||!alerts::enabled||alerts::marks.empty())return keep;
 if(!keep)std::fill_n(layer,GW*h,0u);
 // Only expand the next wave on a crowded edge, leaving later lanes
 // as illuminated chevrons. The earliest arrival is drawn on top.
 for(auto it=alerts::marks.rbegin();it!=alerts::marks.rend();++it){
  float prior=-1;
  for(const auto& m:alerts::marks){
   if(m.seconds>=it->seconds)break;
   if(m.edge==it->edge)prior=m.seconds;
  }
  drawWarning(*it,prior,filtered&&crt::curve);
 }
 return true;
}
bool render(bool paused){
 w=cabinet::gameW();h=cabinet::gameH();
 if(movies::playing())return false;
 if(paused){pauseMenu();return true;}
 if(centered())return false;
 bool boxes=collision::show&&encounter::active();
 bool hintsOn=enabled&&(hints[0].type>=0||hints[1].type>=0);
 if(!boxes&&!hintsOn)return false;
 std::fill_n(layer,GW*h,0u);
 if(hintsOn)for(auto& hint:hints)if(hint.type>=0)drawHint(hint);
 if(boxes)hitboxes();
 return true;
}
U blend(U under,int i,int j){
 U over=layer[j*GW+i],a=over>>24;
 if(!a)return under;
 U result=0;
 for(int k:{0,8,16})result|=((((over>>k)&255)*a+((under>>k)&255)*(255-a))/255)<<k;
 return result;
}
}
