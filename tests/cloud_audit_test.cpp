#include "cloud_audit.h"
#include <cassert>
#include <iostream>
int main(){
 CloudAuditLog log;log.begin(true);CloudAuditEntry e;assert(!log.latest(0,e));
 for(unsigned i=0;i<25;i++)assert(log.append("NOW_0S01_1",i%2,uint8_t(rc::State::Completed),1796200000+i,1796200001+i,1));
 CloudAuditLog reboot;reboot.begin(true);assert(reboot.nextSequence==26);
 for(unsigned i=0;i<16;i++){assert(reboot.latest(i,e));assert(e.sequence==25-i&&e.time==1796200024-i);}
 assert(!reboot.latest(16,e));
 fakeDisk.renameFail=true;assert(!reboot.append("NOW__0",0,2,1,2,0));fakeDisk.renameFail=false;
 CloudAuditLog retained;retained.begin(true);assert(retained.latest(0,e)&&e.sequence==25);
 (*fakeDisk.files["/ch-09"])[30]^=1;CloudAuditLog corrupt;corrupt.begin(true);assert(corrupt.latest(0,e)&&e.sequence==24);
 fakeDisk.writeLimit=7;assert(!corrupt.append("NOW__0",0,2,1,2,0));fakeDisk.writeLimit=-1;
 CloudAuditLog torn;torn.begin(true);assert(torn.latest(0,e)&&e.sequence==24);
 std::cout<<"PASS: cloud action history last 16, restart, CRC rejection, atomic rename failure and torn write retention\n";
}
