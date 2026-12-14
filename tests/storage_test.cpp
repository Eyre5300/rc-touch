#include "automation_store.h"
#include <cassert>
#include <iostream>
void seed(AutomationStore& s){auto& a=s.data.actions[0];a.id=7;strcpy(a.name,"动作");strcpy(a.command,"NOW_0S01_1");auto& t=s.data.tasks[0];t.id=9;t.actionId=7;t.start=1796169600;t.enabled=1;strcpy(t.name,"任务");}
static unsigned powerWrites=0;
static bool powerState=true;
static void writePower(bool on){powerState=on;++powerWrites;}
static void noClick(uint16_t m){assert(m==0);}
static uint32_t fixedRandom(){return 0;}
static void checkPowerSchedules(){
  fakeDisk=FakeDisk{};AutomationStore db;assert(db.begin());
  rc::SavedTask t{};t.id=101;t.enabled=1;t.start=1796169600;t.secondsOfDay=8*3600;
  t.kind=rc::Schedule::Daily;strcpy(t.name,"power schedule");
  assert(!db.saveTaskChange(0,t,'Q'));assert(db.revision==1);
  t.id=102;t.secondsOfDay=22*3600;
  assert(!db.saveTaskChange(1,t,'P'));
  t.id=103;t.enabled=0;t.kind=rc::Schedule::Interval;
  assert(!db.saveTaskChange(2,t,'P'));assert(!db.data.actions[2].id);
  assert(db.data.tasks[1].actionId==db.data.tasks[2].actionId);
  assert(db.data.tasks[0].actionId!=db.data.tasks[1].actionId);
  assert(!powerWrites);
  AutomationStore reboot;assert(reboot.begin()&&reboot.revision==3);
  rc::Engine engine(noClick,writePower,fixedRandom);
  for(unsigned i:{0u,1u}){
    auto& task=reboot.data.tasks[i];const auto id=rc::findAction(reboot.data,task.actionId);assert(id>=0);
    const uint32_t due=task.start+(i?14*3600:0);
    rc::TaskCursor cursor;cursor.arm(task,task.start-1);
    assert(!cursor.due(task,due-1)&&cursor.due(task,due));
    assert(reboot.claim(task.id,due));cursor.consumed(task);
    rc::Program p;assert(!rc::parse(reboot.data.actions[id].command,p));
    assert(p.count==1 && p.repeat==1 && p.steps[0].channel==0);
    assert(p.steps[0].action==(i?'P':'Q'));
    engine.start(p,0);engine.tick(50);engine.tick(51);
    assert(!engine.running()&&powerState==(i==0)&&powerWrites==i+1);
    assert(!cursor.due(task,due)&&cursor.next==due+86400);
  }
  AutomationStore replay;assert(replay.begin());assert(replay.data.tasks[0].lastDue==1796169600);
  fakeDisk=FakeDisk{};AutomationStore blank;assert(blank.begin());
  fakeDisk.renameFail=true;assert(blank.saveTaskChange(0,t,'Q'));fakeDisk.renameFail=false;
  assert(!blank.data.actions[0].id&&!blank.data.tasks[0].id&&!blank.revision);
  assert(blank.saveTaskChange(0,t,'X'));
  t.actionId=123;assert(blank.saveTaskChange(0,t,'P'));t.actionId=0;
  t.start=0;assert(blank.saveTaskChange(0,t,'P'));t.start=1796169600;
  assert(!blank.data.actions[0].id&&!blank.data.tasks[0].id);
  for(unsigned i=0;i<rc::ACTION_SLOTS;i++){
    auto& a=blank.data.actions[i];a.id=i+1;strcpy(a.name,"custom");strcpy(a.command,"NOW_0S01_1");
  }
  assert(!strcmp(blank.saveTaskChange(0,t,'Q'),"action_limit_16"));
  assert(!blank.data.tasks[0].id&&!blank.revision);
  assert(!strcmp(blank.data.actions[0].command,"NOW_0S01_1"));
  fakeDisk=FakeDisk{};
  std::cout<<"PASS: USB-A schedules, atomic save, reuse, reboot, daily dispatch without clicks, full storage and rollback\n";
}
int main(){
  checkPowerSchedules();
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
