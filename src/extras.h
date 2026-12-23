#pragma once
#include <png.h>
// PC-only screens. Keep the title selection and X68000 video planes intact.
namespace extras {
using namespace cabinet;
using View=std::string_view;
enum Device {Keys,Xbox,PlayStation,Switch};
Device device=Keys;
enum Focus {Stock,ExtraModes,Library,Language};
Focus focused=Stock;
bool opened=false;
enum Section {Controls,Manual,Creators,Secrets,Cinema,SectionCount};
Overlay movie=DiskLogo;
bool playMovie=false;
Section section=Controls;
int page=0;
constexpr U plate=0x0c1d2c,rail=0x183447,soft=0xaac6d5;
bool blocked=false;
bool title(){return menuPage()==Title&&pc==0x3f95e;}
Device identify(SDL_GameController* pad){
 if(!pad)return Keys;
 switch(SDL_GameControllerGetType(pad)){
  case SDL_CONTROLLER_TYPE_PS3:case SDL_CONTROLLER_TYPE_PS4:
  case SDL_CONTROLLER_TYPE_PS5:return PlayStation;
  case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
  case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
  case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
  case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:return Switch;
  default:return Xbox;
 }
}
// Keep the shortcuts and the diagram on the same SDL button mapping.
int layout(){
 if(device==Switch&&!SDL_GetHintBoolean(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS,SDL_TRUE))return 4;
 return device;
}
struct Labels {const char *lb,*rb,*a,*b,*x;};
constexpr Labels devices[]={
 {"Q","E","ENTER","ESC","TAB"},
 {"LB","RB","A","B","X"},
 {"L1","R1","CROSS","CIRCLE","SQUARE"},
 {"L","R","A","B","X"},
 {"L","R","B","A","Y"}
};
const Labels& names(){return devices[layout()];}
const char* skipKey(){return guide::padPrompts?names().a:"ENTER";}
void label(int x,int y,View s,U c=ink){words(x,y,s,c,2,-2);}
void fitLabel(int x,int y,int w,View s,U c=ink){
 if(!lang::index){label(x,y,s,c);return;}
 lang::paint(lang::dynamic(s),x,y-4,w,24,[&](int i,int j){px(i,j,c);});
}
void mid(int x,int y,View s,U c=ink){label(x-int(s.size())*7,y,s,c);}
void grid(int x,int y,int w,int h){
 box(x,y,w,h,deep);
 for(int i=x+12;i<x+w;i+=20)for(int j=y+10;j<y+h;j+=20)px(i,j,0x2a455b);
 for(int i:{x,x+w-1})for(int j:{y,y+h-1}){
  box(i==x?i:i-13,j==y?j:j-1,14,2,edge);box(i==x?i:i-1,j==y?j:j-13,2,14,edge);
 }
}
// The manual plates are built offline. Decode only on device changes and
// keep a single plate in memory, even when hot-plugging a controller.
constexpr U fire=0x82e2a1,swap=0xff858c;
// Coordinates are in the control plate's own 1192 x 464 space. Keep the
// physical keycaps, controller symbols and callout paths intact.
void translatedControls(int layoutIndex){
 auto title=[](int x,int y,int end,View s,U c=ink,int size=22,bool middle=false){
  x+=44;y+=110-size/2;
  int w=end+44-x;
  box(x,y,w,size,0x0a1724);
  lang::paint(lang::get(s),x,y,w,size,[&](int i,int j){px(i,j,c);},middle);
 };
 if(!layoutIndex){
  title(454,17,738,"KEYBOARD",cyan,24,true);
  title(205,56,333,"GAME SIDE");title(386,56,488,"V-SYNC");title(541,56,710,"CHANGE HUD");title(781,56,1000,"FULLSCREEN");
  title(74,116,213,"PAUSE / BACK");title(57,168,213,"MAP ZOOM");title(74,222,213,"EXTRAS");
  title(74,277,213,"FOCUS MOVE");title(57,329,213,"FIRE");
  title(1036,118,1192,"REWIND");title(1053,175,1192,"VOLUME");title(1036,226,1192,"PAUSE");
  title(1053,273,1192,"CONFIRM");title(1053,325,1192,"MOVE");
  title(333,403,471,"WEAPON");title(524,403,708,"OPTION SELECT");title(778,403,964,"FIRE");
  title(165,444,345,"SWITCH TABS");
  title(348,444,1192,"HOLD REWIND FOR UP TO 10 SECONDS. HOLD FOCUS MOVE FOR HALF SPEED.",soft);
  return;
 }
 bool ps=layoutIndex==2,sw=layoutIndex>=3;
 auto call=[&](bool right,int y,View main,View note){
  int x=right?1009:65,end=right?1192:236;
  box(44+x,110+y-23,end-x,47,0x0a1724);
  title(x,y-11,end,main,ink,23);
  title(x,y+14,end,note,soft,19);
 };
 call(false,44,"REWIND","HOLD UP TO 10 S");call(false,104,"FOCUS MOVE","HOLD FOR HALF SPEED");
 call(false,165,"ORIGINAL PAUSE",ps?"CREATE BUTTON":sw?"X68000 PAUSE":"VIEW BUTTON");
 call(false,251,ps?"D-PAD":"LEFT STICK","STEER AND NAVIGATE");
 call(false,352,ps?"LEFT STICK":"D-PAD","STEER AND NAVIGATE");
 call(true,44,"MAP ZOOM","CYCLE 1X TO 32X");call(true,104,"OPTION SELECT","CYCLE FORMATION");
 call(true,165,"PC PAUSE",ps?"OPTIONS BUTTON":sw?"OPEN PAUSE MENU":"MENU BUTTON");
 constexpr View actions[]={"CHANGE HUD","SWITCH WEAPON","FIRE","EXTRAS"};
 constexpr View notes[]={"IN, OUT OR OUT EX","BACK IN MENUS","CONFIRM IN MENUS","ON THE TITLE SCREEN"};
 constexpr int top[]={225,286,347,411};
 for(int i=0;i<4;i++){int j=layoutIndex==3?3-i:i;call(true,top[i],actions[j],notes[j]);}
 title(6,419,284,"UNASSIGNED",soft,18);title(6,441,287,ps?"R STICK, CLICKS AND TOUCH PAD":"RIGHT STICK AND STICK CLICKS",soft,22);
}
void controls(){
 static constexpr B keyboard[]={
#embed "../art/controls/keyboard.png"
 };
 static constexpr B xbox[]={
#embed "../art/controls/xbox.png"
 };
 static constexpr B dualsense[]={
#embed "../art/controls/ps.png"
 };
 static constexpr B pro[]={
#embed "../art/controls/switch.png"
 };
 static constexpr B proPosition[]={
#embed "../art/controls/switch-position.png"
 };
 struct Art {const B* bytes;size_t size;};
 static constexpr Art art[]={{keyboard,sizeof keyboard},{xbox,sizeof xbox},{dualsense,sizeof dualsense},
                             {pro,sizeof pro},{proPosition,sizeof proPosition}};
 static_assert(std::size(art)==std::size(devices));
 int index=layout();
 constexpr int w=1192,h=464;
 static std::vector<U> diagram;
 static int loaded=-1;
 if(loaded!=index){
  png_image image{};
  image.version=PNG_IMAGE_VERSION;
  const auto& file=art[index];
  if(!png_image_begin_read_from_memory(&image,file.bytes,file.size)||image.width!=w||image.height!=h)
   stop("controls header");
  image.format=PNG_FORMAT_BGRA;
  diagram.resize(w*h);
  if(!png_image_finish_read(&image,nullptr,diagram.data(),0,nullptr))stop("controls art");
  png_image_free(&image);
  loaded=index;
 }
 for(int y=0;y<h;y++)std::copy_n(diagram.data()+y*w,w,surface+(110+y)*CW+44);
 if(lang::index)translatedControls(index);
 box(44,578,1192,66,plate);
 box(44,578,4,66,orange);
 fitLabel(66,589,1160,"PAUSE DURING PLAY TO EXPLORE VISUAL SETTINGS, ASSISTS, AUDIO AND CHEATS.",ink);
 fitLabel(66,615,1160,archivePC::generator?"OPTION GENERATOR IS ACTIVE. SEE ARCHIVE FOR ITS CONTROLS.":"ENABLE FOCUS MOVE AND OPTION SELECT IN ASSISTS. FORMATIONS REQUIRE AN OPTION.",soft);
 View key=device==Keys?"SHIFT":names().x;
 int width=std::max(44,14*int(key.size())+16);
 int keyX=lang::index?62+std::min(190,lang::units(lang::get("HOLD"))*14/6):116;
 fitLabel(48,670,keyX-60,"HOLD",soft);panelKey(keyX,665,width,key);
 fitLabel(keyX+12+width,670,1020-keyX-width,"TO PREVIEW CHANGES IN THE VISUAL TAB",soft);
}
// Original English field notes. No manual pages or scanned artwork are
// bundled. The last chapter distinguishes period hardware from PC inputs.
struct Row{View name,line1,line2;};
struct Chapter{View title;Row rows[4];};
constexpr Chapter book[]={
 {"MISSION",{
  {"THE ASP","PILOT THE ASP THROUGH SEVEN STAGES. THE FIRST","TAKES YOU TO MELUSINA, A COLONY NEAR JUPITER."},
  {"A CROWDED EARTH","HUMANITY FOUND ROOM TO GROW BEYOND EARTH.","POLLUTION FOLLOWED THE SETTLERS INTO SPACE."},
  {"NAIOUS","AN ORBITING COMPUTER WAS GIVEN CONTROL OF THE","ENVIRONMENT ON EARTH AND IN DISTANT HABITATS."},
  {"2143","THE CLEANUP CANNOT KEEP PACE. WHAT WILL THE","COMPUTER DO ABOUT THE SOURCE OF THE DAMAGE?"}}},
 {"FIRST FLIGHT",{
  {"GAME START","A NEW RUN BEGINS ON MELUSINA UNLESS YOU CHOOSE","ANOTHER STARTING STAGE IN CONFIGURATION."},
  {"CONTINUE","AFTER GAME OVER, LOOK FOR THIS LIMITED RETRY.","IT TAKES YOU BACK TO THE STAGE YOU LOST."},
  {"BEFORE YOU CHANGE SETTINGS","CONTINUE IS ABSENT ON A FRESH BOOT. CHANGING","DIFFICULTY CAN ALSO CLEAR THIS CHOICE."},
  {"PC EDITION","PAUSE IN FLIGHT TO CHANGE THE DISPLAY OR SOUND,","SEE DANGER ZONES OR TRY A DIFFERENT STAGE."}}},
 {"CONFIGURATION",{
  {"STAGE AND LIVES","CHOOSE A START ON STAGE 1, 2 OR 3. THE LIVES","SETTING GIVES YOU THREE TO FIVE SHIPS."},
  {"LEVEL","EASY, NORMAL AND HARD CHANGE THE CHALLENGE.","PICKUP LOCATIONS CAN CHANGE WITH DIFFICULTY."},
  {"SHOT","AUTO KEEPS FIRING WHILE YOU HOLD THE BUTTON.","MANUAL FIRES ON EACH NEW PRESS."},
  {"MUSIC AND SOUND","TRY THE MUSIC AND EFFECTS SEPARATELY. MUSIC 00","STOPS THE TRACK. CHOOSE EXIT TO RETURN."}}},
 {"WEAPONS",{
  {"VULCAN","THE STANDARD GUN FIRES STRAIGHT AHEAD. LINE UP","WITH YOUR TARGET BEFORE IT REACHES YOU."},
  {"WIDESHOT","A SPREAD COVERS MULTIPLE LANES AND PASSES","THROUGH OBSTACLES. USE IT AGAINST FORMATIONS."},
  {"LASER","A POWERFUL BEAM PIERCES ENEMIES AND BARRIERS.","LINE UP SEVERAL TARGETS FOR A SINGLE PASS."},
  {"HOMING","MISSILES SEEK ENEMIES. KEEP MOVING TO SAFETY","WHILE THEY CHASE TARGETS OUT OF YOUR LANE."}}},
 {"OPTIONS",{
  {"FIXER  /  FLANK","THE PAIR STAYS ABOVE AND BELOW THE ASP.","USE THEIR ANGLED FIRE TO COVER YOUR SIDES."},
  {"DEFENSER  /  SWING","THE PODS SHIFT AS YOU MOVE. CHANGE DIRECTION","TO BRING FIRE TO THE FRONT OR REAR."},
  {"REVOLVER  /  ORBIT","THE PAIR CIRCLES YOUR SHIP AND COVERS BOTH","DIRECTIONS. THE LASER ONLY FIRES FORWARD."},
  {"TRACER  /  TRAIL","THE PODS FOLLOW YOUR PATH AND SHOOT AHEAD.","WEAVE TO POSITION THEM IN DIFFERENT LANES."}}},
 {"PICKUPS",{
  {"TRANSPORT","WATCH FOR A FAST ALLIED CARRIER. INTERCEPT","THE OPTION IT DROPS TO GAIN TWO SUPPORT PODS."},
  {"WILD CARD","SWITCH TO THE WEAPON YOU WANT TO IMPROVE","BEFORE YOU COLLECT THE UPGRADE."},
  {"SHIELD AND 1-UP","A SHIELD CAN BLOCK ENEMY SHOTS. COLLECT A 1-UP","OR REACH A SCORE MILESTONE FOR AN EXTRA SHIP."},
  {"LOSING A SHIP","YOU CAN LOSE YOUR ACTIVE WEAPON AND OPTIONS.","VULCAN IS ALWAYS AVAILABLE ON YOUR RETURN."}}},
 {"CHRONOLOGY 1",{
  {"2035  /  MARS","EXPLORERS FIND TWO GIANT MACHINES IN THE","RUINS OF AN ANCIENT MARTIAN CIVILIZATION."},
  {"2052  /  PROPULSION","RESEARCH INTO THEIR ENGINES CUTS THE TIME","NEEDED TO TRAVEL BETWEEN PLANETS."},
  {"2066  /  COMPUTING","ENGINEERS COMPLETE A COMPUTER THAT BREAKS","WITH THE VON NEUMANN ARCHITECTURE."},
  {"2073  /  JUPITER","SETTLERS EXPLOIT THE HEAT AND LIGHT OF THE","GIANT PLANET. MELUSINA IS THEIR FIRST COLONY."}}},
 {"CHRONOLOGY 2",{
  {"2086  /  CONTACT","INTELLIGENT LIFE BEYOND THE SOLAR SYSTEM SPURS","THE ASTER FORTRESS AND A BASE ON PLUTO."},
  {"2105 TO 2115  /  EXPANSION","MARS II IS STOLEN. NATIONAL BORDERS FALL AND","AN ADVANCE EXPEDITION SETS OUT FOR SIRIUS."},
  {"2120  /  THE PROJECT","WORK BEGINS ON A COMPUTER TO OVERSEE EARTH.","ITS NETWORK GROWS TO LINK HUMAN SETTLEMENTS."},
  {"2137  /  FIRST RESULTS","NAIOUS COMES ONLINE. CONDITIONS ON EARTH","IMPROVE FOR A FEW SHORT YEARS."}}},
 {"X68000 EDITION",{
  {"EXACT  /  1990","THE ORIGINAL PACKAGE CAME WITH TWO FLOPPIES,","A REGISTRATION CARD AND A JAPANESE BOOKLET."},
  {"TWO DRIVES","DISK 0 WENT IN DRIVE 0 AND DISK 1 IN DRIVE 1.","THIS PC EDITION HANDLES DISK CHANGES FOR YOU."},
  {"ORIGINAL CONTROLS","THE KEYPAD STEERED THE ASP. A JOYSTICK IN PORT","ONE COULD MOVE, FIRE AND SWITCH WEAPONS."},
  {"DISPLAY","THE ORIGINAL DISPLAY SWITCHED BETWEEN 15 AND","31 KHZ. ON PC, TRY THE CRT SETTINGS IN PAUSE."}}},
 {"TEAM AT EXACT",{
  {"YAMAMOTO","YAMAMOTO WORKED ON THE MAIN PROGRAM, DESIGN","AND MUSIC FOR THE X68000 RELEASE."},
  {"TOYODA","PROGRAMMING, DESIGN AND THE 3D SEQUENCES.","LOOK FOR THE DEPTH EFFECTS IN NAIOUS TOWN."},
  {"OHIRA","SCENARIO AND GAME DESIGN. THE ASTER FEATURES","ENEMIES THAT COORDINATE THEIR ATTACKS."},
  {"SAEGUSA AND IGARASHI","SAEGUSA WORKED ON ART, MUSIC AND VISUAL CODE.","IGARASHI IS CREDITED AS MANIPULATOR."}}}
};

#include "manual_art.h"
#include "creators.h"
#include "secrets.h"
#include "start_menu.h"
void fieldGuide(){
 box(42,123,296,510,plate);
 fitLabel(64,144,266,"FIELD MANUAL",cyan);
 for(int i=0;i<int(std::size(book));i++){
  int y=181+44*i;
  if(i==page){
   box(42,y-10,296,37,rail);box(42,y-10,5,37,cyan);
  }
  char num[8];snprintf(num,sizeof num,"%02d",i+1);
  label(64,y,num,i==page?orange:sub);
  fitLabel(111,y,216,book[i].title,i==page?ink:soft);
 }
 const auto& chapter=book[page];
 words(376,133,chapter.title,ink,3,-2);
 label(985,139,"PC FIELD NOTES",sub);
 for(int i=0;i<4;i++){
  const auto& item=chapter.rows[i];
  int y=180+i*114;
  box(376,y,860,1,edge);
  manualArt::card(376,y+12,page,i);
  fitLabel(540,y+15,688,item.name,i%2?orange:cyan);
  if(lang::index){
   std::string key=std::string(item.line1)+" "+std::string(item.line2);
   auto text=lang::get(key);
   int h=22;auto rows=lang::wrap(text,688*12/h);
   while(rows.size()>3&&h>15)rows=lang::wrap(text,688*12/--h);
   int yy=y+40;
   for(auto line:rows){lang::paint(line,540,yy,688,h,[&](int x,int y){px(x,y,ink);},false,0,true);yy+=h+2;}
   continue;
  }
  label(540,y+47,item.line1,ink);
  label(540,y+72,item.line2,ink);
 }
 panelKey(45,665,device==Keys?112:100,device==Keys?"ARROWS":"D-PAD");
 label(174,670,"PAGE",ink);
 fitLabel(337,670,684,"ADAPTED FROM THE JAPANESE MANUAL",sub);
}
void cinemaPage(){
 constexpr int w=640,h=480;
 static std::vector<U> cache[2];
 auto& still=cache[movie==Ending];
 if(still.empty()){
  // Build both previews from the same disk files used in playback.
  box(46,137,w,h,0);
  if(movie==Ending){
   constexpr int palette=0x3eda; // ENDING, sunset palette at $3bebe
   manualArt::scene(366,377,"LAND_BK",palette,0,0,256,256,w,h,"ENDING");
   manualArt::scene(366,212,"KUMO_1",palette,0,0,256,80,w,150,"ENDING");
   manualArt::scene(474,294,"ASP_KAGE",palette,0,0,96,16,240,30,"ENDING");
  }else manualArt::scene(366,377,"OPSC15_3",0x2ece,0,0,256,256,w,h);
  still.resize(w*h);
  for(int j=0;j<h;j++)std::copy_n(surface+(137+j)*CW+46,w,still.data()+j*w);
 }
 for(int j=0;j<h;j++)std::copy_n(still.data()+w*j,w,surface+(137+j)*CW+46);
 outline(45,136,w+2,h+2,edge);
 box(734,158,5,16,cyan);label(751,158,"SHARP X68000",cyan);
 words(731,193,"DISK SEQUENCES",ink,3,-1);
 for(int i=0;i<2;i++){
  int y=256+116*i;
  bool selected=(movie==Ending)==bool(i);
  box(734,y,500,104,selected?rail:plate);
  box(734,y,5,104,selected?cyan:edge);
  label(758,y+23,i?"02":"01",selected?cyan:sub);
  words(815,y+19,i?"ENDING":"OPENING",selected?ink:soft,3,-1);
  label(815,y+62,i?"EPILOGUE AND CREDITS":"EXACT LOGO AND INTRO",selected?soft:sub);
 }
 box(734,506,500,1,edge);
 panelKey(734,544,96,names().a);
 words(854,545,"PLAY",cyan,3,-1);
 panelKey(46,665,112,device==Keys?"ARROWS":"D-PAD");
 label(174,670,"SELECT",ink);
 panelKey(336,665,104,names().b);
 label(458,670,"SKIP DURING PLAYBACK",sub);
}
void paint(){
 ox=oy=0;
 std::fill_n(surface,CW*CH,bg);
 box(18,16,1244,688,0x0a1724);outline(18,16,1244,688,edge);
 box(46,48,6,25,cyan);
 words(64,49,"EXTRAS",ink,3,-2);
 box(44,103,1192,1,edge);
 panelKey(209,49,48,names().lb);panelKey(952,49,48,names().rb);
 constexpr View sections[]={"CONTROLS","FIELD MANUAL","CREATORS","ARCHIVE","CINEMA"};
 constexpr int bounds[]={264,398,588,722,840,944};
 for(int i=0;i<SectionCount;i++){
  int x=bounds[i],width=bounds[i+1]-x;
  if(i==section){box(x,33,width,60,rail);box(x,91,width,3,cyan);}
  if(lang::index)lang::paint(lang::get(sections[i]),x+9,51,width-18,24,[&](int i0,int j){px(i0,j,i==section?cyan:sub);},true);
  else mid(x+width/2,55,sections[i],i==section?cyan:sub);
 }
 ox=963;oy=22;titleLogo(false);ox=oy=0;
 box(44,651,1192,1,edge);
 if(section==Creators)creators::paint();
 else if(section==Manual)fieldGuide();
 else if(section==Cinema)cinemaPage();
 else if(section==Secrets)vault::paint();
 else controls();
 int backWidth=std::max(44,14*int(strlen(names().b))+16);
 panelKey(1130-backWidth,665,backWidth,names().b);label(1144,670,"BACK");
}
void navigate(int dir,int pressed){
 if(dir){
  section=Section((section+dir+SectionCount)%SectionCount);
  creators::held=0;
  if(section==Secrets)vault::enter();
  return;
 }
 if(section==Secrets){vault::navigate(pressed);return;}
 if(section==Cinema){
  if(pressed&15)movie=movie==DiskLogo?Ending:DiskLogo;
  else if(pressed&64)playMovie=true;
  return;
 }
 if(section==Creators){creators::navigate(pressed);return;}
 if(section!=Manual)return;
 int d=pressed&5?-1:pressed&(10|64)?1:0;
 int count=int(std::size(book));
 page=(page+count+d)%count;
}
// Keep the native cursor on the adjacent stock row while a PC row
// has focus. Forward exactly one native step when crossing that row.
void handle(bool direct,int tabs,int pressed,int& taps){
 if(!title()){focused=Stock;opened=blocked=false;return;}
 if(wink&&rw(0x75b5e)!=6)setWink(true);
 // Shoulder edges are independent of cursor focus and key repeat.
 if(tabs&&!opened&&!direct&&audio.music.available()){
  audio.music.enabled=!audio.music.enabled;
  ww(0x3fda0,0);
 }
 if(blocked){
  blocked=buttons&111;
  if(!pressed){buttons=taps=0;return;}
  blocked=false;
 }
 if(opened){
  if(direct||(pressed&32)){
   opened=false;focused=Stock;blocked=true;
   paintFrame();menuInput={};buttons=taps=0;
  }else navigate(tabs,pressed);
  return;
 }
 int selection=rw(0x3fd9e),first=rw(0x75b78)?1:2;
 int vertical=pressed&3,horizontal=pressed&12;
 buttons=taps=0;
 if(direct||pressed)ww(0x3fda0,0);
 if(direct||(focused==Library&&(pressed&64))){
  opened=true;focused=Stock;section=Controls;page=0;creators::held=0;
 }else if(focused!=Stock){
  if(focused==ExtraModes&&(pressed&64)){ranked::open();return;}
  if(focused==Language&&(horizontal||(pressed&64))){
   lang::cycle(horizontal==4?-1:1);creators::scroll=0;blocked=true;return;
  }
  if(pressed&32)focused=Stock;
  else if(vertical==1||vertical==2){
   if(focused==Language&&vertical==1){focused=Library;return;}
   if(focused==Library&&vertical==2){focused=Language;return;}
   int target=focused==Language?0:focused==Library?2:(vertical==1?0:first);
   focused=Stock;
   if(selection!=target)taps=vertical;
  }
 }else if(vertical){
  if(selection==0&&vertical==1)focused=Language;
  else if(selection==2&&vertical==2)focused=Library;
  else if((selection==0&&vertical==2)||(selection==first&&vertical==1))focused=ExtraModes;
  else if(vertical!=3)taps=vertical;
 }else if(horizontal){
  if(selection==0&&horizontal!=12)chosen=Preset((int(chosen)+(horizontal==4?2:1))%3);
 }else if(pressed&64){
  if(selection==0)startPreset();
  taps=64;
 }
}
}
