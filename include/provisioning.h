#pragma once
#include <memory>
#include "cloud_config_store.h"

// Fixed-size, versioned application-image slot. Only the local installer fills
// this slot; the public release contains no Wi-Fi or cloud credentials.
struct ProvisioningBlob {
  char magic[24];
  uint32_t schema,size,chip,crc;
  char ssid[33],password[65],product[65],device[65],token[769];
  uint8_t reserved[163];
};
static_assert(sizeof(ProvisioningBlob)==1200,"Installer slot layout changed");

inline bool provisioningValid(ProvisioningBlob& p,uint32_t chip){
  if(memcmp(p.magic,"RC_TOUCH_PROVISION_V1\0\0\0\0",24)||p.schema!=1||p.size!=sizeof(p)||p.chip!=chip||!chip)return false;
  uint32_t stored=p.crc;p.crc=0;uint32_t actual=rc::crc32(&p,sizeof(p));p.crc=stored;
  if(stored!=actual||!memchr(p.ssid,0,sizeof(p.ssid))||!p.ssid[0]||!memchr(p.password,0,sizeof(p.password)))return false;
  size_t n=strlen(p.password);bool hex=n==64;
  if(hex)for(size_t i=0;i<n;i++)if(cloudHex(p.password[i])<0)hex=false;
  if(n && !(n>=8 && n<=63) && !hex)return false;
  char expected[16];snprintf(expected,sizeof(expected),"ESP_%06X",unsigned(chip));
  if(!memchr(p.device,0,sizeof(p.device))||strcmp(expected,p.device))return false;
  // Wi-Fi-only profiles never create or overwrite cloud settings.
  if(!p.product[0] && !p.token[0])return true;
  if(!p.product[0] || !p.token[0])return false;
  CloudSettings c;c.chip=chip;c.enabled=1;
  memcpy(c.product,p.product,sizeof(c.product));memcpy(c.device,p.device,sizeof(c.device));memcpy(c.token,p.token,sizeof(c.token));
  return cloudSettingsValid(c);
}

struct ProvisioningReceipt {uint32_t magic,chip,profile,crc;};
inline bool provisioningReceipt(uint32_t chip,uint32_t profile){
  auto file=LittleFS.open("/provision-id","r");ProvisioningReceipt r{};
  return file && file.size()==sizeof(r) && file.read((uint8_t*)&r,sizeof(r))==sizeof(r)
    && r.magic==0x52504346u && r.chip==chip && r.profile==profile && r.crc==rc::crc32(&r,sizeof(r)-4);
}

// Receipt is committed last. A power loss can repeat identical configuration
// writes, but cannot mark an incomplete migration as finished. Later user edits
// are kept on every reboot and on ordinary, credential-free firmware upgrades.
template<class SaveWifi>
const char* applyProvisioning(ProvisioningBlob& p,uint32_t chip,CloudConfigStore& store,SaveWifi saveWifi){
  if(!p.chip && !p.crc)return "none";
  if(p.chip!=chip)return "wrong_device";
  if(!provisioningValid(p,chip))return "invalid_profile";
  if(!store.ready)return "storage_unavailable";
  if(provisioningReceipt(chip,p.crc))return "saved";
  if(p.product[0]){
    std::unique_ptr<CloudSettings> c(new(std::nothrow) CloudSettings);
    if(!c)return "memory_unavailable";
    c->chip=chip;c->enabled=1;
    memcpy(c->product,p.product,sizeof(c->product));memcpy(c->device,p.device,sizeof(c->device));memcpy(c->token,p.token,sizeof(c->token));
    if(memcmp(c.get(),&store.data,sizeof(*c)) && !store.save(*c))return "cloud_save_failed";
  }
  if(!saveWifi(p.ssid,p.password))return "wifi_save_failed";
  ProvisioningReceipt r{0x52504346u,chip,p.crc,0};r.crc=rc::crc32(&r,sizeof(r)-4);
  auto f=LittleFS.open("/provision-new","w");
  if(!f||f.write((uint8_t*)&r,sizeof(r))!=sizeof(r))return "receipt_save_failed";
  f.flush();f.close();ProvisioningReceipt check{};f=LittleFS.open("/provision-new","r");
  if(!f||f.size()!=sizeof(check)||f.read((uint8_t*)&check,sizeof(check))!=sizeof(check)||memcmp(&r,&check,sizeof(r)))return "receipt_save_failed";
  f.close();
  if(!LittleFS.rename("/provision-new","/provision-id"))return "receipt_save_failed";
  return "saved";
}
