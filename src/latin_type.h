#pragma once
// Included inside lang. Use the same two sources as the English title and
// developer notes. Keep the font from the user's data out of the catalogs.
struct LatinGlyph { B ui[12]{},book[16]{}; };
std::unordered_map<U,LatinGlyph> alphabet;
void initLatin(const std::vector<B>& font,const std::vector<B>& letters){
 if(!alphabet.empty())return;
 if(font.size()<32+96*32||letters.size()<512)return;
 for(int c=32;c<127;c++){
  auto& shape=alphabet[c];
  auto base=c>='a'&&c<='z'?c-32:c;
  auto p=font.data()+32+32*base;
  for(int j=0;j<8;j++)shape.ui[j+2]=p[j]|p[8+j]|p[16+j]|p[24+j];
  int offset=(letters[c*4+1]<<16|letters[c*4+2]<<8|letters[c*4+3])-0x200000;
  if(offset>=0&&offset+16<=int(letters.size()))memcpy(shape.book,letters.data()+offset,16);
 }
 auto patch=[](U c,std::initializer_list<B> rows){
  auto& g=alphabet[c];int j=0;
  for(auto bits:rows){
   g.ui[2+j]=bits;
   if(c>=128)g.book[2*j]=g.book[2*j+1]=bits;
   j++;
  }
 };
 patch(39,{0x18,0x18,0x30});patch(34,{0x66,0x66,0x24});
 patch('&',{0x38,0x6c,0x6c,0x38,0x76,0xdc,0xcc,0x76});
 patch('*',{0,0x18,0x5a,0x3c,0x7e,0x3c,0x5a,0x18});
 patch('<',{0x06,0x0c,0x18,0x30,0x30,0x18,0x0c,0x06});
 patch('>',{0x60,0x30,0x18,0x0c,0x0c,0x18,0x30,0x60});
 patch(U'«',{0,0x12,0x36,0x6c,0x6c,0x36,0x12,0});
 patch(U'»',{0,0x48,0x6c,0x36,0x36,0x6c,0x48,0});
 patch(U'Œ',{0x7e,0xd0,0xd0,0xde,0xd0,0xd0,0xd0,0x7e});
 patch(U'œ',{0,0,0x6c,0x92,0x9e,0x90,0x92,0x6c});
 patch(U'ß',{0x38,0x6c,0x6c,0x78,0x6c,0x66,0x66,0x6c});
 patch(U'„',{0,0,0,0,0,0x66,0x66,0x44});
 for(auto [inverted,src]:{std::pair{U'¿','?'},std::pair{U'¡','!'}}){
  auto g=alphabet[src];std::reverse(g.ui,g.ui+12);std::reverse(g.book,g.book+16);
  if(src=='?'){
   auto flip=[](B v){B r=0;for(int j=0;j<8;j++)r=r*2+((v>>j)&1);return r;};
   for(auto& row:g.ui)row=flip(row);
   for(auto& row:g.book)row=flip(row);
  }
  alphabet[inverted]=g;
 }
 auto accents=[](std::u32string_view letters,std::string_view bases,int first,int second){
  for(size_t i=0;i<letters.size();i++){
   auto g=alphabet.at(bases[i]);g.ui[0]=first;g.ui[1]=second;
   bool lower=bases[i]>='a';
   if(!lower){
    // Leave a clear row below the accent without losing the capital's top stroke.
    const auto& base=alphabet.at(bases[i]);
    for(int j=0;j<11;j++){
     g.book[j+3]=0;
     for(int r=j*14/11;r<(j+1)*14/11;r++)g.book[j+3]|=base.book[r];
    }
   }
   if(bases[i]=='i')g.book[2]=g.book[3]=0;
   int top=lower?2:0;
   g.book[top]=first;g.book[top+1]=second;g.book[top+2]=0;
   alphabet[letters[i]]=g;
  }
 };
 accents(U"ÁÉÍÓÚÝáéíóúý","AEIOUYaeiouy",0x0c,0x18);
 accents(U"ÀÈÌÒÙàèìòù","AEIOUaeiou",0x30,0x18);
 accents(U"ÂÊÎÔÛâêîôû","AEIOUaeiou",0x18,0x24);
 accents(U"ÄËÏÖÜäëïöü","AEIOUaeiou",0x66,0);
 accents(U"ÃÑÕãñõ","ANOano",0x34,0x58);
 for(auto c:{U'ç',U'Ç'}){
  auto g=alphabet[c==U'ç'?'c':'C'];g.ui[10]=0x0c;g.ui[11]=0x38;
  g.book[14]=0x08;g.book[15]=0x30;alphabet[c]=g;
 }
}
// UI glyphs have the original 8-row cell, plus two rows for accents on
// each side. Body text uses an 8x16 Latin table with both cases.
template<class Dot>void paintLatin(const LatinGlyph& glyph,int x,int y,int span,int h,bool prose,Dot put){
 int rows=prose?16:12;
 auto bits=prose?glyph.book:glyph.ui;
 // The stock UI places eight-pixel characters on a seven-pixel step.
 int width=span;
 if(!prose&&h%12==0&&span==7*h/12)width=8*h/12;
 for(int j=0;j<h;j++){
  int row=(2*j+1)*rows/(2*h);
  int b=bits[row];
  if(h<rows){
   for(int r=j*rows/h;r<(j+1)*rows/h;++r)b|=bits[r];
  }
  if(!b)continue;
  for(int i=0;i<width;i++){
   int u=(2*i+1)*4/width;
   int first=width<8?i*8/width:u,last=width<8?(i+1)*8/width:u+1;
   if(b&((255u>>first)^(255u>>last)))put(x+i,y+j);
  }
 }
}
