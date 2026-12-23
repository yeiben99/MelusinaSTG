#pragma once
#include <cmath>
#include <string_view>
namespace guide {
bool padPrompts=true;
struct PauseOption{
 const char* name;
 bool* toggle;
 bool active()const{return toggle?*toggle:collision::show!=collision::Off;}
 std::string_view label()const{
  if(!toggle&&collision::show==collision::Filled)return "FILLED";
  return active()?"ON":"OFF";
 }
 void change(int pressed)const{
  if(!toggle){
   if(pressed&(4|8|64))collision::show=collision::View((collision::show+(pressed&4?2:1))%3);
  }else if(pressed&4)*toggle=false;
  else if(pressed&8)*toggle=true;
  else if(pressed&64)*toggle=!*toggle;
 }
};
constexpr PauseOption options[]={
 {"PICKUP GUIDE",&enabled},
 {"HITBOX VIEW",nullptr},
 {"ENTRY WARNINGS",&alerts::enabled},
 {"SMALL HITBOX",&collision::small},
 {"FOCUS MOVE",&flight::focusMove},
 {"OPTION SELECT",&flight::optionSelect},
 {"QUICK ADVANCE",&quickAdvance}
};
constexpr int optionCount=std::size(options);
}
// The side panel is a separate surface. No game coordinates or video
// registers are changed when the player swaps sides.
namespace crt {extern int curve;}
namespace extras {bool title();void presetPanel();bool rewindEnabled();const char* skipKey();}
namespace cabinet {
constexpr int CW=1280,CH=720,GW=928,GH=696,PW=316;
constexpr U bg=0x090f19,edge=0x345268,ink=0xe6f4f6,sub=0x8eabbd,
            cyan=0x55e6e5,orange=0xffac47,deep=0x07121c;
U surface[CH*CW];
int ox=0,oy=0,rewound=0;
inline GameSide layoutSide(){return movies::playing()?GameSide::Off:extras::title()?GameSide::Left:gameSide;}
inline int gameX(){return layoutSide()==GameSide::Off?(CW-GW)/2:layoutSide()==GameSide::Right?340:12;}
inline void px(int x,int y,U col){
 x+=ox;y+=oy;if(U(x)<CW&&U(y)<CH)surface[y*CW+x]=col;
}
void box(int x,int y,int w,int h,U c){
 x+=ox;y+=oy;
 if(x<0||y<0||x+w>CW||y+h>CH||w<1||h<1)return;
 for(int k=0;k<h;k++)std::fill_n(surface+(y+k)*CW+x,w,c);
}
void outline(int x,int y,int w,int h,U c){
 box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
}
void line(int x,int y,int u,int v,U c){
 int dx=abs(u-x),sx=x<u?1:-1,dy=-abs(v-y),sy=y<v?1:-1,e=dx+dy;
 for(;;){px(x,y,c);if(x==u&&y==v)return;int n=2*e;if(n>=dy){e+=dy;x+=sx;}if(n<=dx){e+=dx;y+=sy;}}
}
void words(int x,int y,std::string_view s,U color,int scale=2,int space=0,bool literal=false){
 if(lang::index&&!literal&&s.size()>1&&s.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=s.npos){
  lang::label(s,x,y,scale,8*scale+space,[&](int i,int j){px(i,j,color);});
  return;
 }
 auto& f=files[0].at("FONT");
 for(unsigned char c:s){
  auto p=&f[32+c*32];
  for(int j=0;j<8;++j){
   B row=p[j]|p[j+8]|p[j+16]|p[j+24];
   for(int i=0;i<8;i++)if(row&(128>>i))box(x+i*scale,y+j*scale,scale,scale,color);
  }
  x+=scale*8+space;
 }
}
// The pause overlay and cabinet draw to different buffers. Keep their
// key outlines, baseline and glyph spacing identical.
template<class Fill,class Print>
void keycap(int left,int top,int width,std::string_view key,Fill fill,Print print){
 fill(left,top,width,26,0x496780);
 fill(left+1,top+1,width-2,24,0x14293a);
 print(left+width/2-7*int(key.size()),top+5,key,ink);
}
void panelKey(int left,int top,int width,std::string_view key){
 keycap(left,top,width,key,box,[&](int x,int y,std::string_view s,U c){
  if(lang::index&&s.size()>1){
   auto label=s=="START"?s:lang::get(s);
   lang::paint(label,left+4,top+2,width-8,22,[&](int i,int j){px(i,j,c);},true);
  }else words(x,y,s,c,2,-2);
 });
}
void stripes(int x,int y,int n,U c){
 for(int i=0;i<n;++i)for(int j=0;j<12;++j)box(x+6-j/2+i*11,y+j,6,1,c);
}
constexpr U colors[]={0xf4cb57,0x52edff,0xffb459,0xd3a5ff,0x81edaf,0xff5366,0x76aaff,0xff95df,0xf4cb57};
constexpr const char* labels[]={"OPTION","VULCAN","WIDESHOT","LASER","HOMING","1-UP","SHIELD","POWER","OPTION"};
// A short stem keeps the tip on the pickup and the badge off the terrain.
void badge(int x,int y,int type,bool active){
 U tint=colors[type];
 box(x-1,y-7,3,8,deep);box(x,y-7,1,8,tint);
 box(x-2,y-2,5,5,deep);box(x-1,y-1,3,3,tint);
 box(x-8,y-22,17,17,deep);outline(x-7,y-21,15,15,active?ink:tint);
 if(type==5){
  constexpr int bits[]={0x66,0xff,0xff,0xff,0x7e,0x3c,0x18};
  for(int j=0;j<7;j++)for(int i=0;i<8;i++)if(bits[j]&(128>>i))px(x+i-4,y-16+j,tint);
 }else words(x-4,y-17,std::string_view(labels[type],1),tint,1);
}
// The same signed coordinates used for the ship sprite and pickup hit tests.
// Ship and camera share local space. Only the camera includes the pan offset.
struct Player{int x,y;bool visible;bool operator==(const Player&)const=default;};
Player pilot(bool live){
 if(!live||int8_t(m[0x627e8])<0)return {0,0,false};
 int x=int16_t(rw(0x627ea)),y=int16_t(rw(0x627ee));
 return {int16_t(rw(0x6af04))+x,int16_t(rw(0x6af08))+y,true};
}
int hullShift(bool live){
 if(!live||rw(0x381c2)||rw(0x6af04)<4096||rw(0x6af04)>=5632)return 0;
 return std::clamp(int(int16_t(rw(0xeb0802))),0,160);
}
int terrainAt(const atlas::Stage& a,int col,int row,int hull){
 int sample=row;
 if(&a==atlas::stages&&col>=1024&&col<1408&&row>=-a.y/4){
  // Project the whole hull at the current tile-plane height, not the
  // different heights it happened to have in successive captures.
  if(row>=-a.y/4+64)sample=-1;
  else sample+=(hull+2)/4;
 }
 return U(sample)<U(a.h)&&U(col)<U(a.w)?a.texture[sample*a.w+col]:0;
}
// World atlas strips are snapshots from different times. Inside the
// current camera replace even *empty* cells, so retracting walls leave
// no ghosts. Sample only blocks used at this zoom and never touch pixels,
// HUD storage or game state. Both planes use the current raster registers.
struct LiveTerrain {
 VideoPlanes planes;
 uint16_t cache[64*64]{};
 explicit LiveTerrain(int stage):planes(radarOpacity(stage)){}
 int sample(int x,int y){
  auto& color=cache[(y>>2)*64+(x>>2)];
  if(!color){
   int r=0,g=0,b=0;
   for(int j=y&~3;j<(y&~3)+4;j++)for(int i=x&~3;i<(x&~3)+4;i++){
    U v=planes.pixel(i,j);
    r+=v>>16;g+=(v>>8)&255;b+=v&255;
   }
   color=std::max(1,(r/128<<11)|(g/64<<5)|(b/128));
  }
  return color;
 }
};
// Preserve the atlas behind the boss. The green parallax layer scrolls
// at a different speed and copying it too would leave a rectangular seam.
struct BossPlane{
 uint16_t color[64*64];
 void sample(){
  int size=m[0xeb0811]&3?16:8,bg=m[0xeb0809];
  U palette[256];
  for(int i=1;i<256;i++)palette[i]=rgb(rw(0xe82200+2*i));
  for(int y=0;y<256;y+=4)for(int x=0;x<256;x+=4){
   int r=0,g=0,b=0,count=0;
   for(int j=0;j<4;j++)for(int i=0;i<4;i++){
    int t=tilePixel(x+i,y+j,size,bg);
    if(!t)continue;
    U c=palette[t];r+=c>>16;g+=(c>>8)&255;b+=c&255;count++;
   }
   color[y/4*64+x/4]=count<4?0:std::max(1,(r/count/8<<11)|(g/count/4<<5)|(b/count/8));
  }
 }
};
void mapView(const atlas::Stage& a,Player ship,int hull,int cx,int cy,int y,int h,const std::vector<atlas::Contact>& targets,atlas::Offset shift){
 const int stage=int(&a-atlas::stages);
 cx+=shift.x;cy+=shift.y;
 ship.x+=shift.x;ship.y+=shift.y;
 if(U(ship.x-cx+128)>=256 || U(ship.y-cy+128)>=256)ship.visible=false;
 // Melusina's boss replaces the scrolling tile plane at the lock. Sample
 // it at this run's height without baking a second room into the atlas.
 bool boss=shift.x!=0 && (m[0xeb0809]&1);
 BossPlane room;
 if(boss)room.sample();
 LiveTerrain live(stage);
 const atlas::Corridor* moving=nullptr;
 if(stage==1)for(auto& q:atlas::corridors)
  if(!q.layers.empty()&&cy-128==q.top&&cx+128>=q.left&&cx-128<q.right)moving=&q;
 int front=int16_t(rw(0xeb0802))-cy+128,rear=int16_t(rw(0xe8001a))-cy+128;
 constexpr int left=18,w=280;
 constexpr double aspect=4./3.;
 int mag=1<<mapZoom;
 double scale=std::min((w-18)/(a.w*4.*aspect),(h-16)/(a.h*4.))*mag;
 double sx=scale*aspect,sy=scale;
 auto focus=[mag,ship](double origin,double span,double size,double pos,int player){
  if(mag==1)return origin+span*.5;
  // At 32x a short stage can be magnified past the width of one screen.
  // Pan the excess with the ship so its marker never slips off the edge.
  if(size<276 && ship.visible)return pos+std::clamp((player-pos)/128.,-1.,1.)*(276-size)*.5;
  double margin=std::min(span*.5,size/(mag==2?4:8));
  return std::clamp(pos,origin+margin,origin+span-margin);
 };
 double midx=focus(a.x,a.w*4,w/sx,cx,ship.x),midy=focus(a.y,a.h*4,h/sy,cy,ship.y);
 auto X=[&](int v){return int(std::round(left+w*.5+(v-midx)*sx));};
 auto Y=[&](int v){return int(std::round(y+h*.5+(v-midy)*sy));};
 auto inside=[&](int u,int v){return u>left+1&&u<left+w-2&&v>y+1&&v<y+h-2;};
 auto dot=[&](int u,int v,int r,U col){
  for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(inside(u+i,v+j))px(u+i,v+j,col);
 };
 box(left,y,w,h,deep);outline(left,y,w,h,edge);
 for(int j=y+1;j<y+h-1;j++){
  int wy=int(floor(midy+(j+.5-y-h*.5)/sy));
  int row=(wy-a.y)>>2;
  for(int i=left+1;i<left+w-1;i++){
   bool grid=((i-left-w/2)%24==0||(j-y-h/2)%24==0);
   int wx=int(floor(midx+(i+.5-left-w*.5)/sx));
   int col=(wx-a.x)>>2;
   int c=terrainAt(a,col,row,hull);
   int localX=wx-cx+128,localY=wy-cy+128;
   if(U(localX)<256&&U(localY)<256){
    if(boss){
     int tile=room.color[(localY/4)*64+localX/4];
     if(tile)c=tile;
    }else c=live.sample(localX,localY);
   }else if(moving&&wx>=moving->left&&wx<moving->right&&U(localY)<256){
    c=moving->sample(wx,wy,front,rear);
   }
   if(!c){if(grid)px(i,j,0x102337);continue;}
   int r=c>>11,g=c>>5&63,b=c&31;
   // Blue floor gives the dark portions of space a visible silhouette.
   px(i,j,((16+r*6)<<16)|((41+g*3)<<8)|(61+b*6));
  }
 }
 // Small corner marks show the visible bounds without a line across the ship.
 if(sx*256>=14){
  int x1=X(cx-128),x2=X(cx+128),y1=Y(cy-128),y2=Y(cy+128);
  for(int i:{x1,x2})for(int j:{y1,y2})for(int n=0;n<6;n++){
   dot(i+(i==x1?n:-n),j,0,sub);dot(i,j+(j==y1?n:-n),0,sub);
  }
 }
 // Draw lives last, so a nearby upgrade cannot cover the rarer signal.
 for(int pass=0;pass<2;pass++)for(auto t:targets){
  if((t.type==5)!=pass)continue;
  auto offset=t.active?shift:atlas::projection(stage,t.trigger,true);
  int i=X(t.x+offset.x),j=Y(t.y+offset.y);
  if(!inside(i,j))continue;
  if(mag<16||j<y+24||i<left+10||i>=left+w-10||j>=y+h-4){
   int r=mag<=2?1:2;
   dot(i,j,r+1,deep);dot(i,j,r,colors[t.type]);
  }else badge(i,j,t.type,t.active);
 }
 if(ship.visible){
  int u=X(ship.x),v=Y(ship.y),r=mag>=16?5:3;
  for(int j=-r-2;j<=r+2;j++)for(int i=-r-2;i<=r+2;i++){
   int d=i*i+j*j;
   if(d<=(r+2)*(r+2)&&inside(u+i,v+j))
    px(u+i,v+j,d<=r*r?(d<=2?0xffffff:orange):deep);
  }
 }
}
// The 68000 keeps the unspent points and the award interval in packed
// decimal. Use the actual award counter, independent of deaths and pickups.
int decimalPoints(U bcd){
 int n=0;
 for(int shift=28;shift>=0;shift-=4)n=n*10+((bcd>>shift)&15);
 return n;
}
struct Extend {
 int interval,remaining;
 bool operator==(const Extend&)const=default;
};
Extend nextLife(bool live){
 if(!live)return {50000,50000};
 int interval=decimalPoints(rl(0x38eec));
 int earned=decimalPoints(rl(0x38ee8));
 return {interval,std::max(0,interval-earned)};
}
void drawExtend(Extend life);
// Use the same live difficulty as the stage's spawn and pickup masks.
// PC presets only select assists and never determine the game level.
void drawDifficulty(int level){
 constexpr std::string_view names[]={"EASY","NORMAL","HARD"};
 constexpr U tints[]={0x81edaf,cyan,0xff7685};
 const int x=298-14*int(names[level].size());
 words(18,520,"DIFFICULTY",sub,2,-2);
 for(int i=0;i<3;i++){
  int height=6+5*i;
  box(x-32+8*i,536-height,5,height,i<=level?tints[level]:edge);
 }
 words(x,520,names[level],tints[level],2,-2);
}
constexpr int progressY=479,progressStart=18,progressSpan=279;
void center(int y,std::string_view s,U color,int size=2,int space=-1){
 if(lang::index&&s.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=s.npos){
  int h=(lang::asian()?10:12)*size;
  lang::paint(lang::dynamic(s),16,y-(h-8*size)/2,PW-32,h,[&](int i,int j){px(i,j,color);},true,2*(size*8+space));
  return;
 }
 words((PW-int(s.size())*(8*size+space)+space)/2,y,s,color,size,space);
}
// LOGO, opening illustrations and sprite banks share the same RLE stream.
// A set bit adds a run length byte, with zero encoding a full 256 pixels.
std::vector<B> unpackArt(const std::vector<B>& src,size_t p,size_t count){
 std::vector<B> image;
 image.reserve(count);
 while(image.size()<count){
  int flags=src.at(p++);
  for(int bit=128;bit&&image.size()<count;bit>>=1){
   B color=src.at(p++);
   int run=flags&bit?src.at(p++):1;
   image.insert(image.end(),std::min<size_t>(run?run:256,count-image.size()),color);
  }
 }
 return image;
}
constexpr int header=82,mapTop=86+header,mapHeight=302-header;
void titleLogo(bool weave=true){
 constexpr int w=216,h=64;
 static const auto art=[]{
  auto& src=files[0].at("LOGO");
  auto image=unpackArt(src,512,65536);
  std::vector<U> logo(w*h);
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   // Average subpixels so thin diagonals survive the small header.
   int r=0,g=0,b=0;
   for(int y=0;y<4;y++)for(int x=0;x<4;x++){
    int u=5+(8*i+2*x+1)*246/(8*w),v=20+(8*j+2*y+1)*97/(8*h);
    int k=image[v*256+u]*2;
    U c=k?rgb(src[k]*256+src[k+1]):bg;
    r+=c>>16;g+=(c>>8)&255;b+=c&255;
   }
   logo[j*w+i]=(r/16<<16)|(g/16<<8)|(b/16);
  }
  return logo;
 }();
 // Anchor the bezel weave to the panel on either side.
 if(weave){
  box(0,0,PW,header,bg);
  if(!crt::curve)for(int j=0;j<header;j++)for(int i=(4-j)&7;i<PW;i+=8)px(i,j,0x101c27);
 }
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)
  if(art[j*w+i]!=bg)px((PW-w)/2+i,8+j,art[j*w+i]);
}
void targetingFrame(U tint,int top=86){
 int h=388-top;
 box(18,top,280,h,deep);outline(18,top,280,h,edge);
 for(int j=top+12;j<380;j+=20)for(int i=29;i<292;i+=20)px(i,j,0x20384b);
 for(int x:{18,297})for(int y:{top,387}){
  box(x==18?x:x-14,y,15,2,tint);box(x,y==top?y:y-14,2,15,tint);
 }
}
void monitor(){
 auto b=encounter::boss;
 int pcnt=(100*b.hp+b.total-1)/b.total;
 U tint=pcnt==0?cyan:pcnt<=25?0xff5e6c:orange;
 targetingFrame(tint,mapTop);
 char s[44];
 center(180,b.kind==1?"MIDBOSS MONITOR":"BOSS MONITOR",tint);
 center(206,encounter::name(),ink,3,-4);
 snprintf(s,sizeof s,"%d%%",pcnt);center(242,s,ink,5,-3);
 center(293,b.hp?"HEALTH":"DEFEATED",tint,2,0);
 outline(36,320,244,28,edge);
 int fill=(238*b.hp+b.total-1)/b.total;
 box(39,323,238,22,0x223342);
 box(39,323,fill,22,tint);
 if(fill)box(39,323,fill,3,ink);
 for(int i=1;i<20;i++)box(39+238*i/20,323,1,22,0x102231);
 for(int i=0;i<=4;i++)box(39+238*i/4,350,1,6,sub);
 snprintf(s,sizeof s,"%d / %d HP",b.hp,b.total);center(362,s,sub,2,-2);
 if(rewound)return;
 if(b.count>1){
  words(18,400,"PARTS",sub);
  for(int j=0;j<b.count;j++)box(298-26*(b.count-j),402,21,12,j<b.parts?tint:edge);
 }else center(400,b.hp?"TARGET LOCK":"TARGET DOWN",b.hp?sub:cyan);
}
std::string_view idleState(){
 if(overlay==Opening)return "OPENING";
 if(overlay==Ending)return "ENDING";
 if(menuPage()==Title)return "MAIN MENU";
 if(menuPage()==Config)return "CONFIG";
 if(rw(0xe82500)==0x22e4 && m[0xe82601]==0x3f)return "BRIEFING";
 if(gameplay())return "STAGE START";
 return "LOADING";
}
void idlePanel(){
 box(18,18,6,16,sub);words(32,18,"RADAR",sub);if(lang::index)lang::paint(lang::get("RADAR OFF"),186,14,108,24,[&](int i,int j){px(i,j,sub);},true);
 else words(244,18,"OFF",sub);
 words(18,47,"STANDBY",ink,3,-1);
 targetingFrame(edge);
 for(int r:{30,54,78})for(int i=0;i<360;i+=2){
  double a=i*3.14159265/180;
  px(158+int(std::round(r*std::cos(a))),201+int(std::round(r*std::sin(a))),edge);
 }
 for(int s:{-1,1}){
  line(158+s*13,201,158+s*90,201,edge);line(158,201+s*13,158,201+s*90,edge);
 }
 box(155,198,7,7,cyan);center(314,idleState(),cyan,3,-2);
 center(420,"WAITING FOR STAGE",sub,2,-2);
}
void panel(int stage,int distance,Extend life,bool live,bool paused,int level,const std::vector<atlas::Contact>& targets){
 auto& a=atlas::stages[stage];int finish=a.end();
 int x=live?int16_t(rw(0x6af04))+int16_t(rw(0x6af8c)):a.path.front().x;
 int y=live?int16_t(rw(0x6af08))+int16_t(rw(0x6af90)):a.path.front().y;
 titleLogo();
 box(0,header,PW,GH-header,0x0b1927);
 outline(0,header,PW,GH-header,edge);outline(3,header+3,PW-6,GH-header-6,0x192f40);
 if(!live){
  constexpr int inset=(GH+header-454)/2;
  oy+=inset;idlePanel();oy-=inset;
  return;
 }
 bool battle=encounter::boss.kind!=0;
 oy+=header;
 box(18,18,6,16,cyan);char text[48];snprintf(text,sizeof text,"STAGE %02d",stage+1);
 words(32,18,text,cyan);
 std::string_view status=paused?"PAUSED":rewound?"REWIND":battle?"BOSS":distance==finish?"END":"LIVE";
 int pos=298-int(status.size())*14;
 box(pos-13,22,7,7,live?orange:sub);words(pos,18,status,live?orange:sub,2,-2);
 words(17,47,atlas::titles[stage],ink,3,-1);
 oy-=header;
 if(battle)monitor();else{
  mapView(a,pilot(live),hullShift(live),x+128,y+128,mapTop,mapHeight,targets,atlas::currentProjection(stage,distance));
 }
 if(rewound){
  for(int x:{19,32})for(int i=0;i<10;i++)box(x+i,407-i,1,1+2*i,cyan);
  int tenths=(rewound*Audio::block*10+Audio::sampleRate/2)/Audio::sampleRate;
  snprintf(text,sizeof text,"%d.%d S",tenths/10,tenths%10);
  words(298-14*int(strlen(text)),400,text,ink,2,-2);
  box(55,405,148,5,edge);
  box(55,405,(148*tenths+50)/100,5,cyan);
 }else if(!battle){
  if(!paused&&extras::rewindEnabled()){
   panelKey(18,395,42,guide::padPrompts?"LT":"R");
   words(69,400,"REWIND",sub,2,-2);
  }else words(18,400,"RADAR",sub,2,-2);
  if(guide::padPrompts||!paused)panelKey(180,395,42,guide::padPrompts?"RT":"E");
  // A magnifier keeps the zoom shortcut distinct from the rewind key.
  for(int j=-7;j<=7;j++)for(int i=-7;i<=7;i++){
   int rr=i*i+j*j;
   if(rr>=22&&rr<=46)px(237+i,405+j,sub);
  }
  for(int i=4;i<=10;i++)box(236+i,404+i,3,3,sub);
  snprintf(text,sizeof text,"%dX",1<<mapZoom);
  words(298-14*int(strlen(text)),400,text,ink,2,-2);
 }
 box(18,428,280,1,edge);
 // A compact readout also signals the next event beyond the zoomed view.
 const atlas::Contact* next=nullptr;
 for(auto& q:targets)if(!next||(q.active&&!next->active)||(q.active&&q.type==5)){next=&q;if(q.active&&q.type==5)break;}
 if(next){
  if(lang::index)lang::paint(lang::get(next->active?"NOW":"NEXT"),18,440,124,24,[&](int i,int j){px(i,j,sub);});
  else words(18,444,next->active?"NOW":"NEXT",sub,2,-2);
  int type=next->type;
  int labelX=298-14*int(strlen(labels[type]));
  box(labelX-18,448,8,8,colors[type]);words(labelX,444,labels[type],colors[type],2,-2);
 }else words(18,444,"NO SIGNAL",sub,2,-2);
 auto position=[&](int d){return progressStart+d*progressSpan/finish;};
 int marker=position(distance);
 box(progressStart,progressY,progressSpan+1,4,0x304659);
 box(progressStart,progressY,marker-progressStart+(distance==finish),4,cyan);
 for(int pass=0;pass<2;pass++)for(auto& p:a.objects){
  if(!(p.mask&(1<<level))||(p.type==5)!=pass)continue;
  box(position(p.d)-1,progressY-8,3,5,p.next<=rl(0x3b448)?edge:colors[p.type]);
 }
 for(int j=0;j<=5;j++)box(marker-5+j,progressY-2+j,11-2*j,1,orange);
 snprintf(text,sizeof text,"%d%%",distance*100/finish);
 words(18,495,"STAGE PROGRESS",sub,2,-2);
 words(298-int(strlen(text))*14,495,text,ink,2,-2);
 drawDifficulty(level);
 drawExtend(life);
 box(18,644,280,1,edge);
 std::string_view mode=hudMode==0?"IN":hudMode==1?"OUT":"OUT EX";
 int left=(PW-44-14-56-int(mode.size())*14)/2;
 panelKey(left,657,44,guide::padPrompts?"Y":"F4");
 if(lang::index){
  lang::paint(lang::get(hudMode==0?"HUD IN":hudMode==1?"HUD OUT":"HUD OUT EX"),left+58,658,PW-left-74,24,[&](int i,int j){px(i,j,orange);});
  return;
 }
 words(left+58,662,"HUD",sub,2,-2);
 words(left+114,662,mode,orange,2,-2);
}
// HUD OUT leaves every pixel of the 4:3 scene intact. The external
// rails share the same logical coordinates as the side panel.
constexpr int outW=768,outH=576;
const char* modes[]={"HUD IN","HUD OUT","HUD OUT EX"};
int gameW(){return outsideHud()?outW:GW;}
int gameH(){return outsideHud()?outH:GH;}
int sceneX(){return gameX()+(GW-gameW())/2;}
int sceneY(){return 12+(GH-gameH())/2;}
int glyph(int id,int x,int y){
 auto& f=files[0].at("FONT");int color=0;
 for(int p=0;p<4;p++)color|=((f[32+id*32+p*8+y]>>(7-x))&1)<<p;
 return color;
}
// Remove the overprinted red labels from the two rows of weapon glyphs.
// Restore the barrel edges underneath, then light the metal in the slot colour.
int gunPixel(int k,int x,int y){
 int c=glyph(0x84+k*7+x/8+y/8*32,x%8,y%8);
 if(k==0&&x>=32&&y>=10)return y==10?11:y==11?10:0;
 if(k==1&&x>=26&&y>=10){
  if(x>=41&&y<14)return c==2?12:c;
  return y==10?11:y==11&&x<32?10:0;
 }
 if(k==2&&x>=31&&y>=10)return 0;
 if(k==3&&x>=9&&y>=10)return y==10&&c?12:(x==41&&y==11?13:0);
 return c;
}
U shade(U c,int a){return (((c&0xff00ff)*a>>8)&0xff00ff)|(((c&0xff00)*a>>8)&0xff00);}
void weapon(int k,int x,int y,int scale,bool owned,U accent){
 constexpr U steel[]={0,0x596c86,0,0xffffff,0xacc6df,0xeafeff,0xd7e9ef,0xffffff,
  0x182940,0x273b58,0x455b79,0x657e99,0x879fba,0xb7d2df,0xf1fbff,0xffffff};
 for(int j=0;j<16;j++)for(int i=0;i<56;i++){
  int c=gunPixel(k,i,j);if(!c)continue;
  U color=c==2?accent:c==9?shade(accent,120):steel[c];
  box(x+scale*i,y+scale*j,scale,scale,owned?color:shade(color,108));
 }
}
void displayNumber(int x,int y,const char* s,U col){
 constexpr unsigned digits[]={0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf};
 for(;*s;s++,x+=23){
  int i=*s-'0';if(i<0||i>9)continue;
  for(int j=0;j<5;j++)for(int u=0;u<3;u++)if((digits[i]>>(14-3*j-u))&1)
   box(x+u*6,y+j*6,6,6,j==4?shade(col,211):col);
 }
}
void drawExtend(Extend life){
 constexpr U coral=0xff7685;
 box(18,546,280,1,edge);
 // Original ship from the X68000 life display.
 for(int j=0;j<8;j++)for(int i=0;i<16;i++)
  if(glyph(0x70+i/8,i%8,j))box(19+i*3,553+j*3,3,3,coral);
 words(80,557,"NEXT 1-UP",ink,2,-1);
 stripes(252,559,4,edge);
 char digits[16];
 snprintf(digits,sizeof digits,"%d",life.remaining);
 int n=int(strlen(digits)),x=18;
 if(n>3){
  char thousands[12]={};
  memcpy(thousands,digits,n-3);
  displayNumber(x,582,thousands,orange);
  x+=23*(n-3);
  box(x,606,5,6,orange);box(x-2,612,4,4,orange);
  x+=11;
 }
 displayNumber(x,582,digits+std::max(0,n-3),orange);
 if(lang::index)lang::paint(lang::get("PTS LEFT"),168,586,130,24,[&](int i,int j){px(i,j,sub);},true);
 else words(188,590,"PTS LEFT",sub,2,-2);
 int filled=int(280LL*(life.interval-life.remaining)/std::max(1,life.interval));
 box(18,621,280,5,0x263e51);box(18,621,filled,5,coral);
 for(int j=1;j<10;j++)box(18+28*j,621,2,5,0x0b1927);
}
// Narrow 5x7 lettering leaves a full pixel gutter even for WIDESHOT.
void weaponType(int x,int y,const char* text,U color){
 if(lang::index){
  lang::paint(lang::get(text),x,y-3,int(strlen(text))*12,lang::asian()?16:20,[&](int i,int j){px(i,j,color);});
  return;
 }
 constexpr const char* alphabet="ACDEGHILMNORSTUVWPFKB";
 constexpr B strokes[][7]={
  {14,17,17,31,17,17,17},{15,16,16,16,16,16,15},{30,17,17,17,17,17,30},
  {31,16,16,30,16,16,31},{15,16,16,23,17,17,14},{17,17,17,31,17,17,17},
  {31,4,4,4,4,4,31},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},
  {17,25,25,21,19,19,17},{14,17,17,17,17,17,14},{30,17,17,30,20,18,17},
  {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
  {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},
  {30,17,17,30,16,16,16},{31,16,16,30,16,16,16},{17,18,20,24,20,18,17},
  {30,17,17,30,17,17,30}
 };
 for(;*text;++text,x+=12){
  auto p=strchr(alphabet,*text);
  if(p)for(int j=0;j<7;j++)for(int i=0;i<5;i++)
   if(strokes[p-alphabet][j]&(16>>i))box(x+2*i,y+2*j,2,2,color);
 }
}
// The shield is a signed damage budget. Zero still absorbs one contact
// (38fe6), and 48 is the game's threshold for the damaged sprite (392e6).
void equipment(){
 const int hp=int16_t(rw(0x6282c)),type=rw(0x62816);
 const bool shield=hp>=0,option=type<4;
 auto slot=[](int x,const char* label,U tint,bool active){
  box(x,286,76,124,0x0b1927);
  box(x+6,286,64,1,edge);box(x+6,409,64,1,edge);
  weaponType(x+3,298,label,active?tint:sub);
  if(!active)box(x+28,351,20,4,sub);
 };
 slot(0,"SHIELD",colors[6],shield);
 slot(852,"OPTION",colors[0],option);
 // Use the pickup artwork and its sprite palette. The generator cycles
 // tile 50, so read the equipped variant from the four source tiles.
 auto icon=[](int cx,U source){
  for(int j=0;j<16;j++)for(int i=0;i<16;i++){
   int c=(m[source+4*j+(i&8)*8+(i&7)/2]>>(i&1?0:4))&15;
   if(c)box(cx-24+i*3,320+j*3,3,3,rgb(rw(0xe823e0+2*c)));
  }
 };
 if(shield){
  icon(38,0xeb8000+0x55*128);
  U tint=hp<=48?orange:colors[6];
  int pct=std::min(100,(hp*100+64)/128);
  if(hp==0){
   // The original font has no less-than glyph.
   for(int j=-3;j<=3;j++)box(18+abs(j)*2,381+2*j,4,2,tint);
   words(31,374,"1%",tint,2,-2);
  }else{
   char value[8];snprintf(value,sizeof value,"%d%%",pct);
   words(38-int(strlen(value))*7,374,value,hp<=48?tint:ink,2,-2);
  }
  box(7,396,62,5,0x273e51);
  box(7,396,std::clamp(hp*62/128,2,62),5,tint);
  for(int i=1;i<8;i++)box(5+i*8,396,2,5,0x0b1927);
 }
 if(option){
  constexpr const char* motion[]={"FLANK","SWING","ORBIT","TRAIL"};
  icon(890,0x72b5e + type*128);
  weaponType(861,375,motion[type],ink);
  for(int i=0;i<4;i++)box(859+i*16,396,14,5,i==type?colors[0]:0x273e51);
 }
}
void fancy(){
 equipment();
 char t[24];
 box(0,0,928,54,0x0b1927);box(0,53,928,1,edge);box(0,0,7,54,cyan);
 if(lang::index)lang::paint(lang::get("SCORE SHORT"),22,16,84,24,[&](int i,int j){px(i,j,cyan);});
 else words(22,20,"SCORE",cyan);
 snprintf(t,sizeof t,"%08X",rl(0x627f4));displayNumber(120,12,t,ink);
 box(334,10,1,34,edge);words(367,20,"HI-SCORE",sub,2,-2);
 snprintf(t,sizeof t,"%08X",rl(0x75b7e));displayNumber(500,12,t,orange);
 box(720,10,1,34,edge);
 // Original ship silhouette from the top text plane.
 for(int y=0;y<12;y++)for(int x=208;x<232;x++)
  if(hudPixels[y*256+x])box(735+3*(x-208),9+y*3,3,3,cyan);
 words(813,20,"X",sub);snprintf(t,sizeof t,"%02d",std::clamp(int(int16_t(rw(0x62822))),0,99));
 displayNumber(854,12,t,ink);
 constexpr U accent[]={0x53e8f4,0xffb459,0xc098ff,0x81edaf};
 constexpr const char* names[]={"VULCAN","WIDESHOT","LASER","HOMING"};
 for(int k=0;k<4;k++){
  int x=k*233,y=GH-55,lv=int16_t(rw(0x6281a+2*k));
  bool selected=rw(0x62818)==U(k),owned=lv>=0;
  U a=accent[k];U label=selected?ink:owned?sub:0x51677b;
  box(x,y,229,55,selected?shade(a,52):0x0b1927);
  box(x,y,229,selected?3:1,selected?a:edge);
  box(x,y+3,4,52,selected?a:0x21384c);
  if(selected){
   for(int j=0;j<5;j++)box(x+10+j*3,y+7+j*3,116-j*6,44-j*6,shade(a,60+j*6));
  }
  weapon(k,x+11,y+12,2,owned,a);
  weaponType(x+130,y+11,names[k],label);
  if(owned){
   weaponType(x+130,y+33,"LV",a);snprintf(t,sizeof t,"%d",lv+1);words(x+161,y+32,t,a);
   for(int n=0;n<=int(cheats::maxWeaponLevel);n++)box(x+184+n*19,y+36,16,9,n<=lv?a:0x273e51);
  }else{
   box(x+130,y+39,19,3,edge);box(x+153,y+39,19,3,edge);
  }
 }
}
void outside(){
 ox=gameX();oy=12;
 for(int x:{0,852}){
  box(x,60,76,576,0x0b1725);
  for(int j=0;j<24;j++)box(x+8,68+j*24,60,1,0x162a3d);
  for(int j:{76,609})stripes(x+14,j,4,edge);
  if(hudMode!=2)for(int j=0;j<9;j++)box(x+36,290+j*14,4,7,j==4?cyan:edge);
 }
 if(!crt::curve)outline(79,59,770,578,edge);
 if(hudMode==2)fancy();
 else{
  for(int k:{0,1}){
   int v=k?642:0;
   box(0,v,928,54,0x0b1927);box(0,v+(k?0:53),928,1,edge);
   for(int j=0;j<(k?16:12);j++)for(int i=0;i<256;i++){
    int c=hudPixels[(k*16+j)*256+i];
    if(c)box(80+i*3,v+(k?3:9)+j*3,3,3,rgb(rw(0xe82200+2*c)));
   }
  }
  if(lang::index)for(int u:{9,113}){
   auto color=[&](int x,int y){return rgb(rw(0xe82200+2*hudPixels[y*256+x]));};
   if(!color(u,3)||color(u,3)==color(u,6))continue;
   int left=80+3*u;U ink=color(u+2,4);
   for(int j=0;j<7;j++)box(left,18+3*j,84,3,color(u,3+j));
   lang::paint(lang::get(u==9?"SCORE SHORT":"HI-SC"),left+1,18,82,21,[&](int i,int j){px(i,j,ink);},true,24);
  }
 }
 ox=oy=0;
}
void paintFrame(){
 int gx=gameX();
 ox=oy=0;
 std::fill_n(surface,CW*CH,bg);
 if(crt::curve)return;
 for(int y=0;y<CH;y++)for(int x=0;x<CW;++x)if(((x+y)&7)==0)px(x,y,0x101c27);
 outline(gx-5,7,GW+10,GH+10,edge);
 outline(gx-3,9,GW+6,GH+6,0x1e3445);
 for(int a:{0,1})for(int b:{0,1}){
  int x=a?gx+GW+3:gx-6,y=b?GH+15:6;
  box(x-(a?23:0),y,25,2,0x69a4af);box(x,y-(b?23:0),2,25,0x69a4af);
 }
}
void paint(bool paused=false){
 static GameSide previousSide=GameSide::Off;
 static bool frameReady=false;
 static bool glass=false;
 bool moved=!frameReady||previousSide!=layoutSide()||glass!=bool(crt::curve);
 glass=bool(crt::curve);
 previousSide=layoutSide();frameReady=true;
 if(movies::playing()){
  paintFrame();
  if(overlay==Game){movies::deckOverlay();return;}
  panelKey(1116,668,86,extras::skipKey());
  words(1212,673,"SKIP",sub,2,-2);
  return;
 }
 if(ranked::running()||ranked::screen==ranked::Pause){paintFrame();ranked::paintSide();return;}
 if(menuPage()==Config){paintFrame();return;}
 if(extras::title()){paintFrame();extras::presetPanel();return;}
 if(centered()){
  if(moved)paintFrame();
  return;
 }
 bool inGame=encounter::active();
 int stage=0;
 if(overlay==Game){
  U id=menuPage()==Outside?rw(0x381c2):rw(0x75b6c);
  if(id<7)stage=id;
 }
 int dist=inGame?std::min(rl(0x6ad96),U(atlas::stages[stage].end())):0;
 int level=atlas::difficulty(inGame);
 auto targets=atlas::contacts(atlas::stages[stage],inGame,level);
 static std::vector<atlas::Contact> oldTargets;
 static U prev=~0u,prevXY=0,prevEvent=0;
 static Extend prevLife{};
 Extend life=nextLife(inGame);
 static Player prevShip{};
 static int prevHull=0;
 Player ship=pilot(inGame);
 int hull=hullShift(inGame);
 U event=inGame?rl(0x3b448):0;
 U key=dist|(int(guide::padPrompts)<<21)|(level<<29)|(stage<<16)|(inGame<<20)|(paused<<22)|(mapZoom<<23)|(hudMode<<26)|(outsideHud()<<28);
 U xy=inGame?((rw(0x6af04)+rw(0x6af8c))<<16|((rw(0x6af08)+rw(0x6af90))&65535)):0;
 static encounter::Meter prevBoss;
 static int lastRewind=0;
 // A plane can move during a scroll stop, even with a stationary pilot.
 bool refresh=moved||lastRewind!=rewound||!inGame||encounter::boss!=prevBoss||(!encounter::boss.kind&&!paused);
 prevBoss=encounter::boss;lastRewind=rewound;
 if(!refresh&&prev==key&&life==prevLife&&xy==prevXY&&event==prevEvent&&ship==prevShip&&hull==prevHull&&targets==oldTargets){if(outsideHud())outside();return;}
 prev=key;prevLife=life;prevXY=xy;oldTargets=targets;
 prevEvent=event;prevShip=ship;prevHull=hull;
 paintFrame();
 ox=gameSide==GameSide::Right?12:952;oy=12;panel(stage,dist,life,inGame,paused,level,targets);
 ox=oy=0;
 if(outsideHud())outside();
}
}

#include "crt.h"
#include "guide.h"
#include "extras.h"
void save(const char* path="view.ppm",bool paused=false){
 using namespace cabinet;
 paused=paused||guide::runPause();
 draw();extras::drawTitleRow();paint(paused||cheats::originalPaused());bool guides=guide::render(paused);
 std::vector<U> filtered;
 if(crt::active()){
  crt::Screen screen;
  screen.prepare({gameW(),gameH(),width,height,gameW(),gameH(),crt::scan,crt::strength,crt::mask,crt::curve,lang::doubled});
  filtered.resize(gameW()*gameH());
  if(guides&&!paused){screen.compose<true>(filtered.data(),gameW());guides=false;}
  else screen.compose<false>(filtered.data(),gameW());
 }
 guides=guide::overlay(paused,!filtered.empty(),guides);
 FILE *fp=fopen(path,"wb");if(!fp)stop("capture");
 fprintf(fp,"P6\n%d %d\n255\n",CW,CH);
 for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
  U col=surface[y*CW+x];int i=x-sceneX(),j=y-sceneY();
  if(U(i)<gameW()&&U(j)<gameH())col=filtered.empty()?pixels[((j*2+1)*height/(2*gameH()))*width+(i*2+1)*width/(2*gameW())]:filtered[j*gameW()+i];
  if(guides&&U(i)<gameW()&&U(j)<gameH())col=guide::blend(col,i,j);
  fputc(col>>16,fp);fputc(col>>8,fp);fputc(col,fp);
 }
 fclose(fp);
}
