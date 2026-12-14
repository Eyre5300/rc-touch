#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <Ticker.h>
#include <Updater.h>
#include <time.h>
#include <coredecls.h>
#include <sntp.h>
#include <PubSubClient.h>
#include <bearssl/bearssl_hash.h>
#include "automation_store.h"
#include "cloud_audit.h"
#include "cloud_config_store.h"
#include "provisioning.h"
extern "C" {
#include <user_interface.h>
}
#include "control.h"
#include "web_page.h"
#include "network_policy.h"


// Recovered from the supplied 20251208.10 firmware and protocol workbook.
constexpr uint8_t DATA_PIN=14, CLOCK_PIN=13, GATE_PIN=12, POWER_PIN=4, CLICK_LED_PIN=16, NETWORK_LED_PIN=2, BUTTON_PIN=5;
constexpr char VERSION[]="1.3.2";
const ProvisioningBlob firmwareProvision PROGMEM __attribute__((used)) = {
  "RC_TOUCH_PROVISION_V1",1,sizeof(ProvisioningBlob),0,0,{},{},{},{},{},{}
};
const char* provisioningState="none";
uint32_t provisioningId=0;
class LocalPortal : public WiFiManager {
 public:
  void wifiPage(bool scan) { handleWifi(scan); }
  void wifiSave() { handleWifiSave(); }
  void allowBackgroundReconnect() { _disableSTAConn=false; }
  void beginLocal() { _begin(); }
  void queueNetwork(const String& ssid,const String& password){_ssid=ssid;_pass=password;connect=true;}
};
LocalPortal wm;
Ticker actionTimer;
String deviceName, hostName, apName, bootId;
bool updating=false, updateOK=false, restartPending=false, mdnsStarted=false;
bool fallbackPortal=false;
bool credentialsChanged=false, lastLanReady=false;
String preferredSsid, preferredPassword;
uint8_t lastDisconnectReason=0;
rc::ReconnectPolicy reconnectPolicy;
String updateError;
uint32_t restartAt=0;
WiFiEventHandler disconnectEvent, associationEvent, addressEvent;
bool stationSettling=false, wifiAssociated=false, dhcpChecked=false;
uint32_t stationResumeAt=0, associatedAt=0;
uint8_t lastExternalDisconnectReason=0;
AutomationStore automation;
CloudAuditLog cloudAudit;
CloudConfigStore cloudConfig;
rc::TaskCursor taskCursors[rc::TASK_SLOTS], cloudCursors[rc::CLOUD_SLOTS];
bool timeSynced=false, automationPaused=false;
uint32_t lastTimeSync=0, taskPollAt=0;
enum class RunSource { Lan, Cloud, Task };
RunSource runSource=RunSource::Lan;
String runningLabel;
bool cloudConnected();
bool cloudConfigured();
void cloudStatus(JsonDocument& d);
void cloudSetup();
void cloudTick();
uint32_t epochNow() {return uint32_t(time(nullptr));}
bool clockReady() {return timeSynced && epochNow()>=rc::EARLIEST_TIME && epochNow()<rc::LATEST_TIME;}


void outputMask(uint16_t logical) {
  const uint16_t wire = ~logical;
  digitalWrite(GATE_PIN,HIGH);
  for(int bit=15;bit>=0;--bit) {
    digitalWrite(CLOCK_PIN,LOW);
    digitalWrite(DATA_PIN,(wire >> bit)&1);
    digitalWrite(CLOCK_PIN,HIGH);
    digitalWrite(CLOCK_PIN,LOW);
  }
  digitalWrite(GATE_PIN,LOW);
  digitalWrite(CLICK_LED_PIN,logical?LOW:HIGH);
}
void outputPower(bool on) { digitalWrite(POWER_PIN,on?HIGH:LOW); }
uint32_t randomWord() { return os_random(); }
rc::Engine engine(outputMask,outputPower,randomWord);
rc::Program incoming;
struct Record {
  char id[49]{};
  uint8_t commandHash[32]{};
  rc::State state=rc::State::Idle;
  const char* reason="";
  uint16_t loops=0;
  bool auditRecorded=false;
};
Record history[16];
int active=-1;
unsigned nextRecord=0;
struct PendingCloudAudit {char command[257]{};uint32_t started=0;int record=-1;uint8_t source=0;} pendingCloudAudit;
void flushCloudAudit(){
  if(pendingCloudAudit.record<0 || engine.running() || updating)return;
  const auto& r=history[pendingCloudAudit.record];
  cloudAudit.append(pendingCloudAudit.command,pendingCloudAudit.source,uint8_t(r.state),pendingCloudAudit.started,clockReady()?epochNow():0,r.loops);
  pendingCloudAudit.record=-1;
}
void trackCloudAudit(const char* command,int record,uint8_t source){
  if(record<0 || history[record].auditRecorded)return;
  history[record].auditRecorded=true;strlcpy(pendingCloudAudit.command,command,sizeof(pendingCloudAudit.command));
  pendingCloudAudit.started=clockReady()?epochNow():0;pendingCloudAudit.record=record;pendingCloudAudit.source=source;
}

void syncRecord() {
  if(active>=0) {
    history[active].state=engine.state;
    history[active].reason=engine.reason;
    history[active].loops=engine.completedLoops;
    if(!engine.running()) active=-1;
  }
}
void stop(const char* reason) { engine.cancel(reason); syncRecord(); }
void networkStop(const char* reason) {if(runSource!=RunSource::Task)stop(reason);}
uint32_t ipWord(IPAddress ip) {
  return uint32_t(ip[0])<<24 | uint32_t(ip[1])<<16 | uint32_t(ip[2])<<8 | ip[3];
}
bool lanReady() {
  return WiFi.isConnected() && rc::usableLease(ipWord(WiFi.localIP()),ipWord(WiFi.subnetMask()),ipWord(WiFi.gatewayIP()));
}
void loadPreferredNetwork() {
  preferredSsid=wm.getWiFiSSID(true);
  preferredPassword=wm.getWiFiPass(true);

}
void retryNetwork(bool) {
  if(preferredSsid.isEmpty())return;
  networkStop("network_recovery");
  WiFi.persistent(false);
  // One owner for recovery: disable SDK auto-reconnect before resetting STA.
  WiFi.setAutoReconnect(false);
  stationSettling=true;wifiAssociated=false;dhcpChecked=false;
  WiFi.disconnect(false,false);
  wifi_station_dhcpc_stop();
  WiFi.enableSTA(false); // Leaves the recovery AP and its HTTP server running.
  stationResumeAt=millis()+1000;
}
void processStationRecovery() {
  if(stationSettling) {
    if(updating || restartPending || int32_t(millis()-stationResumeAt)<0)return;
    WiFi.enableSTA(true);WiFi.setPhyMode(WIFI_PHY_MODE_11G);WiFi.hostname(hostName);WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.setAutoReconnect(false);
    // Restart DHCP with the interface present; do not stop/restart it while
    // an association is still negotiating. begin() also requests DHCP.
    WiFi.config(IPAddress(0,0,0,0),IPAddress(0,0,0,0),IPAddress(0,0,0,0));
    WiFi.begin(preferredSsid.c_str(),preferredPassword.c_str(),0,nullptr,true);
    stationSettling=false;
  }
  if(wifiAssociated && !dhcpChecked && !updating && !restartPending) {
    dhcpChecked=true;
    if(wifi_station_dhcpc_status()!=DHCP_STARTED)
      WiFi.config(IPAddress(0,0,0,0),IPAddress(0,0,0,0),IPAddress(0,0,0,0));
  }
}

void jsonSend(int code, const JsonDocument& doc) {
  String body;
  if(!body.reserve(measureJson(doc))){wm.server->send(503,"application/json","{\"error\":\"device_busy\"}");return;}
  serializeJson(doc,body);
  wm.server->sendHeader("Cache-Control","no-store");
  wm.server->send(code,"application/json; charset=utf-8",body);
}
void error(int code,const char* message) {
  StaticJsonDocument<192> doc; doc["error"]=message; doc["boot_id"]=bootId;
  jsonSend(code,doc);
}
bool localClient() {
  IPAddress remote=wm.server->client().remoteIP();
  uint32_t ip=uint32_t(remote), sta=uint32_t(WiFi.localIP()), subnet=uint32_t(WiFi.subnetMask());
  if(lanReady() && subnet && (ip&subnet)==(sta&subnet)) return true;
  uint32_t ap=uint32_t(WiFi.softAPIP()), apMask=uint32_t(IPAddress(255,255,255,0));
  if(wm.getConfigPortalActive() && (ip&apMask)==(ap&apMask)) return true;
  error(403,"local_network_only"); return false;
}
bool sameOrigin() {
  String origin=wm.server->header("Origin");
  if(origin.length() && origin!="http://"+wm.server->hostHeader()) {
    error(403,"cross_origin_request"); return false;
  }
  return true;
}
bool readJson(JsonDocument& doc) {
  if(!localClient() || !sameOrigin()) return false;
  if(!wm.server->header("Content-Type").startsWith("application/json")) { error(415,"use_application_json");return false; }
  String body=wm.server->arg("plain");
  if(body.length()>1024) {error(413,"body_too_large");return false;}
  if(deserializeJson(doc,body) || !doc.is<JsonObject>()) {error(400,"invalid_json");return false;}
  return true;
}
bool validId(const char* id) {
  size_t n=strlen(id);
  if(n==0 || n>48) return false;
  for(size_t i=0;i<n;i++) if(!isalnum((unsigned char)id[i]) && id[i]!='-' && id[i]!='_') return false;
  return true;
}
void recordSend(const Record& r,int code=200) {
  StaticJsonDocument<512> d;
  d["boot_id"]=bootId;d["request_id"]=r.id;d["state"]=rc::stateName(r.state);
  d["reason"]=r.reason;d["completed_loops"]=r.loops;
  d["execution_completed"]=r.state==rc::State::Completed;
  d["engine_running"]=engine.running();
  d["confirmation"]="output_sequence_only";
  jsonSend(code,d);
}
const char* acceptCommand(const char* cmd,const String& id,RunSource source,int& index) {
  if(updating || restartPending)return "firmware_update_in_progress";
  syncRecord();
  uint8_t hash[32];br_sha256_context digest;
  br_sha256_init(&digest);br_sha256_update(&digest,cmd,strlen(cmd));br_sha256_out(&digest,hash);
  for(unsigned i=0;i<16;i++)if(id==history[i].id) {
    index=i;return memcmp(hash,history[i].commandHash,sizeof(hash))?"request_id_conflict":nullptr;
  }
  const char* problem=rc::parse(cmd,incoming);
  if(problem)return problem;
  if(engine.running() && !incoming.stop)return "busy";
  if(incoming.stop)stop("stop_command");
  flushCloudAudit();
  index=nextRecord;Record& r=history[index];r=Record{};
  strlcpy(r.id,id.c_str(),sizeof(r.id));memcpy(r.commandHash,hash,sizeof(hash));
  if(incoming.stop)r.state=rc::State::Completed;
  else {active=index;runSource=source;runningLabel=id;engine.start(incoming,millis());r.state=engine.state;}
  nextRecord=(nextRecord+1)%16;
  return nullptr;
}
void command() {
  StaticJsonDocument<1536> d;
  if(!readJson(d)) return;
  if(updating || restartPending) {error(503,"firmware_update_in_progress");return;}
  if(!d["cmd"].is<const char*>()) {error(400,"cmd_must_be_string");return;}
  const char* cmd=d["cmd"];
  if(strlen(cmd)!=d["cmd"].as<JsonString>().size()) {error(400,"embedded_NUL");return;}
  String id;
  if(d.containsKey("request_id")) {
    if(!d["request_id"].is<const char*>() || !validId(d["request_id"])) {error(400,"invalid_request_id");return;}
    // A caller-controlled ID must be scoped to this boot, preventing replays after reset.
    if(!d["boot_id"].is<const char*>() || bootId!=d["boot_id"].as<const char*>()) {error(409,"boot_id_mismatch");return;}
    id=d["request_id"].as<const char*>();
  } else {
    if(d.containsKey("boot_id") && bootId!=d["boot_id"].as<String>()) {error(409,"boot_id_mismatch");return;}
    char generated[24];snprintf(generated,sizeof(generated),"%08lx-%08lx",(unsigned long)os_random(),(unsigned long)millis());id=generated;
  }
  int index=-1;const char* problem=acceptCommand(cmd,id,RunSource::Lan,index);
  if(problem){error(!strcmp(problem,"busy") || !strcmp(problem,"request_id_conflict")?409:400,problem);return;}
  recordSend(history[index],202);
}

void status() {
  if(!localClient()) return;
  syncRecord();
  DynamicJsonDocument d(2304);
  d["device"]=deviceName;d["hostname"]=hostName;d["version"]=VERSION;d["boot_id"]=bootId;
  d["provisioning_state"]=provisioningState;
  d["provisioning_id"]=provisioningId;
  d["wifi_connected"]=WiFi.isConnected();d["lan_ready"]=lanReady();
  d["ip"]=WiFi.localIP().toString();d["ap_ip"]=WiFi.softAPIP().toString();
  bool apActive=(WiFi.getMode() & WIFI_AP)!=0;
  d["wifi_mode"]=int(WiFi.getMode());d["ap_active"]=apActive;
  d["config_portal_active"]=wm.getConfigPortalActive();
  d["ap_ssid"]=apActive?apName:"";
  d["button_pressed"]=digitalRead(BUTTON_PIN)==LOW;
  d["gateway"]=WiFi.gatewayIP().toString();d["subnet"]=WiFi.subnetMask().toString();
  d["preferred_ssid"]=preferredSsid;
  d["wifi_attempts"]=reconnectPolicy.totalAttempts;d["retry_in_ms"]=reconnectPolicy.retryIn(millis());
  d["last_disconnect_reason"]=lastDisconnectReason;
  d["last_external_disconnect_reason"]=lastExternalDisconnectReason;
  d["wifi_associated"]=wifiAssociated;d["sdk_wifi_status"]=int(wifi_station_get_connect_status());
  d["dhcp_state"]=int(wifi_station_dhcpc_status());
  d["wifi_phy_mode"]=int(WiFi.getPhyMode());
  d["click_led_on"]=digitalRead(CLICK_LED_PIN)==LOW;
  d["network_led_on"]=digitalRead(NETWORK_LED_PIN)==LOW;
  d["recovery_phase"]=stationSettling?"reset_wait":lanReady()?"ready":wifiAssociated?"waiting_dhcp":"associating";
  d["network_state"]=lanReady()?"ready":WiFi.isConnected()?"invalid_ip_or_gateway":"connecting";
  d["mac"]=WiFi.macAddress();d["ssid"]=WiFi.SSID();d["rssi"]=WiFi.RSSI();
  d["uptime_ms"]=millis();d["free_heap"]=ESP.getFreeHeap();d["max_free_block"]=ESP.getMaxFreeBlockSize();d["flash_bytes"]=ESP.getFlashChipRealSize();
  d["state"]=rc::stateName(engine.state);d["outputs_mask"]=engine.mask;d["power_on"]=engine.power;
  d["step_index"]=engine.stepIndex;d["completed_loops"]=engine.completedLoops;
  d["request_id"]=active>=0?history[active].id:"";d["updating"]=updating;d["cloud_enabled"]=bool(cloudConfig.data.enabled);d["cloud_connected"]=cloudConnected();cloudStatus(d);
  d["clock_synced"]=clockReady();d["epoch"]=clockReady()?epochNow():0;
  d["last_time_sync"]=lastTimeSync;d["timezone"]="Asia/Shanghai";
  d["ntp_servers"]="ntp.aliyun.com, time.cloudflare.com, pool.ntp.org";
  d["storage_ready"]=automation.ready;d["storage_error"]=automation.problem;
  d["config_revision"]=automation.revision;d["automation_paused"]=automationPaused;
  d["run_source"]=engine.running()?(runSource==RunSource::Task?"task":runSource==RunSource::Cloud?"cloud":"lan"):"idle";
  d["running_label"]=engine.running()?runningLabel:"";
  if(d.overflowed()){error(500,"status_too_large");return;}
  jsonSend(200,d);
}

void uploadChunk() {
  HTTPUpload& u=wm.server->upload();
  if(u.status==UPLOAD_FILE_START) {
    updateError="";updateOK=false;
    if(!localClient() || !sameOrigin()) {updateError="forbidden";return;}
    if(wm.server->arg("boot_id")!=bootId || restartPending) {updateError="boot_id_mismatch_or_restarting";return;}
    uint32_t size=0;String sizeText=wm.server->arg("size");
    if(!rc::number(sizeText.c_str(),sizeText.c_str()+sizeText.length(),10,ESP.getFreeSketchSpace(),size) || size<64) {
      updateError="invalid_firmware_size";return;
    }
    stop("firmware_update");flushCloudAudit();updating=true;
    if(!Update.begin(size,U_FLASH)) updateError=Update.getErrorString();
    if(wm.server->hasArg("md5") && !Update.setMD5(wm.server->arg("md5").c_str())) updateError="invalid_md5";
  } else if(u.status==UPLOAD_FILE_WRITE) {
    if(updating && updateError.isEmpty() && Update.write(u.buf,u.currentSize)!=u.currentSize) updateError=Update.getErrorString();
  } else if(u.status==UPLOAD_FILE_END) {
    if(updating && updateError.isEmpty()) {
      updateOK=Update.end(false);
      if(!updateOK) updateError=Update.getErrorString();
    } else if(Update.isRunning()) Update.end(false);
    updating=false;
  } else if(u.status==UPLOAD_FILE_ABORTED) {
    if(Update.isRunning()) Update.end(false);
    updating=false;updateOK=false;updateError="upload_aborted";
  }
}
void uploadDone() {
  if(!updateOK) {error(400,updateError.isEmpty()?"missing_or_incomplete_firmware":updateError.c_str());return;}
  StaticJsonDocument<128> d;d["ok"]=true;d["restarting"]=true;jsonSend(200,d);
  wm.server->client().flush(1000); // Send the upload acknowledgement before rebooting.
  restartAt=millis()+1000;restartPending=true;
}
#include "automation_service.h"
#include "cloud_service.h"
#include "network_service.h"
#include "cloud_config_service.h"

void registerRoutes() {
  wm.server->collectHeaders("Origin","Content-Type");
  wm.server->on("/",HTTP_GET,[]{
    if(localClient()) wm.server->send_P(200,"text/html; charset=utf-8",CONTROL_PAGE);
  });
  registerAutomationRoutes();
  wm.server->on("/api/status",HTTP_GET,status);
  wm.server->on("/api/command",HTTP_POST,command);
  wm.server->on("/api/request",HTTP_GET,[]{
    if(!localClient()) return;
    if(wm.server->arg("boot_id")!=bootId) {error(409,"boot_id_mismatch");return;}
    syncRecord();String id=wm.server->arg("id");
    if(!validId(id.c_str())) {error(400,"invalid_request_id");return;}
    for(const auto& r:history) if(id==r.id) {recordSend(r);return;}
    error(404,"request_unknown_or_evicted");
  });
  wm.server->on("/api/stop",HTTP_POST,[]{
    StaticJsonDocument<192> d;if(!readJson(d))return;
    stop("user_stop");d.clear();d["ok"]=true;d["outputs_mask"]=engine.mask;jsonSend(200,d);
  });
  wm.server->on("/api/reboot",HTTP_POST,[]{
    StaticJsonDocument<192> d;if(!readJson(d))return;
    if(updating || restartPending) {error(409,"updating_or_restarting");return;}
    stop("reboot");d.clear();d["ok"]=true;jsonSend(200,d);restartAt=millis()+500;restartPending=true;
  });
  for(const char* path:{"/info","/wifi","/0wifi","/cloud","/update"})wm.server->on(path,HTTP_GET,[]{if(localClient())wm.server->send_P(200,"text/html; charset=utf-8",CONTROL_PAGE);});
  wm.server->on("/api/wifi/networks",HTTP_GET,networkScan);
  wm.server->on("/api/wifi",HTTP_POST,networkSave);
  wm.server->on("/api/cloud-history",HTTP_GET,cloudHistoryGet);
  wm.server->on("/api/cloud-config",HTTP_GET,cloudConfigGet);
  wm.server->on("/api/cloud-config",HTTP_POST,cloudConfigSave);
  for(const char* path:{"/wifisave","/param","/paramsave"})wm.server->on(path,HTTP_ANY,[]{
    if(!localClient())return;
    wm.server->sendHeader("Location","/wifi");wm.server->send(303,"text/plain; charset=utf-8","请前往无线网络设置页面");
  });
  wm.server->on("/update",HTTP_POST,uploadDone,uploadChunk);
  // WiFiManager's info page and menu link to /u. Keep that link usable,
  // while all uploads still pass through our guarded /update handler.
  wm.server->on("/u",HTTP_ANY,[]{
    if(!localClient())return;
    if(wm.server->method()!=HTTP_GET) {error(405,"use_update_endpoint");return;}
    wm.server->sendHeader("Location","/update");
    wm.server->send(302,"text/plain","Open /update");
  });
  // Disable legacy WiFiManager mutation routes; the root page remains available.
  for(const char* path:{"/restart","/exit","/close","/erase"}) {
    wm.server->on(path,HTTP_ANY,[]{error(405,"use_local_control_page");});
  }
}
void openConfig(bool fallback=false) {
  if(!fallback)stop("configuration_mode");
  fallbackPortal=fallback;
  if(wm.getConfigPortalActive())return;
  if(wm.getWebPortalActive())wm.stopWebPortal();
  int channel=WiFi.channel();if(channel>=1 && channel<=13)wm.setWiFiAPChannel(channel);
  wm.startConfigPortal(apName.c_str());
}
void setup() {
  digitalWrite(CLICK_LED_PIN,HIGH);pinMode(CLICK_LED_PIN,OUTPUT);
  digitalWrite(NETWORK_LED_PIN,HIGH);pinMode(NETWORK_LED_PIN,OUTPUT);
  digitalWrite(GATE_PIN,HIGH);pinMode(GATE_PIN,OUTPUT);
  digitalWrite(CLOCK_PIN,LOW);pinMode(CLOCK_PIN,OUTPUT);
  digitalWrite(DATA_PIN,HIGH);pinMode(DATA_PIN,OUTPUT);outputMask(0);
  digitalWrite(POWER_PIN,HIGH);pinMode(POWER_PIN,OUTPUT);
  pinMode(BUTTON_PIN,INPUT_PULLUP);
  Serial.begin(115200);
  char chip[7];snprintf(chip,sizeof(chip),"%06X",ESP.getChipId());
  deviceName=String("ESP_")+chip;hostName=String("rc-touch-")+chip;hostName.toLowerCase();apName=String("RC-Touch-")+chip;
  char boot[17];snprintf(boot,sizeof(boot),"%08lx%08lx",(unsigned long)os_random(),(unsigned long)os_random());bootId=boot;
  WiFi.persistent(false);WiFi.mode(WIFI_STA);
  // ESP8266 11n can associate with some routers without receiving DHCP.
  // Set 11g explicitly on every boot and recovery; keep DHCP and router settings.
  WiFi.setPhyMode(WIFI_PHY_MODE_11G);
  if(WiFi.getAutoConnect())WiFi.setAutoConnect(false);
  WiFi.hostname(hostName);WiFi.setAutoReconnect(false);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  disconnectEvent=WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& e){
    lastDisconnectReason=e.reason;wifiAssociated=false;dhcpChecked=false;
    if(!stationSettling && e.reason!=8 && e.reason!=3)lastExternalDisconnectReason=e.reason;
    networkStop("wifi_disconnected");
  });
  associationEvent=WiFi.onStationModeConnected([](const WiFiEventStationModeConnected&){wifiAssociated=true;associatedAt=millis();dhcpChecked=false;});
  addressEvent=WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP&){wifiAssociated=true;});
  wm.setDebugOutput(false);wm.setHostname(hostName.c_str());wm.setTitle("RC-Touch LAN");
  wm.allowBackgroundReconnect();
  wm.setConfigPortalBlocking(false);wm.setConfigPortalTimeout(0);wm.setConnectTimeout(60);wm.setSaveConnectTimeout(30);wm.setCleanConnect(true);
  wm.setRestorePersistent(false);wm.setDisableConfigPortal(false);wm.setBreakAfterConfig(true);
  wm.setSaveConfigCallback([]{credentialsChanged=true;});
  wm.setShowPassword(false);wm.setShowInfoErase(false);wm.setShowInfoUpdate(true);
  wm.setWiFiAutoReconnect(false);wm.setWebServerCallback(registerRoutes);
  const char* menu[]={"wifi","info","update"};wm.setMenu(menu,3);
  wm.beginLocal();
  automation.begin();cloudAudit.begin(automation.ready);cloudConfig.begin(ESP.getChipId());
  {
    std::unique_ptr<ProvisioningBlob> profile(new(std::nothrow) ProvisioningBlob);
    if(profile){
      memcpy_P(profile.get(),&firmwareProvision,sizeof(*profile));
      provisioningId=profile->crc;
      provisioningState=applyProvisioning(*profile,ESP.getChipId(),cloudConfig,[](const char* ssid,const char* password){
        station_config cfg{},saved{};
        memcpy(cfg.ssid,ssid,strlen(ssid));memcpy(cfg.password,password,strlen(password));
        if(!wifi_station_set_config(&cfg)||!wifi_station_get_config_default(&saved))return false;
        return !memcmp(cfg.ssid,saved.ssid,sizeof(cfg.ssid))&&!memcmp(cfg.password,saved.password,sizeof(cfg.password));
      });
      memset(profile.get(),0,sizeof(*profile));
    }else provisioningState="memory_unavailable";
  }
  settimeofday_cb([](bool fromSntp){if(fromSntp){timeSynced=true;lastTimeSync=epochNow();}});
  sntp_servermode_dhcp(0);
  configTime("CST-8","ntp.aliyun.com","time.cloudflare.com","pool.ntp.org");
  cloudSetup();
  loadPreferredNetwork();
  wm.startWebPortal();
  reconnectPolicy.start(millis());
  if(preferredSsid.isEmpty())openConfig(true);else retryNetwork(true);
  // SDK timer, independent of the HTTP loop; no allocation/networking in the callback.
  actionTimer.attach_ms(1,[]{engine.tick(millis());});
  Serial.printf("\nRC-Touch LAN %s / %s / IP %s\n",VERSION,deviceName.c_str(),WiFi.localIP().toString().c_str());
}
void loop() {
  wm.process();syncRecord();flushCloudAudit();
  processStationRecovery();
  uint32_t now=millis();
  if(restartPending && int32_t(now-restartAt)>=0) {stop("reboot");ESP.restart();return;}
  if(credentialsChanged) {
    credentialsChanged=false;loadPreferredNetwork();
    reconnectPolicy.start(now);
  }
  bool connected=lanReady();
  if(connected && !lastLanReady)configTime("CST-8","ntp.aliyun.com","time.cloudflare.com","pool.ntp.org");
  if(lastLanReady && !connected)networkStop("invalid_ip_or_gateway");
  lastLanReady=connected;
  bool waitingForDhcp=wifiAssociated && !connected && now-associatedAt<60000;
  auto decision=reconnectPolicy.tick(now,connected,wm.getConfigPortalActive(),fallbackPortal,
                                    updating||restartPending||stationSettling||waitingForDhcp);
  if(connected) {
    if(decision.closePortal && !engine.running()) {
      // WiFiManager shutdown destroys its HTTP server. Cancel outputs before it can yield.
      stop("network_portal_transition");
      wm.stopConfigPortal();fallbackPortal=false;WiFi.persistent(false);
    }
    // WiFiManager closes the initial AP server after successful provisioning.
    // Re-open a station web portal immediately; keep it running while connected.
    if(!wm.getConfigPortalActive() && !wm.getWebPortalActive())wm.startWebPortal();
    if(!mdnsStarted) {mdnsStarted=MDNS.begin(hostName.c_str());if(mdnsStarted)MDNS.addService("http","tcp",80);}
  } else {
    if(mdnsStarted) {MDNS.close();mdnsStarted=false;}
    if(decision.openPortal)openConfig(true);
    if(decision.retry)retryNetwork(decision.resetStation);
  }
  if(mdnsStarted)MDNS.update();
  // Active-low LED: the config AP takes priority over the LAN-ready light.
  bool configActive=wm.getConfigPortalActive() && (WiFi.getMode() & WIFI_AP);
  digitalWrite(NETWORK_LED_PIN,configActive?((now/100)&1):connected?LOW:((now/500)&1));
  static uint32_t pressedAt=0;static bool pressed=false,handled=false;
  if(digitalRead(BUTTON_PIN)==LOW) {
    if(!pressed) {pressed=true;handled=false;pressedAt=now;}
    if(!handled && now-pressedAt>=3000 && !updating && !restartPending) {handled=true;openConfig();}
  } else {pressed=false;handled=false;}
  tickAutomation();
  cloudTick();
  delay(0);
}
