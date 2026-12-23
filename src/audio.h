#pragma once
#include "../vendor/ymfm/ymfm_opm.h"
#include <cmath>
#include <deque>
#include <vector>
#include "../vendor/ymfm/ymfm_fm.ipp"
#include "band.h"
void irq(U);
struct Audio:ymfm::ymfm_interface{
 struct Chip:ymfm::ym2151{
  using ym2151::ym2151;
  void effects(output_data& out,U mask){
   out.clear();
   if(mask){m_fm.output(out,0,32767,mask);out.roundtrip_fp();}
  }
 } chip;
 Band music;
 bool pcmEffect=false;
 static_assert(Band::rate==4000000/64);
 int time[2]={-1,-1};
 static constexpr int sampleRate=4000000/64, block=1127;
 int16_t pcm[block*2];
 // EMDEX polls BUSY between writes at $10a2e. The translated driver
 // runs in bursts, so replay its bus transactions on the sound clock.
 // 24 us per write includes driver overhead (X68Sound default OpmWait).
 enum Operation {Register,Stop,Play};
 struct Event {Operation op;int port=0,data=0,size=0;};
 std::deque<Event> bus;
 int waitClocks=0;
 void write(int address,int data){bus.push_back({Register,address,data});}
 void silence(){bus.push_back({Stop});}
 void sample(U a,U mode){
  U start=rl(a),length=rw(a+4);
  // PCMDAT fits in one IOCS descriptor. Snapshot it before EMDEX reuses it.
  if(start<0x24000||start>=0x34000||length>0x34000-start){silence();return;}
  // $1029e returns to the drum sequencer. Direct PCM effects return to $10b72.
  bool effect=pc!=0x1035a||rl(reg[15])!=0x1029e;
  bus.push_back({Play,int(mode&0x703)|(effect?0x10000:0),int(start),int(length)});
 }
 int pos=0,remain=0,rate=0,pan=0,level=0,index=0,fraction=0,volume=80;
 int peak=0;U triggers=0;
 void ymfm_set_timer(uint32_t n,int32_t clocks) override{time[n]=clocks;}
 Audio():chip(*this){}
 std::vector<uint8_t> initialFM;
 void start(){
  // A stage jump replaces EMDEX. Discard its pending FM transactions,
  // sample decoder, filter tails and audition history as a unit.
  music.clock={};pcmEffect=false;
  bus.clear();waitClocks=0;time[0]=time[1]=-1;
  pos=remain=rate=pan=level=index=fraction=0;
  z1=z2=z3=adDC=0;live={};preview={};
  writePos=available=cursor=0;listening=false;
  // YM reset alone leaves the free-running counters at the old phase.
  bool first=initialFM.empty();
  if(first)chip.reset();
  ymfm::ymfm_saved_state state(initialFM,first);
  chip.save_restore(state);
  wl(0x113dc,0x12000);wl(0x113e0,0x24000);
  m[0xe88015]|=8;
 }
 void serveBus(){
  if(waitClocks>0)return;
  if(bus.empty()){waitClocks=0;return;}
  while(!bus.empty()){
   auto e=bus.front();bus.pop_front();
   if(e.op==Stop){pcmEffect=false;remain=level=pan=0;continue;}
   if(e.op==Play){
    pcmEffect=(e.port&0x10000)!=0;
    int mode=e.port&0x703;
    pos=e.data*2;remain=e.size*2;
    rate=std::min(4,mode>>8);pan=mode&3;level=fraction=index=0;
    ++triggers;continue;
   }
   chip.write_address(e.port);chip.write_data(e.data);
   waitClocks+=96;break;
  }
 }
 void adpcm(){
  if(!remain){level=0;return;}
  int code=(m[pos/2]>>((pos&1)*4))&15;++pos;--remain;
  static const int step[]={16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552};
  static const int adjust[]={-1,-1,-1,-1,2,4,6,8};
  int v=step[index],delta=v/8+((code&1)?v/4:0)+((code&2)?v/2:0)+((code&4)?v:0);
  level=std::clamp(level+(code&8?-delta:delta),-2048,2047);
  index=std::clamp(index+adjust[code&7],0,48);
 }
 // Approximate the line output in Outside X68000, fig. 9. Apply the
 // reconstruction filter before the pan switches. Preserve the filter
 // history between samples, drum hits, and video frames.
 struct Line {
  double dc=0,low=0;
  double process(double fm,double ad){
   // 3.9 kOhm / 4.7 uF input coupling, 12 kOhm || 820 pF feedback.
   dc+=(fm-dc)*(1-std::exp(-1.0/(sampleRate*3900*4.7e-6)));
   low+=(fm-dc+ad-low)*(1-std::exp(-1.0/(sampleRate*12000*820e-12)));
   return low;
  }
 };
 enum Profile {LineOut,Internal,Monitor,Headphones,Direct,ProfileCount};
 static constexpr const char* names[]={"LINE OUT","INTERNAL","CRT MONITOR","HEADPHONES","DIRECT"};
 int profile=LineOut,fmVolume=100,adpcmVolume=100;
 struct Source {
  int16_t fm[2],raw;
  B pan;
  double ad;
  int16_t fx[2]{};
  Band::Clock cue{};
 };
 struct Stereo {double channel[2];};
 // Speaker responses are listening models, not measured cabinet impulses.
 struct Filter {
  double dc=0,dc2=0,low=0,low2=0;
  static double follow(double& state,double input,double hz){
   state+=(input-state)*(1-std::exp(-6.283185307179586*hz/sampleRate));
   return state;
  }
  double process(double x,int profile){
   if(profile==Internal){
    x-=follow(dc,x,300);x-=follow(dc2,x,300);
    return follow(low2,follow(low,x,5200),5200);
   }
   if(profile==Monitor){
    x-=follow(dc,x,145);
    return follow(low2,follow(low,x,10500),10500);
   }
   // Front jack with an approximate 32-ohm load and 100 uF coupling.
   x-=follow(dc,x,49.74);
   return follow(low,x,18500);
  }
 };
 struct Mixer {
  Line line[2];
  Filter speaker[2];
  int last=-1,fade=0;
  Stereo previous{},origin{};
  Stereo render(const Source& src,const Audio& settings){
   int mode=settings.profile;
   if(last!=mode){
    speaker[0]=speaker[1]={};
    if(last!=-1){origin=previous;fade=256;}
    last=mode;
   }
   Stereo out;
   for(int i=0;i<2;++i){
    double fm=src.fm[i]*(settings.fmVolume*.01);
    double gain=(src.pan&(1<<i))?settings.adpcmVolume*.01:0;
    double analogue=line[i].process(fm,src.ad*gain);
    out.channel[i]=mode==Direct?fm+src.raw*gain:analogue;
   }
   double mid=(out.channel[0]+out.channel[1])*.5;
   for(int i=0;i<2;i++){
    auto& x=out.channel[i];
    if(mode==Internal)x=mid;
    if(mode==Monitor)x=.76*x+.24*mid;
    if(mode!=LineOut&&mode!=Direct)x=speaker[i].process(x,mode);
    if(fade)x+=(origin.channel[i]-x)*(fade/256.0);
   }
   if(fade)--fade;
   return previous=out;
  }
 } live,preview;
 // Save the two sources before mixing. Audition uses its own filters and
 // never ticks the sequencer, the game, the DAC or either chip timer.
 std::vector<Source> recent;
 int writePos=0,available=0,cursor=0;
 bool listening=false;
 void enablePreview(){recent.resize(6*sampleRate);}
 void listen(bool on){
  listening=on&&available>0;
  if(listening){cursor=0;preview={};}
 }
 void output(int j,Stereo mix,double gain,bool audition){
  for(int i=0;i<2;i++){
   int v=int(std::lround(mix.channel[i]*gain/200.0));
   pcm[2*j+i]=std::clamp(v,-32768,32767);
   if(!audition)peak=std::max(peak,std::abs(v));
  }
 }
 Stereo render(Mixer& mixer,const Source& src){
  auto out=mixer.render(src,*this);
  if(music.enabled&&!music.mix(src.cue,src.fx,out.channel)){
   // The optional opening, ambient cues and missing files use the
   // original voices, with the same music/effects sliders as the MP3s.
   for(int i=0;i<2;++i){
    double full=src.fm[i]+((src.pan&(1<<i))?src.raw:0);
    out.channel[i]=((full-src.fx[i])*music.volume+src.fx[i]*music.fxVolume)*.01;
   }
  }
  return out;
 }
 void audition(){
  if(!listening)return;
  for(int j=0;j<block;j++){
   int pos=(writePos-available+cursor+int(recent.size()))%int(recent.size());
   // A short fade on both ends avoids clicks at the loop boundary.
   double gain=std::min({cursor,available-1-cursor,512})/512.0;
   output(j,render(preview,recent[pos]),volume*gain,true);
   if(++cursor==available){cursor=0;preview={};}
  }
 }
 double z1=0,z2=0,z3=0,adDC=0;
 double reconstruct(){
  // MSM6258 12-bit predictor, 10-bit DAC. Bilinear transform at 62.5 kHz
  // of the three 68 kOhm sections (560, 180 and 1200 pF).
  double input=(level&~3)*16;
  double b=input*0.007667998;
  double y=b+z1;
  z1=3*b+1.96516398*y+z2;
  z2=3*b-1.30912700*y+z3;
  z3=b+0.28261904*y;
  adDC+=(y-adDC)*(1-std::exp(-1.0/(sampleRate*3700*0.47e-6)));
  return y-adDC;
 }
 void generate(int count,int offset=0){
  static constexpr int period[]={16,12,8,6,4};
  // EMDEX command 4 marks the FM voices it takes over for sound
  // effects. Read just these channels without clocking the YM twice.
  U mask=0;
  if(music.enabled||!recent.empty())
   for(int c=0;c<8;c++)if(m[0x10d50+c*0xba+0x15])mask|=1u<<c;
  for(int j=0;j<count;j++){
   for(int i=0;i<2;++i)if(time[i]>=0 && (time[i]-=64)<=0){time[i]=-1;m_engine->engine_timer_expired(i);}
   // The handler acknowledges both timers with its first write. Do not
   // enter it again while its register sequence is still on the bus.
   if(bus.empty()&&(chip.read_status()&3)&&(m[0xe88015]&8)&&(sr&0x700)<0x600)irq(0x10048);
   serveBus();
   ymfm::ym2151::output_data data;chip.generate(&data);
   if(waitClocks>0)waitClocks-=64;
   if(++fraction>=period[rate]){fraction=0;adpcm();}
   Source src{{int16_t(data.data[0]),int16_t(data.data[1])},int16_t((level&~3)*16),B(pan),reconstruct()};
   src.cue=music.clock;
   if(mask||pcmEffect){
    ymfm::ym2151::output_data effects;
    chip.effects(effects,mask);
    for(int i=0;i<2;++i){
     int ad=pcmEffect&&(pan&(1<<i))?src.raw:0;
     src.fx[i]=int16_t(std::clamp(effects.data[i]+ad,-32768,32767));
    }
   }
   if(!recent.empty()){
    recent[writePos]=src;
    if(++writePos==int(recent.size()))writePos=0;
    if(available<int(recent.size()))++available;
   }
   output(j+offset,render(live,src),volume,false);
   music.clock.tick();
  }
 }
} audio;
