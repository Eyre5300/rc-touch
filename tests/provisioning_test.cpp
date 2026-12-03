#include "provisioning.h"
#include <cassert>
#include <iostream>
ProvisioningBlob sample(){
  ProvisioningBlob p{};strcpy(p.magic,"RC_TOUCH_PROVISION_V1");p.schema=1;p.size=sizeof(p);p.chip=0x123456;
  strcpy(p.ssid,"ExampleWiFi");strcpy(p.password,"example-password");strcpy(p.product,"example");strcpy(p.device,"ESP_123456");
  strcpy(p.token,"version=2018-10-31&res=products%2Fexample%2Fdevices%2FESP_123456&et=2114380800&method=sha256&sign=dGVzdA%3D%3D");
  p.crc=rc::crc32(&p,sizeof(p));return p;
}
int main(){
  auto p=sample();assert(provisioningValid(p,p.chip));CloudConfigStore store;assert(store.begin(p.chip));unsigned writes=0;
  auto wifi=[&](const char* ssid,const char* password){++writes;return !strcmp(ssid,p.ssid)&&!strcmp(password,p.password);};
  assert(!strcmp(applyProvisioning(p,p.chip,store,wifi),"saved"));assert(writes==1 && store.revision==1);
  auto changed=store.data;changed.enabled=0;assert(store.save(changed));
  CloudConfigStore reboot;assert(reboot.begin(p.chip));assert(!strcmp(applyProvisioning(p,p.chip,reboot,wifi),"saved"));
  assert(writes==1 && !reboot.data.enabled && reboot.revision==2); // User edits survive reboot.
  assert(!strcmp(applyProvisioning(p,0x654321,reboot,wifi),"wrong_device"));assert(writes==1);
  auto bad=p;bad.password[0]^=1;assert(!strcmp(applyProvisioning(bad,p.chip,reboot,wifi),"invalid_profile"));
  fakeDisk.files.erase("/provision-id");
  assert(!strcmp(applyProvisioning(p,p.chip,reboot,[](const char*,const char*){return false;}),"wifi_save_failed"));
  assert(!provisioningReceipt(p.chip,p.crc));
  fakeDisk.renameFail=true;assert(!strcmp(applyProvisioning(p,p.chip,reboot,wifi),"receipt_save_failed"));fakeDisk.renameFail=false;
  assert(!provisioningReceipt(p.chip,p.crc));assert(!strcmp(applyProvisioning(p,p.chip,reboot,wifi),"saved"));
  ProvisioningBlob empty{};assert(!strcmp(applyProvisioning(empty,p.chip,reboot,wifi),"none"));
  std::cout<<"PASS: profile integrity, board identity, one-time provisioning, retained edits, incomplete-save recovery\n";
}
