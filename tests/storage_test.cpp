#include "automation_store.h"
#include <cassert>
#include <iostream>
void seed(AutomationStore& s){auto& a=s.data.actions[0];a.id=7;strcpy(a.name,"动作");strcpy(a.command,"NOW_0S01_1");auto& t=s.data.tasks[0];t.id=9;t.actionId=7;t.start=1796169600;t.enabled=1;strcpy(t.name,"任务");}
int main(){
  AutomationStore a;assert(a.begin());seed(a);assert(a.save());
  AutomationStore b;assert(b.begin());assert(b.revision==1 && b.data.tasks[0].id==9);
  assert(b.claim(9,1796169600));AutomationStore reboot;assert(reboot.begin());assert(reboot.data.tasks[0].lastDue==1796169600);
  strcpy(b.data.actions[0].name,"updated");assert(b.save());
  // Corrupted newest snapshot falls back, and journal retains the execution watermark.
  (*fakeDisk.files["/auto-a"])[5]^=1; // corrupt older first, then restore
  (*fakeDisk.files["/auto-a"])[5]^=1;
  (*fakeDisk.files["/auto-b"])[30]^=1;
  AutomationStore fallback;assert(fallback.begin());assert(fallback.revision==1);assert(fallback.data.tasks[0].lastDue==1796169600);
  fakeDisk.renameFail=true;assert(!fallback.save());fakeDisk.renameFail=false;
  AutomationStore old;assert(old.begin() && old.revision==1);
  // Torn claim is not acknowledged; startup preserves data and disables automation.
  fakeDisk.writeLimit=7;assert(!old.claim(9,1796169660));assert(!old.ready);fakeDisk.writeLimit=-1;
  AutomationStore torn;assert(!torn.begin());assert(!strcmp(torn.problem,"journal_incomplete"));assert(fakeDisk.formats==0);
  fakeDisk=FakeDisk{};AutomationStore many;assert(many.begin());seed(many);assert(many.save());
  for(uint32_t i=1;i<=520;i++)assert(many.claim(9,1796169600+i*60));
  AutomationStore compacted;assert(compacted.begin());assert(compacted.data.tasks[0].lastDue==1796169600+520*60);
  // Both snapshots preserve claims when journal compaction has removed the old log.
  auto latest=(many.revision&1)?"/auto-a":"/auto-b";(*fakeDisk.files[latest])[30]^=1;
  AutomationStore compactFallback;assert(compactFallback.begin());assert(compactFallback.data.tasks[0].lastDue==1796169600+520*60);
  fakeDisk=FakeDisk{};fakeDisk.mounted=false;fakeDisk.erased=false;AutomationStore corruptFs;assert(!corruptFs.begin());assert(fakeDisk.formats==0);
  fakeDisk.erased=true;AutomationStore blankFs;assert(blankFs.begin());assert(fakeDisk.formats==1);
  // Version 1 snapshots migrate task fields and retain the old daily semantics.
  fakeDisk=FakeDisk{};
  struct OldData {rc::SavedAction actions[16];LegacySavedTask tasks[16];char commands[16][257]{};uint32_t due[16]{};char password[65]{};} legacy;
  static_assert(sizeof(legacy)==sizeof(rc::AutomationData));
  legacy.actions[0].id=7;strcpy(legacy.actions[0].name,"legacy action");strcpy(legacy.actions[0].command,"NOW_0Q01_1");
  auto& lt=legacy.tasks[0];lt.id=9;lt.actionId=7;lt.start=1796169600;lt.jitter=300;lt.kind=rc::Schedule::Daily;lt.weekdays=2;lt.enabled=1;lt.lastDue=1796169600;strcpy(lt.name,"legacy task");
  AutomationStore::Header h{0x52435441u,1,sizeof(legacy),7,0};h.crc=rc::crc32(&legacy,sizeof(legacy),rc::crc32(&h,sizeof(h)-4));
  auto f=LittleFS.open("/auto-a","w");f.write((uint8_t*)&h,sizeof(h));f.write((uint8_t*)&legacy,sizeof(legacy));f.close();
  AutomationStore upgraded;assert(upgraded.begin());assert(upgraded.data.tasks[0].jitter==300);assert(upgraded.data.tasks[0].weekdays==127);assert(upgraded.data.tasks[0].lastDue==1796169600);
  upgraded.data.tasks[0].jitter=86400;upgraded.data.tasks[0].weekdays=10;assert(upgraded.save());AutomationStore reload;assert(reload.begin());assert(reload.data.tasks[0].jitter==86400&&reload.data.tasks[0].weekdays==10&&reload.revision==8);
  std::cout<<"PASS: persisted reload, CRC fallback, atomic rename failure, claim journal replay, torn-write inhibition, compaction high-water marks, no autoformat on nonblank failure\n";
}
