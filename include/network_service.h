#pragma once
void networkScan() {
  if(!localClient())return;
  if(engine.running() || updating || restartPending){error(409,"stop_before_wifi_scan");return;}
  if(wm.server->arg("refresh")=="1" && WiFi.scanComplete()!=WIFI_SCAN_RUNNING) {
    WiFi.scanDelete();WiFi.scanNetworks(true,false);
  }
  int count=WiFi.scanComplete();DynamicJsonDocument d(2048);
  d["scanning"]=count==WIFI_SCAN_RUNNING;auto list=d.createNestedArray("networks");
  for(int i=0;i<count && list.size()<12;i++) {
    String ssid=WiFi.SSID(i);if(ssid.isEmpty())continue;
    bool duplicate=false;for(JsonObject old:list)if(old["ssid"].as<String>()==ssid){duplicate=true;break;}
    if(duplicate)continue;
    auto item=list.createNestedObject();item["ssid"]=ssid;item["rssi"]=WiFi.RSSI(i);item["secured"]=WiFi.encryptionType(i)!=ENC_TYPE_NONE;
  }
  jsonSend(200,d);if(count>=0)WiFi.scanDelete();
}
void networkSave() {
  DynamicJsonDocument d(512);if(!readJson(d))return;
  if(updating || restartPending){error(409,"updating_or_restarting");return;}
  if(!d["ssid"].is<const char*>() || !d["password"].is<const char*>() || !d["open"].is<bool>()){error(400,"invalid_wifi_ssid");return;}
  String ssid=d["ssid"].as<String>(),password=d["password"].as<String>();
  if(ssid.isEmpty() || ssid.length()>32 || ssid.length()!=d["ssid"].as<JsonString>().size()){error(400,"invalid_wifi_ssid");return;}
  if(password.length()!=d["password"].as<JsonString>().size()){error(400,"invalid_wifi_password");return;}
  bool open=d["open"].as<bool>();
  if(open)password="";
  else if(password.isEmpty() && ssid==preferredSsid)password=preferredPassword;
  bool hexKey=password.length()==64;
  if(hexKey)for(unsigned i=0;i<64;i++)if(!isxdigit((unsigned char)password[i]))hexKey=false;
  if(!open && !((password.length()>=8 && password.length()<=63)||hexKey)){error(400,"invalid_wifi_password");return;}
  bool changed=ssid!=preferredSsid || password!=preferredPassword || !lanReady();
  if(changed){stop("wifi_reconfigure");fallbackPortal=true;wm.queueNetwork(ssid,password);}
  d.clear();d["ok"]=true;d["connecting"]=changed;jsonSend(200,d);
}
void writeCloudHistory(JsonResponseWriter& writer) {
  writer.text("{\"entries\":[");bool comma=false;CloudAuditEntry entry;
  for(unsigned i=0;i<CloudAuditLog::SLOTS;i++)if(cloudAudit.latest(i,entry)) {
    if(comma)writer.text(",");
    comma=true;
    StaticJsonDocument<768> d;d["time"]=entry.time;d["finished_at"]=entry.finished;d["cmd"]=entry.command;
    d["state"]=rc::stateName(rc::State(entry.state));d["source"]=entry.source?"task":"command";d["loops"]=entry.loops;
    writer.document(d);
  }
  writer.text("]}");
}
void cloudHistoryGet() {
  if(!localClient())return;
  JsonResponseWriter count(false);writeCloudHistory(count);
  JsonResponseWriter body(true);if(!body.ready()){error(503,"device_busy");return;}
  beginJsonResponse(count.length);writeCloudHistory(body);body.finish();
}
