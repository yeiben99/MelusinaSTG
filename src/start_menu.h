#pragma once
// Included inside extras. A preview has no effect on a pending Continue.
enum Preset {Original,Enhanced,Relaxed};
Preset chosen=Enhanced,active=Enhanced;
struct Profile {View name; U accent; int chapter,row;};
constexpr Profile profiles[]={
 {"ORIGINAL",orange,0,0},{"ENHANCED",cyan,0,2},{"RELAXED",0x82e2a1,9,3}
};
bool rewindEnabled(){return active!=Original;}
void startPreset(){
 active=chosen;
 bool assisted=active!=Original;
 setGameSide(assisted?GameSide::Left:GameSide::Off);
 hudMode=assisted?2:0;mapZoom=4;
 crt::scan=crt::mask=crt::curve=1;crt::strength=55;
 backgroundOpacity=assisted?75:100;
 guide::quickAdvance=false;guide::enabled=alerts::enabled=assisted;
 flight::focusMove=flight::optionSelect=assisted;
 collision::small=assisted;
 collision::show=active==Relaxed?collision::Filled:collision::Off;
 cheats::infinite=cheats::weapons=active==Relaxed;
 cheats::invincible=cheats::power=false;cheats::speed=4;
}
// Composite the complete menu in the native font and palette before CRT
// filtering. Keep the copyright on a fixed baseline even with Continue.
// The score labels are seven-line gradient badges in the original text
// plane. Only replace them when their top and bottom rails are visible.
void scoreBadges(bool menu){
 if(!lang::index||width!=256||height!=256)return;
 int x=menu?25:9,y=menu?1:3;
 for(int u:{x,x+104}){
  U first=pixels[y*256+u];
  if(!first||pixels[(y+3)*256+u]==first)return;
  for(int j:{0,6})for(int i=0;i<28;i++)if(pixels[(y+j)*256+u+i]!=first)return;
 }
 lang::expand(pixels,width,height);
 for(int u:{x,x+104}){
  int left=2*u,top=2*y;
  U ink=pixels[(top+2)*512+left+4];
  for(int i=0;i<14;i++)std::fill_n(pixels+(top+i)*512+left,56,pixels[(top+i)*512+left]);
  lang::paint(lang::get(u==x?"SCORE SHORT":"HI-SC"),left+1,top+1,54,12,[&](int i,int j){pixels[j*512+i]=ink;},true,16);
 }
}
void drawTitleRow(){
 if(!title()){
  if(gameplay()&&!outsideHud())scoreBadges(false);
  return;
 }
 if(width!=256||height!=256)return;
 std::fill(pixels+128*width,pixels+height*width,0u);
 const U red=rgb(rw(0xe82204)),white=rgb(rw(0xe8220e));
 auto print=[](int x,int y,View text,U color){
  if(lang::index&&text.size()>1&&text!="COPYRIGHT 1990 EXACT"){
   bool preset=x>115;
   int w=preset?int(text.size())*8:text=="GAME START"?83:text=="LANGUAGE"?77:198;
   lang::paint(lang::dynamic(text),x,y-2,w,12,
     [&](int i,int j){pixels[j*width+i]=color;},preset,16);
   return;
  }
  for(char c:text){
   for(int j=0;j<8;j++)for(int i=0;i<8;i++)
    if(glyph(c,i,j))pixels[(y+j)*width+x+i]=color;
   x+=8;
  }
 };
 int cont=rw(0x75b78),selection=rw(0x3fd9e);
 int y=cont?134:142;
 bool start=focused==Stock&&selection==0;
 auto name=profiles[chosen].name;
 int x=172-int(name.size())*4;
 U color=start?red:white;
 print(32,y,"GAME START",color);
 print(x-8,y,"(",color);print(x,y,name,color);print(x+8*int(name.size()),y,")",color);
 if(start)for(int j=0;j<4;j++)for(int k=-j;k<=j;k++){
  pixels[(y+3+k)*width+119+j]=red;
  pixels[(y+3+k)*width+224-j]=red;
 }
 y+=16;print(32,y,"EXTRA MODES",focused==ExtraModes?red:white);
 if(cont){
  char text[24];snprintf(text,sizeof text,"CONTINUE %d",cont);
  y+=16;print(32,y,text,focused==Stock&&selection==1?red:white);
 }
 print(32,y+16,"CONFIGURATION",focused==Stock&&selection==2?red:white);
 print(32,y+32,"EXTRAS",focused==Library?red:white);
 int line=cont?212:206;
 U tint=focused==Language?red:white;
 print(32,line,"LANGUAGE",tint);
 lang::paint(lang::catalogs[lang::index].title,119,line-2,106,12,[&](int i,int j){pixels[j*width+i]=tint;},true,16);
 for(int j=0;j<4;j++)for(int k=-j;k<=j;k++){
  pixels[(line+3+k)*width+112+j]=tint;
  pixels[(line+3+k)*width+231-j]=tint;
 }
 bool band=audio.music.available();
 if(band){
  int row=line+16;
  const auto& keys=guide::padPrompts?names():devices[Keys];
  auto put=[](int i,int j){pixels[j*width+i]=0x8eebed;};
  auto cap=[&](int left,View key){
   for(int j=0;j<12;j++)for(int i=0;i<22;i++)
    pixels[(row-2+j)*width+left+i]=(i==0||j==0||i==21||j==11)?0x638d9e:0x102433;
   lang::paint(key,left+2,row-2,18,12,put,true,16);
  };
  lang::paint(lang::get("SOUNDTRACK"),32,row-2,80,12,put,false,16);
  cap(118,keys.lb);cap(213,keys.rb);
  lang::paint(audio.music.enabled?"BIG BAND":"X68000",141,row-2,71,12,put,true,16);
 }
 print(48,band?line+31:232,"COPYRIGHT 1990 EXACT",rgb(rw(0xe8220c)));
 scoreBadges(true);
}
void presetPanel(){
 // EXTRAS is a PC row and can share either adjacent native cursor value.
 if(focused==Language||focused==Library||(focused==Stock&&rw(0x3fd9e)==2))return;
 const auto& p=profiles[chosen];
 bool more=focused==ExtraModes,assisted=chosen!=Original;
 U accent=more?0x9ab8ff:p.accent;
 constexpr int sx=952,sy=12;
 ox=sx;oy=sy;titleLogo();
 box(0,header,PW,GH-header,0x0b1927);outline(0,header,PW,GH-header,edge);
 box(18,103,5,16,accent);
 words(32,103,more?"EXTRA MODES":"GAME START",accent,2,-2);
 if(wink&&!more)words(242,103,"WINK",orange,2,-2);
 words(18,133,more?"CHALLENGES":p.name,ink,3,-1);
 // The manual and the title share the decoded disk artwork.
 constexpr int w=manualArt::w,h=manualArt::h;
 constexpr int left=sx+(PW-w*2)/2,top=sy+178;
 ox=oy=0;
 if(more)manualArt::bigeye(left,top);
 else manualArt::card(left,top,p.chapter,p.row);
 for(int y=h-1;y>=0;y--)for(int x=w-1;x>=0;x--)
  box(left+2*x,top+2*y,2,2,surface[(top+y)*CW+left+x]);
 outline(left-1,top-1,w*2+2,h*2+2,edge);
 ox=sx;oy=sy;
 if(more){
  int y=390;
  for(View name:{"BOSS RUSH","1CC","RANKINGS"}){
   box(18,y-14,280,1,edge);words(22,y,name,ink,2,-2);y+=65;
  }
  panelKey(18,613,96,names().a);words(135,618,"OPEN",accent,2,-2);
 }else{
  int y=374;
  auto row=[&](View name,View value){
   if(lang::index){
    auto s=lang::get(value);int w=std::min(94,lang::units(s)*2);
    lang::paint(lang::get(name),18,y-4,267-w,24,[&](int i,int j){px(i,j,sub);});
    lang::paint(s,298-w,y-4,w,24,[&](int i,int j){px(i,j,value=="OFF"?sub:accent);});
   }else{
    words(18,y,name,sub,2,-2);
    words(298-14*int(value.size()),y,value,value=="OFF"?sub:accent,2,-2);
   }
   y+=25;
  };
  row("HUD",assisted?"OUT EX":"IN");
  row("STAGE RADAR",assisted?"16X":"OFF");
  row("BACKGROUND",assisted?"75%":"100%");
  auto divider=[&](){box(18,y-1,280,1,edge);y+=8;};
  divider();
  for(View name:{"PICKUP GUIDE","ENTRY WARNINGS","SMALL HITBOX","FOCUS MOVE","OPTION SELECT","REWIND"})
   row(name,assisted?"ON":"OFF");
  row("HITBOX VIEW",chosen==Relaxed?"FILLED":"OFF");
  divider();
  row("INFINITE LIVES",chosen==Relaxed?"ON":"OFF");
  row("ALL WEAPONS",chosen==Relaxed?"ON":"OFF");
 }
 ox=oy=0;
}
