#pragma once
#include <LittleFS.h>
#include <flash_hal.h>
#include "automation.h"

// Two CRC-checked snapshots plus a small execution journal. Filesystem writes
// happen only with all outputs idle, never in the output timer callback.
// Snapshot v1 used a 16-bit delay; migrate each task without a second 11 KiB copy.
struct LegacySavedTask {
  uint32_t id=0,actionId=0,start=0,interval=60,secondsOfDay=0,lastDue=0;
  uint16_t jitter=0;rc::Schedule kind=rc::Schedule::Once;
  uint8_t weekdays=127,enabled=0;char name[65]{};
};
static_assert(sizeof(LegacySavedTask)==sizeof(rc::SavedTask),"Snapshot task layout size changed");
class AutomationStore {
 public:
  rc::AutomationData data;
  uint32_t revision=0;
  bool ready=false;
  const char* problem="not_mounted";
  struct Header { uint32_t magic, schema, size, revision, crc; };
  struct Claim { uint32_t magic, id, due, crc; };
  bool begin() {
    LittleFS.setConfig(LittleFSConfig().setAutoFormat(false));
    if(!LittleFS.begin()) {
      // Initialize a genuinely erased partition only. Never format corrupted data.
      uint32_t block[64];bool erased=true;
      for(uint32_t offset=FS_PHYS_ADDR;offset<FS_PHYS_ADDR+FS_PHYS_SIZE;offset+=sizeof(block)) {
        if(!ESP.flashRead(offset,block,sizeof(block))) {erased=false;break;}
        for(auto word:block)if(word!=0xffffffffu){erased=false;break;}
        if(!erased)break;
        yield();
      }
      if(!erased || !LittleFS.format() || !LittleFS.begin()) {problem="storage_mount_failed";return false;}
    }
    Header a{},b{};bool va=inspect("/auto-a",a),vb=inspect("/auto-b",b);
    if(va || vb) {
      const char* path=vb && (!va || b.revision>a.revision)?"/auto-b":"/auto-a";
      Header h{};auto file=LittleFS.open(path,"r");file.read((uint8_t*)&h,sizeof(h));
      if(!readModel(file,h.schema) || !rc::validData(data)){problem="invalid_saved_data";return false;}
      revision=h.revision;
    } else if(LittleFS.exists("/auto-a") || LittleFS.exists("/auto-b")) {problem="storage_crc_failed";return false;}
    ready=true;problem="";
    if(!replay())return false;
    return true;
  }
  bool save() {
    if(!ready || !rc::validData(data))return false;
    uint32_t next=revision+1;
    Header h{0x52435441u,2,sizeof(data),next,0};
    h.crc=rc::crc32(&data,sizeof(data),rc::crc32(&h,sizeof(h)-4));
    auto f=LittleFS.open("/auto-new","w");
    if(!f || f.write((uint8_t*)&h,sizeof(h))!=sizeof(h) || f.write((uint8_t*)&data,sizeof(data))!=sizeof(data)) {problem="storage_write_failed";return false;}
    f.flush();f.close();Header check{};
    if(!inspect("/auto-new",check) || check.revision!=next) {problem="storage_verify_failed";return false;}
    const char* target=(next&1)?"/auto-a":"/auto-b";
    if(!LittleFS.rename("/auto-new",target)) {problem="storage_commit_failed";return false;}
    revision=next;problem="";return true;
  }
  // A power schedule uses an ordinary action in the same snapshot. Saving
  // never operates the hardware and the two records commit or fail together.
  const char* saveTaskChange(unsigned index,rc::SavedTask task,char power) {
    if(index>=rc::TASK_SLOTS)return "task_limit_16";
    int added=-1;
    if(power) {
      if(!task.id || task.actionId || (power!='P' && power!='Q'))return "invalid_power_task";
      const char* cmd=power=='Q'?"NOW_0Q01_1":"NOW_0P01_1";
      const char* name=power=='Q'?"USB-A 通电":"USB-A 断电";
      int available=-1;
      for(unsigned i=0;i<rc::ACTION_SLOTS;++i) {
        const auto& a=data.actions[i];
        if(!a.id){if(available<0)available=i;continue;}
        if(!strcmp(a.name,name) && !strcmp(a.command,cmd)){task.actionId=a.id;break;}
      }
      if(!task.actionId) {
        if(available<0)return "action_limit_16";
        uint32_t id=0x7fffffffu;
        while(rc::findAction(data,id)>=0)--id;
        auto& a=data.actions[available];
        a.id=task.actionId=id;
        strcpy(a.name,name);strcpy(a.command,cmd);
        added=available;
      }
    }
    if(task.id && (!rc::validTask(task) || rc::findAction(data,task.actionId)<0)) {
      if(added>=0)data.actions[added]={};
      return "invalid_schedule_or_missing_action";
    }
    const auto old=data.tasks[index];
    data.tasks[index]=task;
    if(save())return nullptr;
    data.tasks[index]=old;
    if(added>=0)data.actions[added]={};
    return problem && *problem?problem:"storage_write_failed";
  }
  bool claim(uint32_t id,uint32_t due) {
    if(!ready)return false;
    auto old=LittleFS.open("/auto-log","r");size_t length=old?old.size():0;old.close();
    if(length>8192) {
      // Both fallback snapshots must contain the journal high-water marks before
      // deleting it; otherwise falling back after corruption could replay a task.
      if(!save() || !save() || !LittleFS.remove("/auto-log")) {problem="journal_compaction_failed";return false;}
      length=0;
    }
    Claim c{0x434c4149u,id,due,0};c.crc=rc::crc32(&c,sizeof(c)-4);
    auto f=LittleFS.open("/auto-log","a");
    if(!f || f.write((uint8_t*)&c,sizeof(c))!=sizeof(c)) {problem="journal_write_failed";ready=false;return false;}
    f.flush();f.close();Claim check{};f=LittleFS.open("/auto-log","r");
    if(!f || !f.seek(length,SeekSet) || f.read((uint8_t*)&check,sizeof(check))!=sizeof(check) || memcmp(&c,&check,sizeof(c))) {problem="journal_verify_failed";ready=false;return false;}
    applyClaim(c);return true;
  }
 private:
  template<class FileType> bool readModel(FileType& file,uint32_t schema) {
    if(schema==2)return file.read((uint8_t*)&data,sizeof(data))==sizeof(data);
    if(file.read((uint8_t*)data.actions,sizeof(data.actions))!=sizeof(data.actions))return false;
    for(auto& t:data.tasks){
      LegacySavedTask old;if(file.read((uint8_t*)&old,sizeof(old))!=sizeof(old))return false;
      t={};t.id=old.id;t.actionId=old.actionId;t.start=old.start;t.interval=old.interval;t.secondsOfDay=old.secondsOfDay;t.lastDue=old.lastDue;
      t.jitter=old.jitter;t.kind=old.kind;t.weekdays=old.kind==rc::Schedule::Daily?127:old.weekdays;t.enabled=old.enabled;memcpy(t.name,old.name,sizeof(t.name));
    }
    return file.read((uint8_t*)data.cloudCommands,sizeof(data.cloudCommands))==sizeof(data.cloudCommands)
      && file.read((uint8_t*)data.cloudLastDue,sizeof(data.cloudLastDue))==sizeof(data.cloudLastDue)
      && file.read((uint8_t*)data.cloudPassword,sizeof(data.cloudPassword))==sizeof(data.cloudPassword);
  }
  bool inspect(const char* path,Header& h) {
    auto f=LittleFS.open(path,"r");
    if(!f || f.size()!=sizeof(Header)+sizeof(data) || f.read((uint8_t*)&h,sizeof(h))!=sizeof(h) || h.magic!=0x52435441u || (h.schema!=1 && h.schema!=2) || h.size!=sizeof(data))return false;
    uint8_t buffer[256];uint32_t crc=rc::crc32(&h,sizeof(h)-4);
    while(f.available()){size_t n=f.read(buffer,sizeof(buffer));if(!n)return false;crc=rc::crc32(buffer,n,crc);yield();}
    return crc==h.crc;
  }
  void applyClaim(const Claim& c) {
    for(auto& t:data.tasks)if(t.id && t.id==c.id)t.lastDue=std::max(t.lastDue,c.due);
    if(c.id>=0xc1000000u && c.id<0xc1000000u+rc::CLOUD_SLOTS) {
      auto& last=data.cloudLastDue[c.id-0xc1000000u];last=std::max(last,c.due);
    }
  }
  bool replay() {
    auto f=LittleFS.open("/auto-log","r");if(!f)return true;
    while(f.available()) {
      Claim c{};
      if(f.read((uint8_t*)&c,sizeof(c))!=sizeof(c) || c.magic!=0x434c4149u || c.crc!=rc::crc32(&c,sizeof(c)-4)) {
        // A torn journal makes the last execution uncertain. Preserve it and
        // inhibit automation, rather than guessing and possibly clicking twice.
        problem="journal_incomplete";ready=false;return false;
      }
      applyClaim(c);
    }
    return true;
  }
};
