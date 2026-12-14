#include "cloud_config_store.h"
#include <cassert>
#include <iostream>
#include <cstdio>
CloudSettings example(){CloudSettings c;c.chip=0x123456;c.enabled=1;strcpy(c.product,"example");snprintf(c.device,sizeof(c.device),"ESP_%06X",unsigned(c.chip));snprintf(c.token,sizeof(c.token),"version=2018-10-31&res=products%%2Fexample%%2Fdevices%%2F%s&et=2114380800&method=sha256&sign=dGVzdA%%3D%%3D",c.device);return c;}
int main(){
 auto c=example();uint64_t expires=0;assert(cloudTokenValid(c,&expires)&&expires==2114380800);assert(cloudSettingsValid(c));
 auto bad=c;strcpy(bad.device,"ESP_other");assert(!cloudTokenValid(bad));bad=c;strcpy(bad.token,"version=2018-10-31&res=products%2Fexample&et=2114380800&method=md5&sign=test");assert(!cloudTokenValid(bad));
 bad=c;strcat(bad.token,"&et=2114380800");assert(!cloudTokenValid(bad));bad=c;snprintf(bad.token,sizeof(bad.token),"version=2018-10-31&res=products%%2Fexample%%00%%2Fdevices%%2F%s&et=2114380800&method=md5&sign=test",c.device);assert(!cloudTokenValid(bad));
 bad=c;memset(bad.token,'x',sizeof(bad.token));assert(!cloudTokenValid(bad));bad=c;strcat(bad.token,"&");assert(!cloudTokenValid(bad));
 CloudConfigStore first;assert(first.begin(c.chip)&&!first.data.enabled&&first.revision==0);assert(first.save(c));
 CloudConfigStore reboot;assert(reboot.begin(c.chip)&&reboot.revision==1&&!strcmp(reboot.data.token,c.token));
 CloudConfigStore otherBoard;assert(!otherBoard.begin(0x654321));assert(!otherBoard.data.token[0]);assert(fakeDisk.formats==0);
 auto disabled=c;disabled.enabled=0;assert(reboot.save(disabled));CloudConfigStore second;assert(second.begin(c.chip)&&!second.data.enabled&&!strcmp(second.data.token,c.token));
 (*fakeDisk.files["/cloud-b"])[30]^=1;CloudConfigStore fallback;assert(fallback.begin(c.chip)&&fallback.revision==1&&fallback.data.enabled);
 fakeDisk.renameFail=true;assert(!fallback.save(disabled));fakeDisk.renameFail=false;CloudConfigStore retained;assert(retained.begin(c.chip)&&retained.data.enabled);
 fakeDisk.writeLimit=30;assert(!retained.save(disabled));fakeDisk.writeLimit=-1;CloudConfigStore torn;assert(torn.begin(c.chip)&&torn.revision==1&&torn.data.enabled);
 std::cout<<"PASS: device-scoped tokens, malformed/duplicate rejection, chip binding, persisted reload, disable retains token, CRC fallback, torn-write protection\n";
}
