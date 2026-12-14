#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
inline void yield(){}
enum {SeekSet=0};
struct FakeDisk {
  std::map<std::string,std::shared_ptr<std::vector<uint8_t>>> files;
  bool mounted=true,erased=true,renameFail=false;
  long writeLimit=-1;
  unsigned formats=0;
} fakeDisk;
struct FakeFile {
  std::shared_ptr<std::vector<uint8_t>> bytes;size_t pos=0;
  explicit operator bool()const{return bool(bytes);}
  size_t size()const{return bytes?bytes->size():0;}
  int available()const{return bytes&&pos<bytes->size()?int(bytes->size()-pos):0;}
  size_t read(uint8_t* p,size_t n){if(!bytes)return 0;n=std::min(n,bytes->size()-std::min(pos,bytes->size()));memcpy(p,bytes->data()+pos,n);pos+=n;return n;}
  size_t write(const uint8_t* p,size_t n){if(!bytes)return 0;if(fakeDisk.writeLimit>=0){n=std::min(n,size_t(fakeDisk.writeLimit));fakeDisk.writeLimit-=n;}bytes->resize(std::max(bytes->size(),pos+n));memcpy(bytes->data()+pos,p,n);pos+=n;return n;}
  bool seek(size_t p,int){if(!bytes||p>bytes->size())return false;pos=p;return true;}
  void flush(){} void close(){bytes.reset();}
};
struct LittleFSConfig {LittleFSConfig& setAutoFormat(bool){return *this;}};
struct FakeFS {
  void setConfig(LittleFSConfig){}bool begin(){return fakeDisk.mounted;}void end(){}
  bool format(){fakeDisk.files.clear();fakeDisk.mounted=true;++fakeDisk.formats;return true;}
  bool exists(const char* p){return fakeDisk.files.count(p);}
  bool remove(const char* p){return fakeDisk.files.erase(p)>0;}
  bool rename(const char* a,const char* b){if(fakeDisk.renameFail||!exists(a))return false;fakeDisk.files[b]=fakeDisk.files[a];fakeDisk.files.erase(a);return true;}
  FakeFile open(const char* p,const char* mode){if(*mode=='r'&&!exists(p))return {};if(*mode=='w'||!exists(p))fakeDisk.files[p]=std::make_shared<std::vector<uint8_t>>();return {fakeDisk.files[p],*mode=='a'?fakeDisk.files[p]->size():0};}
} LittleFS;
struct FakeESP {bool flashRead(uint32_t,uint32_t* p,size_t n){memset(p,fakeDisk.erased?255:0,n);return true;}} ESP;
