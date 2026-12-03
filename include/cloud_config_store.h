#pragma once
#include <LittleFS.h>
#include "cloud_config.h"
#include "automation.h"

class CloudConfigStore {
 public:
  CloudSettings data;
  uint32_t revision=0;
  bool ready=false;
  const char* problem="cloud_storage_unavailable";
  struct Header {uint32_t magic,schema,size,revision,crc;};
  bool begin(uint32_t chip){
    ready=false;revision=0;data={};data.chip=chip;
    LittleFS.setConfig(LittleFSConfig().setAutoFormat(false));
    if(!LittleFS.begin()){problem="cloud_storage_unavailable";return false;}
    Header a{},b{};bool va=inspect("/cloud-a",a,chip),vb=inspect("/cloud-b",b,chip);
    if(va||vb){const char* p=vb&&(!va||b.revision>a.revision)?"/cloud-b":"/cloud-a";Header h{};auto f=LittleFS.open(p,"r");f.read((uint8_t*)&h,sizeof(h));if(f.read((uint8_t*)&data,sizeof(data))!=sizeof(data)){problem="cloud_storage_read_failed";return false;}revision=h.revision;}
    else if(LittleFS.exists("/cloud-a")||LittleFS.exists("/cloud-b")){problem="cloud_storage_invalid";return false;}
    ready=true;problem="";return true;
  }
  bool save(const CloudSettings& next){
    if(!ready||next.chip!=data.chip||!cloudSettingsValid(next))return false;
    Header h{0x52434346u,1,sizeof(next),revision+1,0};h.crc=rc::crc32(&next,sizeof(next),rc::crc32(&h,sizeof(h)-4));
    auto f=LittleFS.open("/cloud-new","w");
    if(!f||f.write((uint8_t*)&h,sizeof(h))!=sizeof(h)||f.write((const uint8_t*)&next,sizeof(next))!=sizeof(next)){problem="cloud_storage_write_failed";return false;}
    f.flush();f.close();Header check{};
    if(!inspect("/cloud-new",check,next.chip)||check.revision!=h.revision){problem="cloud_storage_verify_failed";return false;}
    if(!LittleFS.rename("/cloud-new",h.revision&1?"/cloud-a":"/cloud-b")){problem="cloud_storage_commit_failed";return false;}
    data=next;revision=h.revision;problem="";return true;
  }
 private:
  bool inspect(const char* path,Header& h,uint32_t chip){
    auto f=LittleFS.open(path,"r");if(!f||f.size()!=sizeof(h)+sizeof(data)||f.read((uint8_t*)&h,sizeof(h))!=sizeof(h)||h.magic!=0x52434346u||h.schema!=1||h.size!=sizeof(data))return false;
    CloudSettings candidate;if(f.read((uint8_t*)&candidate,sizeof(candidate))!=sizeof(candidate))return false;
    return candidate.chip==chip&&cloudSettingsValid(candidate)&&h.crc==rc::crc32(&candidate,sizeof(candidate),rc::crc32(&h,sizeof(h)-4));
  }
};
