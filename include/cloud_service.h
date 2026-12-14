#pragma once
WiFiClient cloudTransport;
PubSubClient cloudMqtt(cloudTransport);
String cloudPrefix, cloudLastError="not_connected";
bool cloudResetPending=false;
bool cloudConfigured(){return cloudConfig.ready&&cloudTokenValid(cloudConfig.data);}
uint32_t cloudSession=0;
uint32_t cloudAttemptAt=0, cloudAttempts=0, cloudPostAt=0, cloudDesiredAt=0;
bool cloudEverConnected=false;
bool cloudConnected(){return cloudMqtt.connected();}
void cloudStatus(JsonDocument& d){d["cloud_configured"]=cloudConfigured();d["cloud_storage_ready"]=cloudConfig.ready;d["cloud_error"]=cloudLastError;d["cloud_attempts"]=cloudAttempts;d["cloud_ever_connected"]=cloudEverConnected;}

bool cloudPublish(const char* suffix,const JsonDocument& d) {
  String payload;if(!payload.reserve(measureJson(d)))return false;serializeJson(d,payload);
  return cloudMqtt.publish((cloudPrefix+suffix).c_str(),payload.c_str());
}
void cloudReport(const char* key,const char* value) {
  StaticJsonDocument<256> d;d["id"]=String(millis());d["version"]="1.0";
  d["params"][key]["value"]=value;cloudPublish("/thing/property/post",d);
}
const char* cloudSetProperty(const char* key,const char* value,const String& messageId) {
  if(!strcmp(key,"cmd")) {
    // Instant commands are never fetched from the desired-property cache.
    int record=-1;const char* issue=acceptCommand(value,String("cloud-")+cloudSession+"-"+messageId,RunSource::Cloud,record);
    if(!issue)trackCloudAudit(value,record,0);
    return issue;
  }
  if(engine.running() || updating || restartPending)return "busy";
  if(!automation.ready)return "storage_unavailable";
  if(!strcmp(key,"passwd")) {
    if(strlen(value)>=sizeof(automation.data.cloudPassword))return "password_too_long";
    if(!strcmp(value,automation.data.cloudPassword))return nullptr;
    char old[65];strcpy(old,automation.data.cloudPassword);strcpy(automation.data.cloudPassword,value);
    if(!automation.save()){strcpy(automation.data.cloudPassword,old);return "storage_write_failed";}
    return nullptr;
  }
  if(strncmp(key,"cmd",3))return "unsupported_property";
  uint32_t slot;if(!rc::number(key+3,key+strlen(key),10,15,slot))return "invalid_cloud_slot";
  if(strlen(value)>256)return "command_too_long";
  char cleared[1]={0};const char* next=value;
  if(!strncmp(value,"DEL_",4)) {
    uint32_t requested;
    if(!rc::number(value+4,value+strlen(value),10,15,requested) || requested!=slot)return "invalid_delete_slot";
    next=cleared;
  } else if(*value) {
    rc::SavedTask t;char command[257];
    if(const char* issue=rc::parseCloudTask(value,slot,t,command,sizeof(command)))return issue;
  }
  auto& current=automation.data.cloudCommands[slot];if(!strcmp(current,next))return nullptr;
  char old[257];strcpy(old,current);strcpy(current,next);
  if(!automation.save()){strcpy(current,old);return "storage_write_failed";}
  cloudCursors[slot]={};return nullptr;
}
void cloudMessage(char* topic,uint8_t* payload,unsigned length) {
  if(length>5800){cloudLastError="cloud_message_too_large";return;}
  DynamicJsonDocument d(1536);
  if(deserializeJson(d,(char*)payload,length)){cloudLastError="invalid_cloud_json";return;}
  String id=d["id"].as<String>();
  if(!id.length() || id.length()>24){cloudLastError="invalid_cloud_message_id";return;}
  bool desired=String(topic).endsWith("/desired/get/reply");
  JsonObject params=desired?d["data"].as<JsonObject>():d["params"].as<JsonObject>();
  if(params.isNull()){cloudLastError="missing_cloud_params";return;}
  String issue;unsigned handled=0;
  if(params.containsKey("cmd") && params.size()>1){
    d.clear();d["id"]=id;d["code"]=400;d["msg"]="instant_command_must_be_separate";
    cloudPublish("/thing/property/set_reply",d);return;
  }
  // Preserve any reports before publishing: PubSubClient reuses its RX buffer.
  char reportKey[16]{},reportValue[257]{};
  for(JsonPair item:params) {
    const char* key=item.key().c_str();JsonVariant value=item.value();
    if(value.is<JsonObject>())value=value["value"];
    if(value.isNull() && desired)continue;
    if(desired && (!strncmp(key,"cmd",3) && !key[3]))continue;
    if(!value.is<const char*>()){issue="property_must_be_string";break;}
    JsonString text=value.as<JsonString>();
    if(text.size()!=strlen(text.c_str())){issue="embedded_NUL";break;}
    const char* problem=cloudSetProperty(key,text.c_str(),id);
    if(problem){issue=problem;break;}
    ++handled;
    if(strlen(key)<sizeof(reportKey) && text.size()<sizeof(reportValue)) {
      strcpy(reportKey,key);strcpy(reportValue,text.c_str());
    }
  }
  d.clear();
  if(!desired) {
    d["id"]=id;d["code"]=issue.isEmpty()?200:(issue=="busy"?409:400);
    d["msg"]=issue.isEmpty()?"success":issue;
    cloudPublish("/thing/property/set_reply",d);
  }
  if(!issue.isEmpty())cloudLastError=issue;
  else if(handled) {
    cloudLastError="";
    if(*reportKey)cloudReport(reportKey,reportValue);
  }
}
void cloudSetup() {
  cloudPrefix=String("$sys/")+cloudConfig.data.product+"/"+cloudConfig.data.device;
  cloudMqtt.setServer("mqtts.heclouds.com",1883);cloudMqtt.setCallback(cloudMessage);
  cloudMqtt.setKeepAlive(30);cloudMqtt.setSocketTimeout(1);
  if(!cloudMqtt.setBufferSize(6144))cloudLastError="mqtt_buffer_allocation_failed";
  cloudTransport.setTimeout(500);
}
void cloudTick() {
  if(cloudResetPending){cloudResetPending=false;cloudMqtt.disconnect();cloudTransport.stop();cloudPrefix=String("$sys/")+cloudConfig.data.product+"/"+cloudConfig.data.device;cloudAttempts=0;cloudEverConnected=false;}
  if(!cloudConfigured()||!cloudConfig.data.enabled){if(cloudTransport.connected())cloudTransport.stop();cloudLastError=cloudConfig.ready?(cloudConfigured()?"cloud_disabled":"cloud_not_configured"):cloudConfig.problem;return;}
  uint64_t expires=0;cloudTokenValid(cloudConfig.data,&expires);
  if(clockReady()&&expires<=epochNow()){cloudTransport.stop();cloudLastError="cloud_token_expired";return;}
  if(updating || restartPending)return;
  if(!lanReady()) {if(cloudTransport.connected())cloudTransport.stop();return;}
  uint32_t now=millis();
  if(!cloudMqtt.connected()) {
    // A cloud outage must not stall output pulses, OTA, or continuous LAN use.
    if(engine.running() || (cloudAttempts && now-cloudAttemptAt<30000))return;
    cloudAttemptAt=now;++cloudAttempts;IPAddress ip;
    if(!WiFi.hostByName("mqtts.heclouds.com",ip,500)){cloudLastError="cloud_dns_failed";return;}
    cloudTransport.stop();
    if(!cloudTransport.connect(ip,1883)){cloudLastError="cloud_tcp_failed";return;}
    if(!cloudMqtt.connect(cloudConfig.data.device,cloudConfig.data.product,cloudConfig.data.token)) {
      cloudLastError=String("mqtt_login_unconfirmed_")+cloudMqtt.state();cloudTransport.stop();return;
    }
    bool subscribed=cloudMqtt.subscribe((cloudPrefix+"/thing/property/set").c_str(),1)
      && cloudMqtt.subscribe((cloudPrefix+"/thing/property/desired/get/reply").c_str(),1);
    if(!subscribed){cloudLastError="cloud_subscription_failed";cloudMqtt.disconnect();return;}
    ++cloudSession;cloudEverConnected=true;cloudLastError="";cloudPostAt=now-10000;cloudDesiredAt=now-60000;
  }
  cloudMqtt.loop();
  if(!cloudMqtt.connected())return;
  if(now-cloudPostAt>=10000) {
    cloudPostAt=now;char ping[100];uint32_t epoch=clockReady()?epochNow()+28800:0;
    snprintf(ping,sizeof(ping),"%lu_20261202.10_%lu_%lu",(unsigned long)epoch,
             (unsigned long)(epoch?epoch-now/1000:0),(unsigned long)(now/1000));
    cloudReport("ping",ping);
  }
  if(!engine.running() && now-cloudDesiredAt>=60000) {
    cloudDesiredAt=now;
    DynamicJsonDocument d(768);d["id"]=String(now);d["version"]="1.0";
    auto params=d.createNestedArray("params");
    for(unsigned i=0;i<rc::CLOUD_SLOTS;i++)params.add(String("cmd")+i);
    cloudPublish("/thing/property/desired/get",d);
  }
}
