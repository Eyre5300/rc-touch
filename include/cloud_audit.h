#pragma once
#include <LittleFS.h>
#include "automation.h"

// One atomic file per slot keeps the last 16 completed/cancelled cloud actions.
// Call append only while the output engine is idle; do not write in its timer.
struct CloudAuditEntry {
  uint32_t magic,sequence,time,finished;
  uint16_t loops;
  uint8_t state,source;
  char command[257];
  uint32_t crc;
};
class CloudAuditLog {
 public:
  static constexpr unsigned SLOTS=16;
  uint32_t nextSequence=1;
  bool ready=false;
  void begin(bool mounted) {
    ready=mounted;nextSequence=1;if(!ready)return;
    CloudAuditEntry e;
    for(unsigned slot=0;slot<SLOTS;slot++)if(readSlot(slot,e))nextSequence=std::max(nextSequence,e.sequence+1);
  }
  bool latest(unsigned offset,CloudAuditEntry& e) {
    if(!ready || offset>=SLOTS || offset>=nextSequence-1)return false;
    uint32_t sequence=nextSequence-1-offset;
    return readSlot(sequence%SLOTS,e) && e.sequence==sequence;
  }
  bool append(const char* command,uint8_t source,uint8_t state,uint32_t time,uint32_t finished,uint16_t loops) {
    if(!ready || strlen(command)>256 || state>3 || source>1)return false;
    CloudAuditEntry e;memset(&e,0,sizeof(e));e.magic=0x43415531u;e.sequence=nextSequence;e.time=time;e.finished=finished;e.loops=loops;e.state=state;e.source=source;strcpy(e.command,command);
    e.crc=rc::crc32(&e,offsetof(CloudAuditEntry,crc));
    auto f=LittleFS.open("/ch-new","w");
    if(!f || f.write((uint8_t*)&e,sizeof(e))!=sizeof(e))return false;
    f.flush();f.close();CloudAuditEntry checked;
    if(!readPath("/ch-new",checked) || memcmp(&checked,&e,sizeof(e)))return false;
    char path[16];slotPath(e.sequence%SLOTS,path);
    if(!LittleFS.rename("/ch-new",path))return false;
    ++nextSequence;return true;
  }
 private:
  static void slotPath(unsigned slot,char* out){snprintf(out,16,"/ch-%02u",slot);}
  bool readSlot(unsigned slot,CloudAuditEntry& e){char path[16];slotPath(slot,path);return readPath(path,e);}
  bool readPath(const char* path,CloudAuditEntry& e){auto f=LittleFS.open(path,"r");return f && f.size()==sizeof(e) && f.read((uint8_t*)&e,sizeof(e))==sizeof(e) && e.magic==0x43415531u && e.sequence && e.state<=3 && e.source<=1 && rc::textFits(e.command,sizeof(e.command)) && e.crc==rc::crc32(&e,offsetof(CloudAuditEntry,crc));}
};
