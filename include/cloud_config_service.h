#pragma once
void cloudConfigGet(){
  if(!localClient())return;
  StaticJsonDocument<768> d;
  d["revision"]=cloudConfig.revision;d["enabled"]=bool(cloudConfig.data.enabled);
  d["product_id"]=cloudConfig.data.product;
  d["device_name"]=cloudConfig.data.device[0]?String(cloudConfig.data.device):deviceName;
  d["has_token"]=bool(cloudConfig.data.token[0]);d["configured"]=cloudConfigured();
  d["storage_ready"]=cloudConfig.ready;d["connected"]=cloudConnected();
  d["host"]="mqtts.heclouds.com";d["port"]=1883;
  uint64_t expires=0;cloudTokenValid(cloudConfig.data,&expires);d["expires_at"]=expires;
  jsonSend(200,d);
}
void cloudConfigSave(){
  DynamicJsonDocument d(1536);if(!readJson(d))return;
  if(engine.running()||updating||restartPending){error(409,"stop_before_saving");return;}
  if(!cloudConfig.ready){error(503,"cloud_storage_unavailable");return;}
  if(!d["revision"].is<uint32_t>()||d["revision"].as<uint32_t>()!=cloudConfig.revision){error(409,"cloud_config_changed");return;}
  if(!d["enabled"].is<bool>()){error(400,"invalid_cloud_config");return;}
  CloudSettings next=cloudConfig.data;next.enabled=d["enabled"].as<bool>();
  if(!copyJsonText(d["product_id"],next.product,sizeof(next.product),true)||!copyJsonText(d["device_name"],next.device,sizeof(next.device),true)||!d["token"].is<const char*>()){error(400,"invalid_cloud_config");return;}
  JsonString token=d["token"].as<JsonString>();
  if(token.size()>=sizeof(next.token)||token.size()!=strlen(token.c_str())){error(400,"invalid_cloud_token");return;}
  if(token.size())memcpy(next.token,token.c_str(),token.size()+1);
  else if(strcmp(next.product,cloudConfig.data.product)||strcmp(next.device,cloudConfig.data.device)){error(400,"cloud_token_required_for_identity");return;}
  uint64_t expires=0;
  if(!cloudSettingsValid(next)||(next.enabled&&(!cloudTokenValid(next,&expires)||(clockReady()&&expires<=epochNow())))){error(400,"invalid_cloud_token");return;}
  bool changed=memcmp(&next,&cloudConfig.data,sizeof(next))!=0;
  if(changed && !cloudConfig.save(next)){error(500,"cloud_storage_write_failed");return;}
  d.clear();d["ok"]=true;d["revision"]=cloudConfig.revision;d["reconnecting"]=changed;jsonSend(200,d);
  if(changed)cloudResetPending=true;
}
