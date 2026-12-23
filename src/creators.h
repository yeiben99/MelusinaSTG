#pragma once
// English excerpts from the four signed notes in disk 0's README.
// The questions are editorial navigation aids, not a reported interview.
namespace creators {
struct Entry{View question,excerpt;};
struct Author{View name,role;int chapter,row;Entry notes[4];};
constexpr Author authors[]={
 {"OHIRA","PLANNING",0,2,{
  {"HOW DID A PROJECT START AT EXACT?",
   "At our studio we start by picking the genre, say a shooter or an RPG. Then we come up with a story. After about ten rejections we have a final draft."},
  {"HOW FINAL WAS THAT DRAFT?",
   "It's only final for the time being, of course. By the time development is over it's changed beyond recognition."},
  {"WHAT SURVIVED FROM THE FIRST VERSION OF NAIOUS?",
   "We changed things so many times on this one that I think the only two ideas left from the beginning were \"you fly toward Earth\" and \"Naious is an environmental management computer.\""},
  {"WHAT ELSE FELL TO THE PLANNER?",
   "I'm busy shopping for supplies, mostly food, cleaning, washing dishes, making tea, and nodding off. This time I even did a bit of design work. Basically, you can think of the planner as the person who runs all the errands."}
 }},
 {"SAEGUSA","ART AND SOUND",0,0,{
  {"HOW LONG DID THE SOUNDTRACK TAKE?",
   "I wrote the whole score in about a month. That's a tune a day! In that same month I had to finish everything else involving sound, from the effects to the samples."},
  {"WHERE DID THE SAMPLES COME FROM?",
   "For the samples I made the basic sounds on an M1 keyboard and an S-330 sampler, played around with an FX-500 effects unit, and recorded them."},
  {"WHY SO FEW DRUM SOUNDS?",
   "Disk space and memory meant we had very few drums this time. Next time I want great big orchestral hits and drums pounding away. You've never heard anything as lonely as a drum solo with so few drums."},
  {"WHAT SHOULD LISTENERS PAY ATTENTION TO?",
   "There are some odd tricks in there, such as sounds spreading from the center out to both sides. If you like MML, you might enjoy working out what's going on."}
 }},
 {"TOYODA","3D AND DESIGN",9,1,{
  {"WHAT MADE THE 3D SCENES SO DEMANDING?",
   "I mainly worked on the 3D scenes. The speed of the X68000 nearly drove me to tears. It's probably very fast compared with older computers, but the sheer number of calculations in 3D really adds up."},
  {"WHERE DOES THAT WORK STAND OUT?",
   "Stage 6 is the big showcase for the 3D scenes, so do try to get that far. Polygons next, I suppose..."},
  {"WHAT SHOULD PLAYERS WATCH FOR IN THE ASTER?",
   "Watch the enemies in stage 2. Some of them do things you won't have seen very often. They play catch with a laser, work in pairs to fire electrical discharges, and even launch missiles from behind walls."},
  {"HOW DID THE ENEMIES COORDINATE THEIR ATTACKS?",
   "All these characters exist because our planner insisted. They communicate with each other, check a whole list of conditions, and change their behavior on the spot. Great big tears rolled out of my great big eyes as I programmed them."}
 }},
 {"YAMAMOTO","MAIN PROGRAM",0,3,{
  {"WHEN DID YOU WRITE THESE NOTES?",
   "We've just finished the preliminary master and are testing it, or rather tormenting it, in all sorts of ways. There don't seem to be any fatal bugs. What a relief."},
  {"WHY DOES THE GAME SLOW DOWN IN SUBSPACE?",
   "It was a constant battle for speed. Those raster effects! You wouldn't believe how expensive they are. At first it was painful to watch. I think we've managed to reach a playable speed, though it still slows down in subspace."},
  {"WHAT TOOK MORE WORK THAN THE RASTER EFFECTS?",
   "I'm a little disappointed that the raster effects seem to have overshadowed things like the five layers of scrolling and the vertical scrolling across two screens. Those were actually more trouble."},
  {"WHERE CAN PLAYERS SEE THE RASTER EFFECTS?",
   "By the way, we use raster effects in every stage except the first. Can you spot where we use them in stage 6?"}
 }}
};
constexpr int top=198,bottom=632,span=bottom-top,lineHeight=36;
struct Line{int y;View content;U color;};
struct Article{
 std::vector<Line> lines;
 int starts[std::size(authors)]{},limit=0;
 Article(){
  int y=0,index=0;
  for(auto& a:authors){
   starts[index++]=y;
   lines.push_back({y,a.name,cyan});y+=48;
   for(auto& e:a.notes){
    if(lang::index){
     for(auto line:lang::wrap(lang::get(e.question),lang::asian()?406:348)){lines.push_back({y,line,orange});y+=28;}
     for(auto line:lang::wrap(lang::get(e.excerpt),lang::asian()?406:306)){lines.push_back({y,line,ink});y+=lineHeight;}
     y+=26;continue;
    }
    lines.push_back({y,e.question,orange});y+=28;
    auto s=e.excerpt;
    while(!s.empty()){
     auto n=s.size()>51?s.rfind(' ',51):s.size();
     if(n==View::npos)n=51;
     lines.push_back({y,s.substr(0,n),ink});y+=lineHeight;
     s.remove_prefix(n);
     if(!s.empty()&&s.front()==' ')s.remove_prefix(1);
    }
    y+=26;
   }
   y+=18;
  }
  limit=std::max(0,y-44-span);
 }
};
const Article& article(){
 static std::unique_ptr<Article> docs[lang::count];
 auto& doc=docs[lang::index];if(!doc)doc=std::make_unique<Article>();
 return *doc;
}
int scroll=0,held=0;
int author(){
 auto& a=article().starts;
 return int(std::upper_bound(std::begin(a),std::end(a),scroll)-std::begin(a))-1;
}
void move(int delta){scroll=std::clamp(scroll+delta,0,article().limit);}
void navigate(int pressed){
 auto& doc=article();
 if(pressed&12){
  int i=std::clamp(author()+(pressed&4?-1:1),0,int(std::size(authors))-1);
  scroll=doc.starts[i];held=0;return;
 }
 int d=pressed&3?pressed&3:buttons&3;
 if(!d||d==3){held=0;return;}
 if(pressed&3)held=0;
 int amount=held==0?lineHeight:held<10?0:held<48?4:8;
 held=std::min(held+1,48);
 move(d==1?-amount:amount);
}
// Body type uses the 8x16 Latin table, including lowercase. Clip
// every scanline to the article so the text can move a pixel at a time.
void body(int x,int y,View s){
 static const auto& f=files[0].at("LATIN");
 for(unsigned char c:s){
  int p=4*c;
  int off=(f[p+1]<<16|f[p+2]<<8|f[p+3])-0x200000;
  for(int j=0;j<16;j++){
   int a=std::max(top,y+2*j),b=std::min(bottom,y+2*j+2);
   if(a>=b)continue;
   B bits=f.at(off+j);
   for(int i=0;i<8;i++)if(bits&(128>>i))box(x+2*i,a,2,b-a,ink);
  }
  x+=16;
 }
}
void paint(){
 const auto& doc=article();
 int who=author();
 box(44,122,292,510,plate);
 label(66,144,"THE EXACT TEAM",cyan);
 for(int i=0;i<int(std::size(authors));i++){
  int y=187+48*i;
  if(i==who){box(44,y-12,292,40,rail);box(44,y-12,5,40,cyan);}
  char number[8];snprintf(number,sizeof number,"%02d",i+1);
  label(66,y,number,i==who?orange:sub);
  label(111,y,authors[i].name,i==who?ink:soft);
 }
 box(66,382,248,1,edge);
 auto& a=authors[who];
 manualArt::card(118,404,a.chapter,a.row);
 mid(190,519,a.role,cyan);
 mid(190,568,"DISK 0  /  1990",sub);
 mid(190,595,"README.DOC",ink);
 label(370,130,"DEVELOPER NOTES",cyan);
 label(370,160,"EDITORIAL QUESTIONS WITH TRANSLATED EXCERPTS FROM EXACT",soft);
 box(370,185,842,1,edge);
 for(auto& line:doc.lines){
  int y=top+line.y-scroll;
  if(y+32<=top||y>=bottom)continue;
  if(lang::index){
   bool bodyText=line.color==ink;
   lang::paint(line.content,380,y,824,line.color==cyan?36:bodyText&&!lang::asian()?32:24,[&](int i,int j){if(j>=top&&j<bottom)px(i,j,line.color);},false,0,bodyText);
   continue;
  }
  if(line.color==ink){body(380,y,line.content);continue;}
  int scale=line.color==cyan?3:2;
  int x=380;
  for(unsigned char c:line.content){
   for(int j=0;j<8;j++){
    int a=std::max(top,y+j*scale),b=std::min(bottom,y+(j+1)*scale);
    if(b>a)for(int i=0;i<8;i++)if(glyph(c,i,j))box(x+i*scale,a,scale,b-a,line.color);
   }
   x+=7*scale;
  }
 }
 int thumb=std::max(22,span*span/(doc.limit+span));
 box(1228,top,6,span,rail);
 box(1227,top+scroll*(span-thumb)/std::max(1,doc.limit),8,thumb,cyan);
 panelKey(46,665,110,device==Keys?"ARROWS":"D-PAD");
 label(170,670,"UP / DOWN  SCROLL",ink);
 label(461,670,"LEFT / RIGHT  AUTHOR",soft);
}
}
