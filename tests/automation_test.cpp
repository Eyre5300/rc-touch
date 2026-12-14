#include "automation.h"
#include <cassert>
#include <iostream>
constexpr uint32_t MONDAY=1796047200u; // 2026-11-30 22:00 UTC = Tuesday 06:00 China.
int main(){
  rc::SavedTask t;t.id=1;t.actionId=2;strcpy(t.name,"test");t.enabled=1;t.start=1796169600; // 2026-12-02 00:00 UTC
  assert(rc::validTask(t));
  assert(rc::nextOccurrence(t,t.start-1)==t.start);
  assert(rc::nextOccurrence(t,t.start)==0);
  t.kind=rc::Schedule::Daily;t.secondsOfDay=8*3600;
  assert(rc::nextOccurrence(t,t.start-1)==t.start);
  assert(rc::nextOccurrence(t,t.start)==t.start+86400);
  t.weekdays=1u<<0;assert(rc::nextOccurrence(t,t.start)==t.start+4*86400);
  t.weekdays=0;assert(!rc::validTask(t));t.weekdays=127;
  t.jitter=86400;assert(rc::validTask(t));assert(rc::jitterFor(t,t.start)<=86400);
  t.jitter=86401;assert(!rc::validTask(t));t.jitter=0;
  t.kind=rc::Schedule::Weekly;t.weekdays=1u<<3; // Wednesday
  assert(rc::nextOccurrence(t,t.start-1)==t.start);
  assert(rc::nextOccurrence(t,t.start)==t.start+7*86400);
  t.weekdays=1u<<0;assert(rc::nextOccurrence(t,t.start)==t.start+4*86400); // Sunday
  t.weekdays=0;assert(!rc::validTask(t));t.weekdays=127;
  t.kind=rc::Schedule::Interval;t.interval=60;
  assert(rc::nextOccurrence(t,t.start-1)==t.start);
  assert(rc::nextOccurrence(t,t.start)==t.start+60);
  assert(rc::nextOccurrence(t,t.start+600)==t.start+660);
  t.interval=59;assert(!rc::validTask(t));t.interval=60;t.jitter=60;assert(!rc::validTask(t));t.jitter=10;
  assert(rc::jitterFor(t,t.start)==rc::jitterFor(t,t.start));assert(rc::jitterFor(t,t.start)<=10);
  t.jitter=0;rc::TaskCursor c;c.arm(t,t.start-1);
  assert(!c.due(t,t.start-1));assert(c.due(t,t.start));c.consumed(t);
  assert(t.lastDue==t.start);assert(!c.due(t,t.start));
  // Clock rewind does not replay a claimed occurrence.
  assert(!c.due(t,t.start-120));assert(c.due(t,t.start+60));c.consumed(t);
  // A reboot does not replay the persisted last claim or catch up missed runs.
  rc::TaskCursor reboot;reboot.arm(t,t.start+61);assert(reboot.next==t.start+120);
  reboot.arm(t,t.start+3601);assert(reboot.next==t.start+3660);
  // Forward NTP step / long busy interval skips stale work, then finds the next occurrence.
  assert(!reboot.due(t,t.start+7201));assert(reboot.next==t.start+7260);
  t.kind=rc::Schedule::Once;t.lastDue=0;reboot.arm(t,t.start+1);assert(reboot.next==0);
  t.kind=rc::Schedule::Daily;t.secondsOfDay=23*3600+59*60+59;
  assert(rc::nextOccurrence(t,t.start)==t.start+57599);
  t.start=rc::LATEST_TIME-1;t.kind=rc::Schedule::Interval;assert(rc::nextOccurrence(t,rc::LATEST_TIME-1)==0);
  rc::SavedTask cloud;char command[257];
  assert(!rc::parseCloudTask("0_T_1796169600_0_ONCE_0S2710,1S1388,2S2710_0_0_1",0,cloud,command,sizeof(command)));
  assert(cloud.kind==rc::Schedule::Once && cloud.enabled && !strcmp(command,"NOW_0S2710,1S1388,2S2710_1"));
  assert(!rc::parseCloudTask("1_T_1796169600_0_1,2,3,4,5_0S01_R_0_10",1,cloud,command,sizeof(command)));
  assert(cloud.weekdays==62 && cloud.jitter==300 && !strcmp(command,"NOW_0S01_10"));
  assert(!rc::parseCloudTask("1_F_1796169600_0_NULL_0S01_0_0_1",1,cloud,command,sizeof(command)));
  assert(rc::parseCloudTask("1_T_1796169600_0_NULL_0S01_0_0_1",1,cloud,command,sizeof(command)));
  assert(rc::parseCloudTask("1_T_1796169600_0_ONCE_0S01_0_0_1",0,cloud,command,sizeof(command)));
  assert(rc::parseCloudTask("0_T_1796169600_0_ONCE_cU01_0_0_1",0,cloud,command,sizeof(command)));
  rc::AutomationData data;data.actions[0].id=2;strcpy(data.actions[0].name,"name");strcpy(data.actions[0].command,"NOW_0S01_1");
  assert(rc::validData(data));data.actions[1]=data.actions[0];assert(!rc::validData(data));data.actions[1]={};
  t.start=1796169600;t.lastDue=0;t.kind=rc::Schedule::Once;data.tasks[0]=t;assert(rc::validData(data));
  data.tasks[0].actionId=3;assert(!rc::validData(data));
  assert((rc::crc32("123456789",9)^0xffffffffu)==0xcbf43926u);
  std::cout<<"PASS: China timezone/day/week boundaries, intervals, deterministic jitter, NTP jumps, reboot/no catch-up, vendor task grammar, references; storage model "<<sizeof(data)<<" bytes\n";
}
