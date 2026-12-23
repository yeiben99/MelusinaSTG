#pragma once
#include <fstream>
namespace archivePC {
enum Action { None,Demo,Record,Replay };
Action request=None;
int stage=0;
constexpr U capacity=8192;
struct Take { filesystem::path path; int stage; U length; };
vector<Take> takes;
int selected=0;
string status;
constexpr auto folder="Replays";
int seconds(U samples){return (samples*Audio::block+Audio::sampleRate-1)/Audio::sampleRate;}
bool readTake(const filesystem::path& path,Take& take,vector<B>* data=nullptr){
 ifstream f(path,ios::binary|ios::ate);
 auto length=f.tellg();
 if(length<=8||length>8+capacity)return false;
 f.seekg(0);
 char h[8];
 if(!f.read(h,8)||memcmp(h,"NAIJOY1",7)||U(h[7])>=7)return false;
 take={path,h[7],U(length)-8};
 if(data){
  data->resize(take.length);
  if(!f.read((char*)data->data(),take.length))return false;
  for(B b:*data)if(b&~0x6f)return false;
 }
 return true;
}
void scan(){
 takes.clear();
 error_code ec;
 for(filesystem::directory_iterator it(folder,ec),end;!ec&&it!=end;it.increment(ec)){
  if(it->path().extension()!=".njr"||!it->is_regular_file(ec))continue;
  Take t;
  if(readTake(it->path(),t))takes.push_back(t);
 }
 std::sort(takes.begin(),takes.end(),[](auto& a,auto& b){return a.path>b.path;});
 selected=0;
}
bool storeTake(int index,const B* data,U size){
 if(!size||size>capacity||U(index)>=7)return false;
 error_code ec;
 filesystem::create_directories(folder,ec);
 if(ec)return false;
 // Exclusive create keeps earlier takes, even with multiple sessions open.
 char path[80];
 for(int i=1;i<=99999;i++){
  snprintf(path,sizeof path,"Replays/Take-%05d.njr",i);
  if(filesystem::exists(path,ec))continue;
  auto f=fopen(path,"wbx");
  if(!f){if(errno==EEXIST)continue;return false;}
  bool ok=fwrite("NAIJOY1",1,7,f)==7&&fputc(index,f)!=EOF&&fwrite(data,1,size,f)==size;
  if(fclose(f)||!ok){filesystem::remove(path,ec);return false;}
  scan();
  for(size_t j=0;j<takes.size();j++)if(takes[j].path.filename()==filesystem::path(path).filename())selected=int(j);
  return true;
 }
 return false;
}
}
