#define SDL_MAIN_HANDLED
#include "core.h"
#include <SDL2/SDL.h>
enum Overlay{Game,Opening,Ending,DiskLogo};
Overlay overlay;
int logoHold=0;
bool inIntro(){return overlay==DiskLogo||overlay==Opening;}
namespace movies {bool playing();bool recording();void deckOverlay();}
namespace ranked {
 enum Mode {Rush,Credit,Board};
 enum Screen {Closed,Choose,Names,Scores,Play,Pause,Prize,Lost,Credits};
 Screen screen=Closed;
 Mode mode=Rush;
 bool running(){return screen==Play||screen==Credits;}
 bool rush(){return running()&&mode==Rush;}
 bool over=false,cleared=false;
 int after=0;
 bool transition();
 void open();
 void paintSide();
}
namespace archivePC {bool extraMusic=false,generator=false,extraLives=false;}
#include "audio.h"
#include <map>
#include <string>
#include <vector>
#include <filesystem>
using namespace std;
U reg[16],pc,sr=0x2000;
alignas(64) B m[1<<24];
int frame=0,cycle=0,buttons=0,limit=0;
using Fn=U(*)();
extern "C" Fn tableTEST[],tableEXDOSSYS[],tableSTARTSYS[],tableOPMAIN[],tableTITLE[],tableENDING[],tableEMDEX[];
Fn compiled[0x80000];
#include "lang.h"
#include "native_text.h"
map<string,vector<B>> files[2];
int disk=0;
void mount(const string& name,U addr,U hdr,Fn*tab){
 auto &f=files[disk].at(name);
 memcpy(m+addr,f.data()+hdr,f.size()-hdr);
 copy_n(tab,(f.size()-hdr)/2,compiled+addr/2);
}
#include "replay_files.h"
#include "collision.h"
#include "video.h"
#include "encounter.h"
#include "cheats.h"
void loadOverlay(Overlay which){
 audio.music.clock={};
 lang::written.clear();overlay=which;cheats::playing=false;flight::reset();
 std::fill(compiled+0x38000/2,compiled+0x64000/2,nullptr);
 memset(m+0x38000,0,0x100000-0x38000);
 reg[15]=0xfffc0;push(0xfffffc);
 disk=which==Game||which==DiskLogo?0:1;
 if(which==DiskLogo){logoHold=32;mount("TITLE",0x40000,28,tableTITLE);}
 if(which==Game){mount("TEST",0x38000,28,tableTEST);collision::install();cheats::install();}
 if(which==Opening)mount("OPMAIN",0x40000,28,tableOPMAIN);
 if(which==Ending)mount("ENDING",0x38000,28,tableENDING);
 pc=inIntro()?0x40000:0x38000;
}
#include "alerts.h"
#include "atlas.h"
void boot(Overlay which){
 disk=0;
 auto& font=files[0].at("LATIN");
 memcpy(m+0x200000,font.data(),font.size());
 mount("EXDOSSYS",0x6800,64,tableEXDOSSYS);
 mount("EMDEX",0x10000,28,tableEMDEX);
 memcpy(m+0x12000,files[0]["EMDDAT"].data(),files[0]["EMDDAT"].size());
 memcpy(m+0x24000,files[0]["PCMDAT"].data(),files[0]["PCMDAT"].size());
 for(U i=0;i<256;i++)wl(0x400+4*i,0xff1000+i*4);
 reg[15]=0xfffc0;
 // Standalone ending replays skip the game that sets up the page order.
 if(which==Ending)ww(0xe82500,0x12e4);
 audio.start();loadOverlay(which);push(pc);pc=0x68a2;
 m[0xe88001]=0x90;ww(0xe80028,0x10);
}
void init(Overlay which=Game){
 lang::load();
 FILE* fp=fopen("Naious.dat","rb");if(!fp)stop("Naious.dat");
 B d;char name[9]={};U n;
 while(fread(&d,1,1,fp)){
  if(d>1||fread(name,8,1,fp)!=1||fread(&n,4,1,fp)!=1||n>0x80000)stop("dat header");
  auto &f=files[d][name];f.resize(n);if(fread(f.data(),1,n,fp)!=n)stop("read");
 }fclose(fp);
 lang::initLatin(files[0].at("FONT"),files[0].at("LATIN"));
#ifndef NAIOUS_EXTRACT
 atlas::load();
#endif
 boot(which);
}
U history[64];U nh;
void dump(){
}
void stop(const char *msg){
 fprintf(stderr,"STOP %s pc=%06x f=%d sr=%x\n",msg,pc,frame,sr);
 for(auto x:reg)fprintf(stderr,"%x ",x);
 for(int i=0;i<64;i++)fprintf(stderr,"%s%x ",i%16?"":"\n",history[(nh+i)%64]);
 fprintf(stderr,"\n");if(limit)dump();else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Naious",msg,nullptr);exit(1);
}
extern "C" U invalid(){stop("uncompiled");}
U io(U a){
 if(a==0xe9a001)return buttons^255;
 if(a==0xe90003)return audio.chip.read_status()&3;
 if(a==0xe88001)return (cycle<15500?0x10:0)|(cycle&8?128:0);
 // EMDEX at $1027a checks the DMA address before resuming the drum part.
 if(a>=0xe840cc&&a<=0xe840cf)return audio.remain?(audio.pos/2>>((0xe840cf-a)*8))&255:0;
 if(a==0xe80481)return 0;
 return m[a];
}
void outio(U a,U x){
 if(a==0xe90003)audio.write(m[0xe90001],x);
 if(a==0xe92001&&x==1)audio.silence();
 m[a]=x;
}
U trap(U id,U next){
 U &d=reg[0],arg=reg[1],a=reg[9],b=reg[10],n=d&255;
 static int seen[16][256];
 if(m[pc]==255)id=16;
 if(id==16){d=~0u;return next;}
 if(limit&&seen[id][n]++==0)fprintf(stderr,"F%d %x TR%u:%02x d1=%x d2=%x a1=%x a2=%x\n",frame,pc,id,n,arg,reg[2],a,b);
 if(id==7){
  if(n==2||n==1){
   string name((char*)m+(a&0xffffff),8);name=name.substr(0,name.find('\0'));
   if(limit)fprintf(stderr,"F%d file %s->%x\n",frame,name.c_str(),b);
   if(!files[disk].count(name)){d=-1;return next;}
   auto& f=files[disk][name];d=f.size();
   if(n==2){if((b&0xffffff)+f.size()>sizeof m)stop("bad file position");memcpy(m+(b&0xffffff),f.data(),f.size());}
   return next;
  }
  if(n==0){d=disk;if(int16_t(arg)>=0)disk=arg&1;return next;}
  if(n==5){cycle=16000;return next;}
  if(n==8){for(int i=0;i<4;i++)if(arg>>i&1)memset(m+0xc00000+i*0x80000,0,0x80000);return next;}
  if(n==3){for(int i=0;i<4;i++)if(arg>>i&1)memset(m+0xe00000+i*0x20000,0,0x20000);return next;}
  if(n==0x27 && ((arg&3)<2) && m[0xe82401]==3)
    memset(m+0xc00000,0,0x200000);

  if(n==0x1e||n==0x1f){d=0;return next;}
  if(n==255){d=rl(0x6b10);return next;}
  if(n>=58)stop("exdos");
  push(next);reg[15]-=2;ww(reg[15],sr);return 0x6ade;
 }
 if(id==15){
  d=0;
  if(n==0x64)audio.sample(a,arg);
  if(n==0x16)d=lang::endGlyph(a,arg&65535,rl(0x200000+4*(arg&65535)));
  return next;
 }
 if(id==0){
  // OPMAIN's opening cue. Leave sound test, gameplay and ending commands intact.
  if(archivePC::extraMusic&&overlay==Opening&&pc==0x40128&&n==2&&arg==0x17)reg[1]=0x1a;
  audio.music.command(n,reg[1]&65535);
  push(next);reg[15]-=2;ww(reg[15],sr);return 0x10a3c;}
 stop("trap");
}
inline void step(){
 if(pc==0x7ca6&&lang::index)lang::stamped();
 // Disk loading used to give the vertical interrupt time to finish typing
 // the two-line credit. Keep its original timing even on instant storage.
 if(overlay==DiskLogo&&pc==0x400cc&&(rb(rl(0x40118))||logoHold-->0)){
  cycle=16000;return;
 }
 if(overlay==DiskLogo&&pc==0x41196){
  // TITLE builds a scanline of LEA (dx,A4),A4 / MOVE.B (sx,A5),(A4).
  // Apply its generated offsets to the original EXTITLE pixels.
  U op=pc;
  for(;op<0x43196&&rw(op)==0x49ec&&rw(op+4)==0x18ad;op+=8){
   reg[12]+=int16_t(rw(op+2));
   wb(reg[12],rb(reg[13]+int16_t(rw(op+6))));
  }
  if(rw(op)!=0x4e75)stop("TITLE scanline");
  pc=pop();return;
 }
 if(pc==0xd36e){
  // EX-DOS builds a row of MOVE.W (offset,A3),(A4)+ from scale factors.
  // Read its offsets as data and do the scanline copy natively.
  for(U a=pc;a<0xf800&&rw(a)==0x38eb;a+=4){
   ww(reg[12],rw(reg[11]+int16_t(rw(a+2))));reg[12]+=2;
  }
  pc=pop();return;
 }
 if(pc==0xfffffc){
  if(overlay==DiskLogo){
   // The cinematic starts on the second floppy with a fresh video mode.
   sr=0x2000;memset(m,0,sizeof m);memset(reg,0,sizeof reg);
   boot(Opening);return;
  }
  loadOverlay(overlay==Game?Ending:Game);return;
 }
 if((pc==0x7632||pc==0x765e)){push(pc+6);pc=rl(pc+2);return;}
 // Return through the A1 restore after printing the Configuration heading.
 if(overlay==Game && pc==0x3f2f8 && rl(reg[15])==0x3f72a)pc=0x3f2fa;
 pc&=0xffffff;history[nh++&63]=pc;
 if(pc>=0x100000||pc&1||!compiled[pc/2])stop("address");

 if(limit&&overlay==Game&&(pc==0x3d8b0||pc==0x3d8fe)&&((reg[3]&65535)>64||!(reg[3]&65535)))stop("bad sprite");
 auto fn=compiled[pc/2];pc=fn();

}
void irq(U addr){
 if(!addr)return;
 U ret=pc;push(0xfffffe);reg[15]-=2;ww(reg[15],sr);pc=addr;
 for(int i=0;i<200000;++i){step();if(pc==0xfffffe){pc=ret;return;}}
 stop("irq");
}
void raster(){
 bool on=(m[0xe88013]&m[0xe88007]&64)!=0;
 for(int y=0;y<256;y++){
  if(on && y==rw(0x7684))irq(rl(0x138));
  for(int j=0;j<4;j++)scrollX[y][j]=rw(0xe80018+4*j);
  tileX[y]=rw(0xeb0800);
 }
 // EX-DOS 762c wraps the comparator only after line 256. Service
 // this blanking-line interrupt too, without writing a visible row.
 if(on&&rw(0x7684)==256)irq(rl(0x138));
}
enum Page {Outside,Title,Config};
Page menuPage(){
 if(overlay!=Game || rw(0xe82500)!=0x12e4)return Outside;
 U planes=rw(0xe82600);
 return planes==0x33?Title:planes==0x20?Config:Outside;
}
// Menu input is edge-triggered. Outside menus, preserve continuous fire,
// diagonals and movement. Track held keys across fades to avoid re-entry.
struct MenuInput {
 int down=0,previous=0,pending=0,repeat=0;
 int read(int raw,int taps){
  int edges=(raw&~down)|taps;
  down=raw;
  auto page=menuPage();
  if(page==Outside){previous=pending=repeat=0;return raw;}
  int horizontal=raw&12;
  if((edges&12)||!horizontal||page!=Config)repeat=0;
  else if(++repeat>=22){edges|=horizontal;repeat=16;}
  pending|=edges;
  // Never apply a diagonal to two menu axes, or lose a simultaneous A.
  int direction=pending&15;
  if(direction&3)direction&=3;
  int action=direction?direction:(pending&32?32:pending&64);
  pending&=~(direction?15:action);
  if(action==3||action==12)action=0;
  if(action&previous){pending|=action;action=0;}
  previous=action;
  return action;
 }
} menuInput;
namespace guide {void update();extern bool enabled;}
void runMachine(int taps){
 if(!cheats::originalPaused())collision::beginFrame();
 Page initialPage=menuPage();
 buttons=menuInput.read(buttons,taps);
 bool polled=false;
 for(cycle=0;cycle<16000;cycle++){
  // The original busy loop repaints the selected text and then polls.
  // Stop at that boundary, never partway through repainting a menu row.
  if((pc==0x3f95e || pc==0x3f228) && menuPage()!=Outside){
   if(polled)break;
   polled=true;
   // The title can become active mid-frame after a blank transition.
   if(menuPage()!=initialPage)buttons=0;
   // B selects Exit and lets Configuration run its normal return path.
   if(pc==0x3f228 && (buttons&32) && !(rw(0x3f2a4)&32))ww(0x3f6b2,0);
  }
  step();
 }
 if((m[0xe88013]&m[0xe88007]&32))irq(rl(0x134));
 if((m[0xe88015]&m[0xe88009]&16) && (sr&0x700)<0x600){push(pc);reg[15]-=2;ww(reg[15],sr);pc=rl(0x110);}
 raster();
}
void tick(int taps=0,int sampleCount=Audio::block,int offset=0){
 bool waiting=cheats::originalPaused();
 runMachine(taps);
 if(cheats::nextStage>=0){
  cheats::jump(cheats::nextStage);
  cheats::nextStage=-1;
  // Run only the loader, without presenting the intermission or consuming
  // the opening bars of the new track. Fall back to normal loading if slow.
  for(int n=0;n<320&&cheats::loading;n++)runMachine(0);
 }
 audio.generate(sampleCount,offset);
 // Keep the original interrupts and music live. Do not age warnings,
 // hitboxes or the rewind timeline during the input wait.
 if(waiting&&cheats::originalPaused())return;
 ++frame;
 if(!ranked::rush()||!ranked::after)encounter::update();
 alerts::update();
 guide::update();
 if(limit&&frame%60==0)fprintf(stderr,"f%d pc%x mode%x/%x/%x vbl%x cnt%x\n",frame,pc,rw(0xe80028),rw(0xe82500),rw(0xe82600),m[0xe88013],rw(0xa66a));
}
#include "cabinet.h"
// Apply the original-game preset on every entry path, including settings
// loaded in any order. Returning to a side never silently restores assists.
void setGameSide(GameSide side){
 gameSide=side;
 if(!centered())return;
 hudMode=0;
 guide::enabled=false;
 guide::quickAdvance=false;
 flight::focusMove=flight::optionSelect=false;flight::reset();
 alerts::enabled=false;alerts::reset();
 guide::reset();
 collision::show=collision::Off;
 collision::small=false;
 collision::checks.clear();
}
namespace cheats {
int fraction=0,pending=0;
void playFrame(int taps,bool pauseKey=false){
 if(pauseKey||originalPaused()){
  // One pulse of the X68000 ESC key. Naious handles the release, polls
  // the joystick via EX-DOS 21 and resumes on fresh input or another ESC.
  fraction=pending=0;
  if(pauseKey)m[0x800]|=2;
  tick(taps);
  if(pauseKey)m[0x800]&=~2;
  return;
 }
 // Keep the output and sound clocks fixed. Share a block between two
 // simulation steps at high speed, and latch short taps at low speed.
 if(speed==4||!playing){
  fraction=pending=0;tick(taps);return;
 }
 fraction+=speed;
 int steps=fraction/4;fraction%=4;
 if(!steps){pending|=buttons|taps;audio.generate(Audio::block);return;}
 int held=buttons;
 buttons|=pending|taps;
 int first=Audio::block/steps;
 tick(taps|pending,first);pending=0;
 if(steps==2){buttons=held;tick(0,Audio::block-first,first);}
}
void restart(int index){
 fraction=pending=buttons=0;nextStage=-1;menuInput={};
 guide::reset();alerts::reset();encounter::boss={};encounter::hold=0;
 // Start a fresh driver and game overlay even for a same-stage restart.
 // Repeated requests during loading retain the last playable checkpoint.
 if(!loading)saved.capture();
 if(index<0)saved.active=false;
 loading=true;bootStage=index;
 sr=0x2000;memset(m,0,sizeof m);memset(reg,0,sizeof reg);
 boot(Game);
}
void jump(int index){restart(index);}
}
void returnToTitle(){
 // Boot the stock title path with the session's configuration and high
 // score. No stage shortcut, stale Continue, or previous ship state.
 cheats::restart(-1);
 for(int i=0;i<90&&!extras::title();++i)runMachine(0);
 cheats::loading=false;cheats::saved={};
 extras::focused=extras::Stock;extras::opened=extras::blocked=false;
 guide::changeTab(guide::Visual-guide::tab);
}
#include "rewind.h"
#include "opening.h"
#include "arena.h"
#include "ranked.h"
#include "window.h"
int main(int argc,char**argv){
 if(auto path=SDL_GetBasePath()){std::filesystem::current_path(path);SDL_free(path);}
 init(DiskLogo);
 return play(0);
}
