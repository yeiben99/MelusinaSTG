#pragma once
// Included inside extras. Decode directly from the two imported disks, never
// from live VRAM (the title, briefing and stage reuse the same sprite slots).
namespace manualArt {
constexpr int w=144,h=90;
using Bytes=std::vector<B>;
int word(const Bytes& data,int pos){return data.at(pos)*256+data.at(pos+1);}

// OPSC pictures store destination X/Y then dimensions, followed by indexed
// RLE. The matching palettes are part of OPMAIN, not the picture file.
void scene(int x,int y,const char* name,int palette,int sx,int sy,int sw,int sh,int width=w,int height=h,const char* program="OPMAIN"){
 bool title=!strncmp(name,"EXTITLE",7),logo=!strcmp(name,"LOGO");
 auto& disk=files[title||logo?0:1];
 auto& src=disk.at(name);
 auto& pal=logo?src:disk.at(title?"TITLE":program);
 int pitch=logo?256:word(src,4),rows=logo?256:word(src,6);
 if(pitch>256||rows>256)stop("manual illustration");
 auto indices=unpackArt(src,logo?512:8,pitch*rows);
 U colors[256];
 for(int i=0;i<256;i++)colors[i]=rgb(word(pal,palette+2*i));
 // Average four samples at the source's display aspect. Index zero lets
 // us layer the station and planets over the original star field.
 for(int j=0;j<height;j++)for(int i=0;i<width;i++){
  U& dst=surface[(y+j-height/2)*CW+x+i-width/2];
  int r=0,g=0,b=0;
  for(int v:{1,3})for(int u:{1,3}){
   int a=sx+(4*i+u)*sw/(4*width),t=sy+(4*j+v)*sh/(4*height);
   int index=U(a)<U(pitch)&&U(t)<U(rows)?indices[t*pitch+a]:0;
   U c=index?colors[index]:dst;
   r+=c>>16;g+=(c>>8)&255;b+=c&255;
  }
  dst=(r/4<<16)|(g/4<<8)|(b/4);
 }
}
void stars(int x,int y){
 scene(x,y,"OPSC01_2",0x362,0,0,256,216);
}
struct Bank{
 Bytes data;
 const Bytes& palette;
 int base;
 Bank(const char* name,const char* stage):palette(files[0].at(stage)),base(word(palette,12)){
  auto& src=files[0].at(name);
  data=unpackArt(src,4,word(src,2));
 }
 void tile(int x,int y,int id,int scale=2,int group=15,int flip=0)const{
  for(int j=0;j<16;j++)for(int i=0;i<16;i++){
   int c=(data.at(128*id+4*j+(i&8)*8+(i&7)/2)>>(i&1?0:4))&15;
   if(c)box(x+((flip&1?15-i:i)-8)*scale,y+((flip&2?15-j:j)-8)*scale,
            scale,scale,rgb(word(palette,base+32*group+2*c)));
  }
 }
};
const Bank& player(){static const Bank b("MY_PCG","COL_SCL");return b;}
const Bank& colony(){static const Bank b("COL_PCGS","COL_SCL");return b;}
// Melusina's boss is a mirrored 8x8 tile layer with two pairs of
// 16x16 sprites behind it. Use the disk banks without loading an arena.
void bigeye(int x,int y){
 static const auto portrait=[](){
  Bank hull("COL_PCGB","COL_SCL");
  auto ids=unpackArt(files[0].at("COL_BGM"),0x246d,172+32*32);
  std::vector<U> image(w*h);
  auto sample=[&](int u,int v,U background)->U{
   if(u>=256)return background;
   int t=ids[172+v/8*32+u/8];
   int row=v<128?v%8:7-v%8;
   int c=hull.data.at(t*32+row*4+u%8/2)>>(u%2?0:4)&15;
   int group=2;
   if(!c&&u>=160&&u<176&&v>=96&&v<160){
    int i=u-160,j=v<128?v-96:159-v;
    for(group=1;group<=2;group++){
     int id=(group==1?80:83)+j/16;
     c=colony().data.at(id*128+(i/8)*64+(j%16)*4+i%8/2)>>(i%2?0:4)&15;
     if(c)break;
    }
   }
   return c?rgb(word(hull.palette,hull.base+32*group+2*c)):background;
  };
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   U sum=0;
   for(int a:{0,1})for(int b:{0,1}){
    U c=sample(56+(i*2+a)*3/4,38+2*j+b,0);
    sum+=(c&0xfcfcfc)>>2;
   }
   image[j*w+i]=sum;
  }
  return image;
 }();
 grid(x,y,w,h);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(U c=portrait[j*w+i])px(x+i,y+j,c);
}
void asp(int x,int y,int first=15){
 for(int i=0;i<3;i++)player().tile(x+32*(i-1),y,first+i);
}
void formation(int x,int y,int row){
 // The last four tiles are the generator's formation icons (RAM 72b5e).
 constexpr int pods[][4]={{0,-26,0,26},{24,-23,-24,23},{34,23,-34,-23},{-36,17,-56,-10}};
 asp(x+(row==3?21:0),y,row==1?20:15);
 for(int i:{0,2})player().tile(x+pods[row][i],y+pods[row][i+1],124+row);
}
void lives(int x,int y,int count){
 for(int k=0;k<count;k++)for(int j=0;j<8;j++)for(int i=0;i<16;i++)
  if(glyph(0x70+i/8,i%8,j))box(x-16+(2*k-count+1)*20+i*2,y-8+j*2,2,2,0xff7685);
}
void menu(int x,int y,int selected){
 constexpr View choices[]={"GAME START","CONTINUE","CONFIGURATION"};
 for(int i=0;i<3;i++){
  if(i==1&&selected!=1)continue; // Continue appears only after a loss.
  words(x-51,y-26+i*22,choices[i],i==selected?0xff3939:ink,1);
 }
}
void settings(int x,int y,int row){
 switch(row){
  case 0:mid(x,y-25,"STAGE 1",ink);lives(x,y+17,3);break;
  case 1:for(int i=0;i<3;i++)mid(x,y-33+25*i,i==0?"EASY":i==1?"NORMAL":"HARD",i==1?orange:soft);break;
  case 2:
   asp(x-22,y-15);
   for(int i=0;i<3;i++)player().tile(x+25+16*i,y-15,107,1,4);
   mid(x,y+12,"AUTO",orange);break;
  case 3:mid(x,y-23,"MUSIC 00",orange);mid(x,y+9,"SOUND 00",ink);break;
 }
}
void illustrate(int x,int y,int chapter,int row){
 switch(chapter){
  case 0:
   switch(row){
    case 0:scene(x,y,"OPSC15_3",0x2ece,0,12,256,216);break;
    case 1:scene(x,y,"OPSC05_1",0x16c4,81,106,175,148);break;
    case 2:scene(x,y,"OPSC01_1",0x362,0,40,256,216);
           scene(x,y,"OPSC01_3",0x362,-16,0,284,240);break;
    case 3:scene(x,y,"OPSC02_1",0x924,16,34,225,190);break;
   }break;
  case 1:
   if(row==0)scene(x,y,"OPTITLE",0x2ece,-8,-65,272,230);
   else if(row<3)menu(x,y,row);
   else{stars(x,y);asp(x,y-13);mid(x,y+13,"PAUSED",cyan);}
   break;
  case 2:settings(x,y,row);break;
  case 3:
   weapon(row,x-56,y-28,2,true,colors[1+row]);
   colony().tile(x,y+21,17+row);break;
  case 4:formation(x,y,row);break;
  case 5:
   if(row==0){
    colony().tile(x-16,y-20,14);colony().tile(x+16,y-20,15);
    player().tile(x,y+19,124);
   }else if(row==1)colony().tile(x,y,23,4);
   else if(row==2){colony().tile(x-33,y,21,3);colony().tile(x+33,y,22,3);}
   else{
    for(int i=0;i<4;i++)colony().tile(x+32*(i%2)-16,y+32*(i/2)-24,25,2,7,i);
    lives(x,y+30,2);
   }
   break;
  case 6:
   stars(x,y);
   switch(row){
    case 0:scene(x,y,"OPSC03_1",0xd76,0,24,256,216);break;
    case 1:scene(x,y,"OPSC13_2",0x3212,0,-45,179,152);break;
    case 2:scene(x,y,"OPSC02_1",0x924,45,103,148,125);break;
    case 3:scene(x,y,"OPSC08_1",0x244c,-54,-4,268,226);break;
   }break;
  case 7:
   stars(x,y);
   switch(row){
    case 0:scene(x,y,"OPSC11_1",0x2bee,-56,-9,270,228);break;
    case 1:scene(x,y,"OPSC15_1",0x2ece,-37,-5,290,245);break;
    case 2:scene(x,y,"OPSC01_3",0x362,0,4,176,149);break;
    case 3:scene(x,y,"OPSC01_1",0x362,0,40,256,216);break;
   }break;
  case 8:
   switch(row){
    case 0:scene(x,y,"EXTITLE",0xfb2,-15,-31,214,181);break;
    case 1:
     scene(x-36,y-10,"LOGO",0,0,-52,256,240,68,48);
     scene(x+36,y-10,"OPSC15_3",0x2ece,0,6,256,240,68,48);
     for(int i:{-36,36})words(x+i-24,y+21,i<0?"DISK 0":"DISK 1",soft,1);
     break;
    case 2:stars(x,y);asp(x,y,10);break;
    case 3:scene(x,y,"OPSC15_3",0x2ece,0,12,256,216);
           for(int j=-h/2;j<h/2;j+=2)for(int i=-w/2;i<w/2;i++){
            U& c=surface[(y+j)*CW+x+i];c=shade(c,145);
           }break;
   }break;
  case 9:
   stars(x,y);
   switch(row){
    case 0:asp(x,y,5);player().tile(x,y-26,90);player().tile(x,y+26,90);break;
    case 1:{
     static const Bank town("CTY_PCGS","CTY_SCL");
     for(int i=0;i<7;i++)town.tile(x-48+32*(i<4?i:i-3),y+(i<4?-16:16),64+i,2,14);
     break;
    }
    case 2:{
     static const Bank aster("SEN_PCGS","SEN_SCL");
     for(int i=-1;i<=1;i++)aster.tile(x-26+abs(i)*49,y+25*i,59,2,10);
     break;
    }
    case 3:scene(x,y,"OPSC09_1",0x270e,-38,-15,337,285);break;
   }break;
 }
}
void card(int x,int y,int chapter,int row){
 // Cache only the small composited cards. Browsing never ticks the game.
 static std::vector<U> cache[std::size(book)][4];
 auto& art=cache[chapter][row];
 if(art.empty()){
  grid(x,y,w,h);
  illustrate(x+w/2,y+h/2,chapter,row);
  art.resize(w*h);
  for(int j=0;j<h;j++)std::copy_n(surface+(y+j)*CW+x,w,art.data()+j*w);
 }else for(int j=0;j<h;j++)std::copy_n(art.data()+j*w,w,surface+(y+j)*CW+x);
}
}
