// Diagnostic playback of the original scroll and map loaders. No ships,
// weapons or HUD are drawn into the map. This code is not linked into the game.
#define NAIOUS_EXTRACT
#define main releaseMain
#include "src/main.cpp"
#undef main
#include <limits>
struct Pos{int d,x,y;};
struct Shot{int x,y;uint16_t pixels[64*64];};
static void writeInt(FILE *f,int v){if(fwrite(&v,4,1,f)!=1)stop("map write");}
int main(int argc,char **argv){
 if(argc!=3)return 2;
 int stage=atoi(argv[1]);
 // Observed terminal counters after the final scrolling instruction.
 constexpr int end[]={11680,13312,6144,8960,10464,18176,14592};
 if(stage<0||stage>=7)return 2;
 limit=27000;init();
 // Fade only the graphics planes before 4x4 sampling. Keep the tile
 // layer and the solid cells on The Aster's mixed plane at full strength.
 // Subspace's high-frequency raster pattern needs a much lighter touch.
 backgroundOpacity=radarOpacity(stage);
 if(stage==1)for(auto& q:atlas::corridors)q.layers.resize(q.cells()*2);
 vector<Pos> route;
 vector<Shot> shots;
 int left=0,top=0,right=0,bottom=0,settled=0;
 int lastX=-1,lastLo=-1,lastHi=-1;
 for(int f=0;f<limit;f++){
  if(f==120)ww(0x75b6c,stage);
  buttons=f>220&&f%60<10?64:0;
  if(f>730){buttons=64;ww(0x62822,3);}
  // Sweep the reactor with normal directional input during the scroll lock.
  // The straight firing pass otherwise misses the target and stops at 7807.
  if(stage==4&&f>14300)buttons|=(f/30)%2?1:2;
  tick();
  if(!gameplay()||rw(0x381c2)!=stage||f<500)continue;
  int d=rl(0x6ad96),x=int16_t(rw(0x6af04)),y=int16_t(rw(0x6af08));
  if(d>end[stage]||(!route.empty()&&d<route.back().d))stop("scroll");
  if(d==end[stage]&&settled++)break;
  if(route.empty()||d>=route.back().d+4||(d==end[stage]&&d!=route.back().d))
   route.push_back({d,x,y});
  if(!d && !rw(0x6afd8))continue;
  auto shift=atlas::currentProjection(stage,d);
  if(shift.x)continue; // Boss tiles are drawn live over the last full corridor.
  y+=shift.y;
  // Some corridors pan vertically within a 512-high tilemap. Sample both
  // ends of that range so off-camera items can sit on their actual terrain.
  int offset=int16_t(rw(0x6af90)),lo=int16_t(rw(0x6afd6)),hi=int16_t(rw(0x6afda))-256;
  if(hi<lo||hi-lo>256||abs(lo)>256||abs(hi)>256)lo=hi=offset;
  // Melusina's hull rises and falls independently of the stage scroll.
  // Align the tile layer before joining strips, otherwise its edge becomes
  // a permanently diagonal trace of the test run.
  if(stage==0&&x>=4096&&x<5632&&y==0){
   offset=int16_t(rw(0xeb0802));lo=0;hi=160;
  }
  // Sample every distinct 4x4 atlas position, including diagonal turns
  // and changes of range without an advance of the scroll counter.
  int col=int(floor((x+2)/4.)),rowLo=int(floor((y+lo+2)/4.)),rowHi=int(floor((y+hi+2)/4.));
  if(col==lastX && rowLo==lastLo && rowHi==lastHi)continue;
  lastX=col;lastLo=rowLo;lastHi=rowHi;
  // Read each strip near the middle of the camera, while its source
  // tiles are resident. Remove each plane's own vertical displacement.
  if(stage==1)for(auto& q:atlas::corridors){
   int wx=col*4+128;
   if(y!=q.top||wx<q.left||wx>=q.right)continue;
   VideoPlanes planes(radarOpacity(stage));
   int tileY=int16_t(rw(0xeb0802))-y,pageY=int16_t(rw(0xe8001a))-y;
   planes.bg=0;
   for(int v=0;v<512;v+=4){
    int cell=v/4*q.width()+(wx-q.left)/4;
    int r[2]{},g[2]{},b[2]{},count=0;
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
     int u=wx-x+i;
     int t=tilePixel(u,v+j-tileY,planes.size,m[0xeb0809]);
     U c=planes.colors[256+t];
     if(t){++count;r[0]+=c>>16;g[0]+=(c>>8)&255;b[0]+=c&255;}
     c=planes.pixel(u,v+j-pageY);
     r[1]+=c>>16;g[1]+=(c>>8)&255;b[1]+=c&255;
    }
    for(int k=0;k<2;k++){
     int n=k?16:count;
     if(n>=4)q.layers[cell+k*q.cells()]=max(1,(r[k]/n/8<<11)|(g[k]/n/4<<5)|(b[k]/n/8));
    }
   }
  }
  for(int oy:{lo,hi}){
  draw(true,oy-offset);
  if(width!=256||height!=256)stop("stage size");
  auto& shot=shots.emplace_back();shot.x=col;shot.y=oy==lo?rowLo:rowHi;
  for(int j=0;j<64;j++)for(int i=0;i<64;i++)
   shot.pixels[j*64+i]=terrainColor(pixels,i*4,j*4);
  left=min(left,shot.x);top=min(top,shot.y);
  right=max(right,shot.x+64);bottom=max(bottom,shot.y+64);
  if(hi==lo)break;
  }
 }
 if(!settled||route.empty()||route.front().d>8)stop("incomplete map");
 int w=right-left,h=bottom-top;
 vector<uint16_t> image(w*h),rank(w*h,65535);
 // The closest camera centre wins where strips overlap.
 for(auto& shot:shots)for(int j=0;j<64;j++)for(int i=0;i<64;i++){
  // A 256-wide shot can straddle the hull's right edge. Its lower 160
  // rows are animation samples only inside the hull, never a second room.
  if(stage==0 && shot.y+j>=256/4 && (shot.x+i<4096/4||shot.x+i>=5632/4))continue;
  int k=(shot.y-top+j)*w+shot.x-left+i,r=(j-32)*(j-32)+(i-32)*(i-32);
  // Keep each 32-pixel piston in one exposure outside the live viewport.
  // Align to the cylinder centre rather than assembling a sloping edge
  // from eight strips taken while the two layers are in motion.
  if(stage==1){
   int x=(shot.x+i)*4,y=(shot.y+j)*4;
   if((x>=3248&&x<4464&&y>=-768&&y< -512)||(x>=6000&&x<7600&&y>=0&&y<256)){
    int centre=((x+16)/32)*8;
    int delta=centre-shot.x-32;
    r=delta*delta+(j-32)*(j-32);
   }
  }
  if(r<=rank[k]){rank[k]=r;image[k]=shot.pixels[j*64+i];}
 }
 FILE *out=fopen(argv[2],"wb");if(!out)stop("output");
 for(int v:{left*4,top*4,w,h,int(route.size())})writeInt(out,v);
 for(auto p:route){writeInt(out,p.d);writeInt(out,p.x);writeInt(out,p.y);}
 for(int j=0;j<h;j++){
  int a=0,b=w;auto row=image.data()+j*w;
  while(a<b&&!row[a])++a;while(b>a&&!row[b-1])--b;
  writeInt(out,a);writeInt(out,b-a);fwrite(row+a,2,b-a,out);
 }
 if(fclose(out))stop("map output");
 if(stage==1){
  FILE* layers=fopen((string(argv[2])+".layers").c_str(),"wb");
  if(!layers)stop("map layers");
  fwrite("NAIPLAN1",1,8,layers);
  for(auto& q:atlas::corridors){
   if(find(q.layers.begin()+q.cells(),q.layers.end(),0)!=q.layers.end())stop("missing Aster strip");
   if(fwrite(q.layers.data(),2,q.layers.size(),layers)!=q.layers.size())stop("map plane size");
  }
  if(fclose(layers))stop("map layers output");
 }
 auto p=route.back();
 printf("stage %d: %zu strips, %dx%d, scroll %d, camera (%d,%d) -> (%d,%d)\n",
  stage+1,shots.size(),w,h,p.d,route.front().x,route.front().y,p.x,p.y);
}
