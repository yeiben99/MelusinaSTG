#pragma once
#define DR_MP3_IMPLEMENTATION
#include "../vendor/dr_mp3.h"
#undef DR_MP3_IMPLEMENTATION
#include <memory>

// Follow EMDEX on the mixer's sample clock. Only Clock is part of rewind
// and movie snapshots. The player can change the mix at any position.
struct Band {
 static constexpr int rate=62500,sourceRate=48000;
 bool enabled=false;
 int volume=100,fxVolume=100;
 struct Clock {
  uint64_t elapsed=0;
  int track=0,fade=-1;
  bool paused=false;
  bool rushIntro=false;
  void tick(){
   if(track&&!paused){++elapsed;if(fade>0)--fade;}
  }
 } clock;
 static int selector(unsigned id){
  // Sound test order. Aliases share a recording. The alternate opening
  // (26) and the atmospheric cues in the ending remain native.
  constexpr int tracks[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,14,
                          15,16,17,15,16,15,17,18,22,18,0,0,20,21};
  return id<sizeof(tracks)/sizeof(*tracks)?tracks[id]:0;
 }
 void command(int op,unsigned id){
  // Some Boss Rush snapshots precede the stage fade and boss cue.
  // We have already started that boss at READY. Consume the delayed
  // handoff without fading out and restarting the same arrangement.
  if(clock.rushIntro){
   if(op==255)return;
   if(op==2||op==6){
    clock.rushIntro=false;
    if(op==2&&selector(id)==clock.track)return;
   }
  }
  switch(op){
   case 0:clock.paused=true;break;
   case 1:clock.paused=false;break;
   case 2:case 6:clock={0,selector(id),-1,op==6};break;
   case 255:if(clock.fade<0)clock.fade=rate;break;
  }
 }
 struct Song {int frames=0;double gain=0;};
 Song album[23]{};
 bool checked=false,installed=false;
 bool available(){
  if(!checked){
   checked=true;
   if(auto file=fopen("Music/Big Band/album.txt","r")){
    int id,length;double gain;
    while(fscanf(file,"%d%d%lf",&id,&length,&gain)==3){
     if(id>0&&id<23&&id!=19&&length>0&&length<=sourceRate*300&&gain>0&&gain<=4){
      album[id]={length,gain};installed=true;
     }
    }
    fclose(file);
   }
  }
  return installed;
 }
 // Keep decoded blocks for just one song. Loops and rewind therefore do
 // not seek by approximate MP3 timestamps or reopen the file each lap.
 drmp3 decoder{};
 std::unique_ptr<int16_t[]> pcm;
 int current=0,decoded=0;
 bool opened=false;
 void close(){
  if(opened)drmp3_uninit(&decoder);
  opened=false;pcm.reset();decoded=0;
 }
 ~Band(){close();}
 bool prepare(int id){
  if(current!=id){
   close();current=id;
   if(!available()||!album[id].frames)return false;
   char path[64];snprintf(path,sizeof path,"Music/Big Band/%02d.mp3",id);
   opened=drmp3_init_file(&decoder,path,nullptr);
   if(opened&&decoder.channels==2&&decoder.sampleRate==sourceRate)
    pcm.reset(new(std::nothrow) int16_t[2*album[id].frames]);
   if(!pcm)close();
  }
  return pcm!=nullptr;
 }
 bool decode(int until){
  const int length=album[current].frames;
  while(decoded<=until){
   int want=std::min(4096,length-decoded);
   int n=int(drmp3_read_pcm_frames_s16(&decoder,want,pcm.get()+2*decoded));
   decoded+=n;
   if(n!=want){
    if(decoded==0||length-decoded>1152){close();return false;}
    std::fill(pcm.get()+decoded*2,pcm.get()+length*2,0);
    decoded=length;
   }
  }
  return true;
 }
 // 48 kHz -> 62.5 kHz is exactly 96/125. A windowed sinc for
 // each fractional position keeps the MP3 treble intact before SDL.
 static constexpr int taps=32,phases=125;
 struct Filter {
  double weights[phases][taps];
  Filter(){
   constexpr double pi=3.14159265358979323846;
   for(int p=0;p<phases;p++){
    double sum=0;
    for(int i=0;i<taps;i++){
     double x=i-(taps/2-1)-double(p)/phases;
     double w=2*pi*x/taps;
     double sinc=x==0?1:std::sin(pi*x)/(pi*x);
     weights[p][i]=sinc*(.42+.5*std::cos(w)+.08*std::cos(2*w));
     sum+=weights[p][i];
    }
    for(double& weight:weights[p])weight/=sum;
   }
  }
 };
 bool mix(const Clock& at,const int16_t* fx,double* out){
  if(!enabled||!at.track||!prepare(at.track))return false;
  const auto& song=album[at.track];
  uint64_t t=at.elapsed*sourceRate;
  uint64_t frame=t/rate;
  // Stages, bosses and briefings repeat. Movies and jingles play once.
  if(at.track<=17)frame%=song.frames;
  for(int i=0;i<2;++i)out[i]=fx[i]*fxVolume*.01;
  if(at.paused||!at.fade||!volume||frame>=unsigned(song.frames))return true;
  int a=int(frame),first=a-(taps/2-1);
  if(!decode(std::min(first+taps,song.frames)-1))return false;
  static const Filter filter;
  const auto* kernel=filter.weights[(t%rate)*phases/rate];
  double left=0,right=0;
  for(int j=std::max(0,-first);j<std::min(taps,song.frames-first);++j){
   left+=pcm[2*(first+j)]*kernel[j];
   right+=pcm[2*(first+j)+1]*kernel[j];
  }
  double edge=std::min({a,song.frames-1-a,240})/240.;
  double gain=song.gain*volume*.02*edge*(at.fade<0?1.:double(at.fade)/rate);
  out[0]+=gain*left;out[1]+=gain*right;
  return true;
 }
};
