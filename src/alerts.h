#pragma once
namespace atlas {int difficulty(bool);}
namespace alerts {
bool enabled=false;
enum Edge {Left,Right,Top,Bottom,Inside};
enum Kind {Entry,Launch,Press,Wall,Fall};
struct Event{
 int d,mask,x,y,delay;
 Edge edge;
 U next;
 int when=0,issued=-1;
 Kind kind=Entry;
};
struct Mark{int x,y;Edge edge;float seconds;Kind kind=Entry;float alpha=1;};
std::vector<Event> waves[7];
std::vector<Mark> marks;
// Scroll distance -> active ticks, measured on the original stage scripts.
// Stops are excluded. The current distance, not time since stage start,
// anchors every estimate, including after a death or a midboss.
struct Knot{int d,t;};
const std::vector<Knot> clocks[7]={
  {
   {0,0},{3880,970},{3933,985},{4007,1011},{4056,1034},{4079,1049},
   {4096,1066},{6078,4038},{6096,4068},{6112,4099},{6132,4145},{6145,4180},
   {6304,4339},{6315,4367},{6334,4404},{6356,4437},{6377,4464},{6396,4485},
   {8252,6341},{8280,6372},{8304,6403},{8323,6432},{8340,6465},{8365,6530},
   {8385,6576},{8401,6607},{8413,6627},{11425,11144},{11680,11399},
  },
  {
   {48,0},{2817,4153},{3584,4920},{5377,7609},{6144,8376},{6913,9529},
   {7680,10296},{8193,11065},{8960,11834},{10753,14523},{11520,15290},{13312,17977},
  },
  {
   {0,0},{6144,9215},
  },
  {
   {0,0},{8960,13440},
  },
  {
   {0,0},{954,954},{980,984},{995,1008},{1004,1028},{1025,1090},
   {5054,7133},{5072,7163},{5088,7194},{5108,7240},{5131,7300},{5150,7337},
   {5169,7366},{5193,7397},{5212,7418},{7196,9402},{7224,9433},{7248,9464},
   {7267,9493},{7277,9512},{7284,9526},{7309,9591},{7329,9637},{7345,9668},
   {7357,9688},{8064,10748},{8072,10764},{8089,10781},{8098,10787},{8146,10813},
   {8235,10845},{8288,10860},{10016,11292},{10069,11307},{10158,11339},{10192,11356},
   {10215,11371},{10232,11388},{10241,11406},{10280,11464},
  },
  {
   {0,0},{257,385},{284,401},{318,430},{2817,4179},{2839,4196},
   {2871,4212},{2960,4242},{3031,4260},{3180,4290},{3300,4310},{12581,5702},
   {12772,5736},{12901,5766},{12992,5796},{13032,5816},{13052,5832},{15294,9195},
   {15312,9225},{15328,9256},{15348,9302},{15371,9362},{15390,9399},{15409,9428},
   {15433,9459},{15452,9480},{17052,11080},{17080,11111},{17104,11142},{17123,11171},
   {17133,11190},{17140,11204},{17165,11269},{17185,11315},{17201,11346},{17213,11366},
   {18176,12809},
  },
  {
   {0,0},{273,273},{296,288},{330,305},{419,337},{567,375},
   {776,416},{2713,740},{2954,788},{3162,837},{3321,882},{5920,1749},
   {6034,1794},{6099,1828},{6141,1858},{7689,3406},{7712,3421},{7746,3438},
   {7784,3453},{7856,3476},{7956,3502},{8192,3549},{13832,4489},{14000,4521},
   {14068,4536},{14189,4568},{14263,4594},{14312,4617},{14335,4632},{14592,4889},
  },
};
int timeAt(int stage,int d){
 const auto& a=clocks[stage];
 auto it=std::lower_bound(a.begin(),a.end(),d,[](Knot p,int x){return p.d<x;});
 if(it==a.begin())return it->t;
 if(it==a.end())return a.back().t;
 auto p=it[-1];
 return p.t+((d-p.d)*(it->t-p.t)+(it->d-p.d)/2)/(it->d-p.d);
}
// The tunnel followers interpolate their Y via the game's table at 59f72.
// Their SCL Y is always zero. Project the rail at the first visible X.
int tunnelY(int d){
 U a=0x59f72;
 while(a<0x59fd2&&int(rl(a+8))<=d)a+=8;
 int y=rw(a+4),x=rl(a),span=int(rl(a+8))-x;
 return span>0?y+(int(rw(a+12))-y)*(d-x)/span:y;
}
// Only stage objects are eligible. Bullets and enemy firing scripts are excluded.
// Some SCL entries are controllers, others are deliberately inert until the
// background reaches its launch position. Keep the two clocks separate.
void add(int s,int type,int d,int mask,int x,int y,int z,U next){
 int delay=0;
 Edge edge=x<0?Left:x>=256?Right:y<0?Top:Bottom;
 auto emit=[&](Edge side,int px,int py,int dt,Kind kind=Entry){
  waves[s].push_back({d,mask,px,py,dt,side,next,timeAt(s,d),-1,kind});
 };
 switch(s){
  case 0:
   if(type==7)edge=Inside;
   else if(type==0){delay=5;y+=z==4?6:z==3?-12:z==2?11:0;}
   else if(type==1)delay=5;
   else if(type==4)delay=24;
   else if(type==5&&y==-7){x+=14;delay=14;}
   else if(type==5)delay=13;
   else if(type==11)delay=27;
   else if(type==12)delay=4;
   else if(type==14)delay=24;
   else if(type==10)delay=5;
   else if(type==16&&z==1){edge=Top;x=201;delay=48;}
   else if(type==16)delay=9;
   else return;
   break;
  case 1:
   if(type==0){
    // The split asteroids are two separate sprites, not one at the midpoint.
    if((z&255)==6){emit(Right,255,y-99,8);emit(Right,255,y+99,8);return;}
    delay=x==271?12:x==267?9:7;
   }
   else if(type==1)delay=9;
   else if(type==2)delay=5;
   else if(type==4){
    // The missile child at 4697a scrolls behind the scenery. At 46aea
    // it breaks away at X=208, then arms ten ticks into its acceleration.
    // Measured ticks to separation for each rear scroll sequence.
    int launch=z==31?213:z==53?260:z==72?304:d==11649?201:202;
    emit(Inside,208,y,launch,Launch);return;
   }
   else if(type==5&&y==-23){delay=24;x-=18;}
   else if(type==5)delay=15;
   else if(type==8&&y< -7){edge=Top;delay=y==-40?48:y==-112?94:140;x=263-2*delay/3;}
   else if((type==8||type==12||type==6)&&x<256&&(y==-7||y==263))delay=9;
   else if(type==11){
    // Four corners move in from opposite edges before firing.
    for(int lane:{y,255-y})for(Edge side:{Left,Right})emit(side,0,lane,8);
    return;
   }
   else if(type==13||type==14){
    // Single pistons store trigger X in the high byte. A paired controller
    // creates both ends using its whole operand (4893a / 489ee).
    int trigger=type==13?((z>>8)&255):z;
    d+=x-trigger;
    next=0;
    if(type==14||!y)emit(Top,trigger,0,0,Press);
    if(type==14||y)emit(Bottom,trigger,255,0,Press);
    return;
   }
   else if(type==18&&y==271){delay=17;x+=x<128?16:-16;}
   else if(type==18){delay=24;y+=y<128?23:-23;}
   else return;
   break;
  case 2:
   if(type==0)delay=7;
   else if(type==1)delay=x<0?5:6;
   else if(type==2){
    // Eight phases of the same orbit. SCL gives the centre, not the
    // crossing. These offsets are measured at the visible boundary.
    constexpr int dt[]={129,116,99,82,68,57,47,40},dy[]={-24,-11,36,46,10,-23,-29,-5};
    int phase=(z>>5)&7;delay=dt[phase];y+=dy[phase];
   }
   else if(type==3){
    edge=y<128?Top:Bottom;
    for(auto it=waves[s].rbegin();it!=waves[s].rend()&&it->d==d;++it)
     if(it->edge==edge&&it->mask==mask)return;
    x+=d==4184||d==4232?12:8;
   }
   else if(type==4)delay=28;
   else if(type==6){
    if(y<54){edge=Top;delay=80-y/4;x=267-delay*9/10;}
    else{delay=13;y-=54;}
   }
   else if(type==7)delay=3;
   else if(type==5)delay=9;
   else if(type==8)delay=17;
   else return;
   break;
  case 3:
   if(type==0&&z==3){edge=Bottom;x-=20;delay=10;}
   else if(type==0&&y<0){delay=3;x-=6;}
   else if(type==0){delay=4;y+=z==4?12:z>=5?4:0;}
   else if(type==2)delay=16;
   else if(type==3){
    for(int i=56;i<=200;i+=48)emit(Inside,203,i,68);
    return;
   }
   else if(type==7)delay=14;
   else if((type>=14&&type<=17)||type==19){
    // Falling rocks and breakaway cave ceiling (4dd46 / 4e1be).
    int trigger=(z>>8)&255;
    d+=x-trigger;
    next=0;
    emit(Top,trigger,y,0,Fall);return;
   }
   else if(type==20)delay=8;
   else if(type==6||type==9||type==11)delay=type==6?7:type==9?16:12;
   else return;
   break;
  case 4:
   if(type==14){edge=Bottom;if(y==263)delay=4;}
   else if(type==0)delay=y==263?9:13;
   else if(type==1)delay=d<1024?9:20;
   else if(type==2)delay=6;
   else if(type==4)delay=5;
   else if(type==10&&y==271){delay=d>=7200?25:17;x-=d>=7200?18:12;}
   else if(type==10)delay=24;
   else if(type==3)delay=x>270?6:3;
   else if(type==7&&z==256){delay=22;y=70;}
   else if(type==7)delay=4;
   else if(type==11)delay=y==263?9:13;
   else if(type==12&&y<0)delay=y< -7?7:3;
   else if(type==12&&x>=256)delay=12;
   else if(type==5)delay=x<0?5:6;
   else if(type==6)delay=5;
   else return;
   break;
  case 5:
   if(type==0)delay=8;
   else if(type==1){delay=x<0?6:11;if(x<0)y+=z==2?9:-9;}
   else if(type==2){delay=6;y+=z==1?-8:8;}
   else if(type==4){edge=Inside;delay=64;} // Town spawners become solid at 55b3e
   else if(type==5)delay=13;
   else if(type==6)delay=16;
   else if(type==7){delay=2;y+=z==1||z==3?2:-2;}
   else if(type==3){delay=3;if(z==2)y-=3;}
   else if(type==10)delay=24;
   else if(type==11)delay=6;
   else if(type==12)delay=12;
   else if(type==13)delay=y<0?9:12;
   else return;
   break;
  case 6:
   if(type==1)delay=9;
   else if(type==2){delay=x<0?32:25;y=-1;}
   else if(type==0)delay=1;
   else return;
 }
 emit(edge,x,y,delay);
}
int stage=-1;
U previous=0;
void reset(){stage=-1;previous=0;marks.clear();}
bool blocked(int s,int d,int target){
 constexpr int stops[][6]={{8352},{8576},{},{2497},{3327,5120,7296,8064,10240},{13056},{}};
 for(int stop:stops[s])if(stop&&d<=stop&&target>stop)return true;
 return false;
}
// The Aster also moves two collision maps independently of the object
// list. These are scroll intervals and world-space centres of the solid
// columns, measured on the two collision layers. Keep the markers attached
// to the same columns during their travel, including the second squeeze.
void asterWalls(int d,int now,float fps){
 struct Sweep{int start,end,centre,count;Edge side;};
 constexpr Sweep sweeps[]={
  {3888,3968,4112,1,Bottom},{4144,4224,4368,1,Top},
  {4464,4544,4624,3,Bottom},{4848,4980,5008,4,Top},
  {9040,9136,9200,2,Top},{9360,9456,9520,2,Bottom},
  {9680,9728,9840,5,Top},{9680,9728,9840,5,Bottom},
  {9920,10012,9968,3,Top},{9920,10012,9968,3,Bottom},
  {10128,10208,10352,1,Top},{10128,10208,10352,1,Bottom},
  {10320,10396,10416,3,Top},{10320,10396,10416,3,Bottom},
  {10432,10496,10544,2,Top},{10432,10496,10544,2,Bottom}
 };
 for(auto q:sweeps){
  if(d>q.end||blocked(1,d,q.start))continue;
  float t=(timeAt(1,q.start)-now)/fps;
  if(t>2)continue;
  // A row of closing columns can extend past the right edge. Announce
  // the leading one first, reveal the others as they reach the screen.
  for(int j=0;j<q.count;j++){
   int x=q.centre+64*j-d;
   if(x<0)continue;
   if(j&&x>248)break;
   float fade=float(q.end-d)/(q.end-q.start);
   marks.push_back({std::min(245,x),q.side==Top?0:255,q.side,std::max(.06f,t),Wall,std::min(1.f,fade*2)});
  }
 }
}
void update(){
 marks.clear();
 if(!enabled||!cheats::playing||!gameplay()){stage=-1;return;}
 int s=rw(0x381c2),d=rl(0x6ad96),pan=collision::panY();
 int now=timeAt(s,d),bit=1<<atlas::difficulty(true);
 U cursor=rl(0x3b448);
 auto& events=waves[s];
 if(stage!=s||cursor<previous){
  stage=s;previous=cursor;
  for(auto& q:events)q.issued=-1;
 }
 float fps=float(Audio::sampleRate)/Audio::block*cheats::speed/4;
 if(s==1)asterWalls(d,now,fps);
 int formation=-1;
 for(auto& q:events){
  if(!(q.mask&bit))continue;
  if(previous<q.next&&q.next<=cursor)q.issued=frame;
  int ticks=q.when-now;
  if(q.next&&q.next<=cursor){
   // A delayed launch can already be queued when the assist is enabled.
   if(q.issued<0){
    if(ticks>0||ticks+q.delay<0||blocked(s,q.d,d))continue;
    q.issued=frame+ticks;
   }
   ticks=q.issued-frame;
  }else if(blocked(s,d,q.d))continue;
  int x=q.x,y=q.y,delay=q.delay;
  if(s==4&&q.edge==Bottom&&y==504)delay=std::max(0,(y-pan-255)/3);
  float seconds=(ticks+delay)/fps;
  if(seconds>2.f||seconds<-.14f)continue;
  if(q.edge==Inside&&s==0){
   if(formation>=0&&formation!=q.d)continue;
   formation=q.d;
  }else if(q.edge==Inside){
   y-=pan;
   // The missile travels at 4/9 pixel per tick on the rear plane.
   // Keep the marker just ahead of its nose until acceleration.
   if(q.kind==Launch)x=std::min(246,x-18+std::max(0,ticks+delay)*4/9);
   if(y<0||y>=256)continue;
  }else if(q.edge==Left||q.edge==Right){
   x=q.edge==Left?0:255;
   if(s==6&&y==-1)y=tunnelY(q.d+delay*3+x);
   else y-=pan;
   if(y<0||y>=256)continue;
  }else{
   if(q.kind==Press||q.kind==Fall)x=std::min(245,x+std::max(0,q.d-d));
   x-=collision::panX();
   if(q.kind!=Fall)y=q.edge==Top?0:255;
   if(x<0||x>=256)continue;
  }
  marks.push_back({x,y,q.edge,seconds,q.kind});
 }
 previous=cursor;
 std::stable_sort(marks.begin(),marks.end(),[](auto a,auto b){return a.seconds<b.seconds;});
 // Keep a single indicator for a train of enemies in the same lane.
 int count=0;
 for(auto m:marks){
  bool near=false;
  for(int j=0;j<count;j++){
   auto& b=marks[j];
   if(m.edge==b.edge&&abs(m.x-b.x)<14&&abs(m.y-b.y)<12){near=true;break;}
  }
  if(!near)marks[count++]=m;
 }
 marks.resize(count);
}
}
