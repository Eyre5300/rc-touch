#pragma once
#include "control.h"
#include <algorithm>
#include <stdio.h>

namespace rc {
constexpr unsigned ACTION_SLOTS=16, TASK_SLOTS=16, CLOUD_SLOTS=16;
constexpr uint32_t EARLIEST_TIME=1735689600u, LATEST_TIME=4102444800u;
enum class Schedule : uint8_t { Once, Daily, Weekly, Interval };
struct SavedAction { uint32_t id=0; char name[65]{}, command[257]{}; };
struct SavedTask {
  uint32_t id=0, actionId=0, start=0, interval=60, secondsOfDay=0, lastDue=0;
  uint32_t jitter=0;
  Schedule kind=Schedule::Once;
  uint8_t weekdays=127, enabled=0;
  char name[65]{};
};
struct AutomationData {
  SavedAction actions[ACTION_SLOTS];
  SavedTask tasks[TASK_SLOTS];
  char cloudCommands[CLOUD_SLOTS][257]{};
  uint32_t cloudLastDue[CLOUD_SLOTS]{};
  char cloudPassword[65]{};
};
inline uint32_t crc32(const void* ptr,size_t n,uint32_t crc=0xffffffffu) {
  const auto* p=static_cast<const uint8_t*>(ptr);
  while(n--) {crc^=*p++;for(unsigned i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u&uint32_t(-int32_t(crc&1)));}
  return crc;
}
inline bool textFits(const char* s,size_t cap) {return memchr(s,0,cap)!=nullptr;}
inline bool validTask(const SavedTask& t) {
  return t.id && t.actionId && textFits(t.name,sizeof(t.name)) && t.name[0]
      && t.start>=EARLIEST_TIME && t.start<LATEST_TIME && t.secondsOfDay<86400
      && t.jitter<=86400 && uint8_t(t.kind)<=uint8_t(Schedule::Interval)
      && t.enabled<=1 && t.weekdays<=127
      && ((t.kind!=Schedule::Weekly && t.kind!=Schedule::Daily) || t.weekdays || !t.enabled)
      && (t.kind!=Schedule::Interval || (t.interval>=60 && t.interval<=31536000 && t.jitter<t.interval));
}
inline int findAction(const AutomationData& d,uint32_t id) {
  for(unsigned i=0;i<ACTION_SLOTS;i++)if(id && d.actions[i].id==id)return i;
  return -1;
}
inline bool validData(const AutomationData& d) {
  Program p;
  for(unsigned i=0;i<ACTION_SLOTS;i++)if(d.actions[i].id) {
    const auto& a=d.actions[i];
    if(!textFits(a.name,sizeof(a.name)) || !a.name[0] || !textFits(a.command,sizeof(a.command)) || parse(a.command,p) || p.stop)return false;
    for(unsigned j=0;j<i;j++)if(d.actions[j].id==a.id)return false;
  }
  for(unsigned i=0;i<TASK_SLOTS;i++)if(d.tasks[i].id) {
    if(!validTask(d.tasks[i]) || findAction(d,d.tasks[i].actionId)<0)return false;
    for(unsigned j=0;j<i;j++)if(d.tasks[j].id==d.tasks[i].id)return false;
  }
  for(const auto& c:d.cloudCommands)if(!textFits(c,sizeof(c)))return false;
  return textFits(d.cloudPassword,sizeof(d.cloudPassword));
}
// First scheduled occurrence strictly after `after`, in Asia/Shanghai (UTC+8).
inline uint32_t nextOccurrence(const SavedTask& t,uint32_t after) {
  if(!t.enabled || !validTask(t))return 0;
  if(t.kind==Schedule::Once)return t.start>after?t.start:0;
  if(t.kind==Schedule::Interval) {
    uint64_t candidate=t.start;
    if(candidate<=after)candidate+=((uint64_t(after)-candidate)/t.interval+1)*t.interval;
    return candidate<LATEST_TIME?uint32_t(candidate):0;
  }
  uint64_t begin=std::max(uint64_t(after)+1,uint64_t(t.start));
  uint64_t day=(begin+28800)/86400;
  for(unsigned n=0;n<8;n++,day++) {
    uint64_t candidate=day*86400+t.secondsOfDay-28800;
    unsigned weekday=(day+4)%7; // 1970-01-01 was Thursday; bit zero = Sunday.
    if(candidate>=begin && candidate<LATEST_TIME &&
       (t.weekdays&(1u<<weekday)))return uint32_t(candidate);
  }
  return 0;
}
inline uint32_t jitterFor(const SavedTask& t,uint32_t due) {
  uint32_t words[]={t.id,due};return t.jitter?crc32(words,sizeof(words))%(uint32_t(t.jitter)+1):0;
}
struct TaskCursor {
  uint32_t armedAt=0, next=0;
  void arm(const SavedTask& t,uint32_t now) {
    armedAt=now;next=nextOccurrence(t,std::max(t.lastDue,now?now-1:0));
  }
  // Skip missed occurrences; never compress an outage into a burst of clicks.
  bool due(SavedTask& t,uint32_t now) {
    if(!armedAt)arm(t,now);
    if(!next)return false;
    uint64_t fire=uint64_t(next)+jitterFor(t,next);
    if(now<fire)return false;
    if(uint64_t(now)-fire>60) {
      t.lastDue=std::max(t.lastDue,next);next=nextOccurrence(t,std::max(t.lastDue,now));return false;
    }
    return true;
  }
  void consumed(SavedTask& t) {t.lastDue=std::max(t.lastDue,next);next=nextOccurrence(t,t.lastDue);}
};

// The vendor's cmd0..cmd15 schedule envelope, separate from the LAN command grammar.
inline const char* parseCloudTask(const char* raw,unsigned slot,SavedTask& out,char* cmd,size_t cap) {
  if(slot>=CLOUD_SLOTS || strlen(raw)>256)return "invalid_cloud_slot";
  char copy[257];strcpy(copy,raw);char* f[9]{};f[0]=copy;unsigned count=1;
  for(char* p=copy;*p;p++)if(*p=='_'){*p=0;if(count>=9)return "invalid_cloud_schedule";f[count++]=p+1;}
  if(count!=9)return "invalid_cloud_schedule";
  uint32_t position,start,repeats;
  if(!number(f[0],f[0]+strlen(f[0]),10,15,position) || position!=slot ||
     (strcmp(f[1],"T") && strcmp(f[1],"F")) ||
     !number(f[2],f[2]+strlen(f[2]),10,LATEST_TIME-1,start) || start<EARLIEST_TIME ||
     !number(f[8],f[8]+strlen(f[8]),10,65535,repeats) || !repeats)return "invalid_cloud_schedule";
  out=SavedTask{};out.id=0xc1000000u+slot;out.actionId=out.id;out.start=start;
  out.enabled=!strcmp(f[1],"T");out.secondsOfDay=(uint64_t(start)+28800)%86400;
  out.jitter=!strcmp(f[6],"R")?300:0;
  out.kind=!strcmp(f[4],"ONCE")?Schedule::Once:Schedule::Weekly;
  out.weekdays=0;
  if(out.kind==Schedule::Weekly && strcmp(f[4],"NULL"))for(const char* p=f[4];*p;p++) {
    if(*p>='0' && *p<='6')out.weekdays|=1u<<(*p-'0');
    else if(*p!=',' && *p!='-')return "invalid_cloud_weekdays";
  }
  snprintf(out.name,sizeof(out.name),"原厂任务 %u",slot);
  int n=snprintf(cmd,cap,"NOW_%s_%lu",f[5],(unsigned long)repeats);
  if(n<0 || size_t(n)>=cap)return "cloud_command_too_long";
  Program p;if(parse(cmd,p) || p.stop || !validTask(out))return "invalid_cloud_schedule";
  return nullptr;
}
} // namespace rc
