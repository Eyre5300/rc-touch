#pragma once
const char* kindName(rc::Schedule kind) {
  switch(kind){case rc::Schedule::Daily:return "daily";case rc::Schedule::Weekly:return "weekly";case rc::Schedule::Interval:return "interval";default:return "once";}
}
void taskJson(JsonObject o,const rc::SavedTask& t,uint32_t now) {
  o["id"]=t.id;o["name"]=t.name;o["action_id"]=t.actionId;o["type"]=kindName(t.kind);
  o["enabled"]=bool(t.enabled);o["start_at"]=t.start;o["seconds_of_day"]=t.secondsOfDay;
  o["weekdays"]=t.weekdays;o["interval_s"]=t.interval;o["jitter_s"]=t.jitter;o["last_due"]=t.lastDue;
  uint32_t due=now?rc::nextOccurrence(t,std::max(t.lastDue,now-1)):0;
  o["next_at"]=due?due+rc::jitterFor(t,due):0;
}
// Count first, then send bounded, coalesced blocks with Content-Length. Sending
// each punctuation/record separately exhausts scarce TCP packet buffers.
class JsonResponseWriter {
 public:
  explicit JsonResponseWriter(bool sending):sending(sending),buffer(sending?new(std::nothrow) uint8_t[768]:nullptr){}
  size_t length=0;
  bool ready()const{return !sending || bool(buffer);}
  size_t write(uint8_t value){return write(&value,1);}
  size_t write(const uint8_t* data,size_t size){
    length+=size;if(!sending)return size;
    if(!buffer || failed)return 0;
    size_t accepted=0;
    while(accepted<size){size_t n=std::min(size-accepted,size_t(768-used));memcpy(buffer.get()+used,data+accepted,n);used+=n;accepted+=n;if(used==768 && !flush())return accepted;}
    return accepted;
  }
  void text(const String& value){write(reinterpret_cast<const uint8_t*>(value.c_str()),value.length());}
  void document(const JsonDocument& d){if(sending)serializeJson(d,*this);else length+=measureJson(d);}
  bool flush(){if(failed)return false;if(!used)return true;auto client=wm.server->client();if(client.write(buffer.get(),used)!=used){failed=true;client.stop();return false;}used=0;return true;}
  void finish(){if(flush())wm.server->client().flush(1000);}
 private: bool sending,failed=false;size_t used=0;std::unique_ptr<uint8_t[]> buffer;
};
void writeConfiguration(JsonResponseWriter& writer,uint32_t now) {
  writer.text(String("{\"revision\":")+automation.revision+",\"actions\":[");
  bool comma=false;
  for(const auto& a:automation.data.actions)if(a.id) {
    if(comma)writer.text(",");
    comma=true;
    StaticJsonDocument<768> d;d["id"]=a.id;d["name"]=a.name;d["cmd"]=a.command;writer.document(d);
  }
  writer.text("],\"tasks\":[");comma=false;
  for(const auto& t:automation.data.tasks)if(t.id) {
    if(comma)writer.text(",");
    comma=true;
    StaticJsonDocument<1024> d;taskJson(d.to<JsonObject>(),t,now);writer.document(d);
  }
  writer.text("],\"cloud_tasks\":[");comma=false;
  for(unsigned i=0;i<rc::CLOUD_SLOTS;i++)if(automation.data.cloudCommands[i][0]) {
    if(comma)writer.text(",");
    comma=true;
    rc::SavedTask t;char cmd[257];const char* issue=rc::parseCloudTask(automation.data.cloudCommands[i],i,t,cmd,sizeof(cmd));
    StaticJsonDocument<1024> d;
    if(!issue){t.lastDue=automation.data.cloudLastDue[i];taskJson(d.to<JsonObject>(),t,now);}
    d["slot"]=i;d["valid"]=!issue;d["raw"]=automation.data.cloudCommands[i];writer.document(d);
  }
  writer.text("]}");
}
void beginJsonResponse(size_t length){
  wm.server->keepAlive(false);wm.server->client().setNoDelay(false);
  wm.server->setContentLength(length);wm.server->sendHeader("Cache-Control","no-store");
  wm.server->send(200,"application/json; charset=utf-8","");
}
void configGet() {
  if(!localClient())return;
  uint32_t now=clockReady()?epochNow():0;
  JsonResponseWriter count(false);writeConfiguration(count,now);
  JsonResponseWriter body(true);if(!body.ready()){error(503,"device_busy");return;}
  beginJsonResponse(count.length);writeConfiguration(body,now);body.finish();
}
bool writableConfig(JsonDocument& d) {
  if(!readJson(d))return false;
  if(!automation.ready){error(503,automation.problem);return false;}
  if(engine.running() || updating || restartPending){error(409,"stop_before_saving");return false;}
  if(!d["revision"].is<uint32_t>() || d["revision"].as<uint32_t>()!=automation.revision){error(409,"config_changed_reload");return false;}
  return true;
}
bool copyJsonText(JsonVariantConst v,char* dest,size_t cap,bool allowEmpty=false) {
  if(!v.is<const char*>())return false;
  JsonString s=v.as<JsonString>();
  if(s.size()>=cap || (!allowEmpty && !s.size()) || s.size()!=strlen(s.c_str()))return false;
  memcpy(dest,s.c_str(),s.size()+1);return true;
}
void savedReply(uint32_t id) {StaticJsonDocument<192> d;d["ok"]=true;d["id"]=id;d["revision"]=automation.revision;jsonSend(200,d);}
void actionSave() {
  DynamicJsonDocument d(1024);if(!writableConfig(d))return;
  if(!d["id"].is<uint32_t>()){error(400,"invalid_id");return;}
  uint32_t id=d["id"];if(!id || id>0x7fffffffu){error(400,"invalid_id");return;}
  int index=rc::findAction(automation.data,id);
  if(index<0)for(unsigned i=0;i<rc::ACTION_SLOTS;i++)if(!automation.data.actions[i].id){index=i;break;}
  if(index<0){error(409,"action_limit_16");return;}
  auto old=automation.data.actions[index];rc::SavedAction a{};
  if(d["delete"]==true) {
    for(const auto& t:automation.data.tasks)if(t.id && t.actionId==id){error(409,"action_used_by_task");return;}
  } else {
    a.id=id;
    if(!copyJsonText(d["name"],a.name,sizeof(a.name)) || !copyJsonText(d["cmd"],a.command,sizeof(a.command))){error(400,"invalid_action_name_or_command");return;}
    const char* issue=rc::parse(a.command,incoming);
    if(issue || incoming.stop){error(400,issue?issue:"cannot_save_stop_as_action");return;}
  }
  automation.data.actions[index]=a;
  if(!automation.save()){automation.data.actions[index]=old;error(500,automation.problem);return;}
  savedReply(id);
}
void taskSave() {
  DynamicJsonDocument d(1024);if(!writableConfig(d))return;
  if(!d["id"].is<uint32_t>()){error(400,"invalid_id");return;}
  uint32_t id=d["id"];if(!id || id>0x7fffffffu){error(400,"invalid_id");return;}
  int index=-1;
  for(unsigned i=0;i<rc::TASK_SLOTS;i++)if(automation.data.tasks[i].id==id){index=i;break;}
  if(index<0)for(unsigned i=0;i<rc::TASK_SLOTS;i++)if(!automation.data.tasks[i].id){index=i;break;}
  if(index<0){error(409,"task_limit_16");return;}
  const auto& old=automation.data.tasks[index];rc::SavedTask t{};char power=0;
  if(d["delete"]!=true) {
    t.id=id;
    for(const char* k:{"action_id","start_at","seconds_of_day","weekdays","interval_s","jitter_s"})if(!d[k].is<uint32_t>()){error(400,"invalid_task_number");return;}
    if(!d["enabled"].is<bool>() || !d["type"].is<const char*>() || !copyJsonText(d["name"],t.name,sizeof(t.name)) || d["weekdays"].as<uint32_t>()>127 || d["jitter_s"].as<uint32_t>()>86400){error(400,"invalid_task_fields");return;}
    const char* kind=d["type"];
    if(!strcmp(kind,"once"))t.kind=rc::Schedule::Once;
    else if(!strcmp(kind,"daily"))t.kind=rc::Schedule::Daily;
    else if(!strcmp(kind,"weekly"))t.kind=rc::Schedule::Weekly;
    else if(!strcmp(kind,"interval"))t.kind=rc::Schedule::Interval;
    else {error(400,"invalid_schedule_type");return;}
    t.actionId=d["action_id"];t.start=d["start_at"];t.secondsOfDay=d["seconds_of_day"];
    t.weekdays=d["weekdays"];t.interval=d["interval_s"];t.jitter=d["jitter_s"];t.enabled=d["enabled"].as<bool>();
    t.lastDue=old.id==id?old.lastDue:0;
    if(d.containsKey("usb_power")){
      if(t.actionId || !d["usb_power"].is<bool>()){error(400,"invalid_power_task");return;}
      power=d["usb_power"].as<bool>()?'Q':'P';
    }
    if(t.enabled && t.kind==rc::Schedule::Once && clockReady() && t.start<epochNow()){error(400,"one_time_task_is_in_the_past");return;}
  }
  if(const char* issue=automation.saveTaskChange(index,t,power)){
    const int code=!strcmp(issue,"action_limit_16")?409:!strncmp(issue,"invalid_",8)?400:500;
    error(code,issue);return;
  }
  taskCursors[index]={};savedReply(id);
}
void resetTaskCursors() {
  for(auto& c:taskCursors)c={};
  for(auto& c:cloudCursors)c={};
}
void tickAutomation() {
  if(!clockReady() || !automation.ready || automationPaused || updating || restartPending)return;
  uint32_t now=epochNow();
  // Arm even when busy, so a command spanning the due time does not hide it.
  for(unsigned i=0;i<rc::TASK_SLOTS;i++) {
    auto& t=automation.data.tasks[i];if(!t.id || !t.enabled)continue;
    if(!taskCursors[i].armedAt)taskCursors[i].arm(t,now);
    if(!taskCursors[i].due(t,now) || engine.running())continue;
    int action=rc::findAction(automation.data,t.actionId);if(action<0)continue;
    uint32_t due=taskCursors[i].next;
    if(!automation.claim(t.id,due)){automationPaused=true;return;}
    taskCursors[i].consumed(t);
    char id[49];snprintf(id,sizeof(id),"task-%lu-%lu",(unsigned long)t.id,(unsigned long)due);
    int record=-1;
    if(!acceptCommand(automation.data.actions[action].command,id,RunSource::Task,record))runningLabel=t.name;
  }
  for(unsigned i=0;i<rc::CLOUD_SLOTS;i++) {
    const char* raw=automation.data.cloudCommands[i];if(!*raw)continue;
    rc::SavedTask t;char cmd[257];if(rc::parseCloudTask(raw,i,t,cmd,sizeof(cmd)))continue;
    t.lastDue=automation.data.cloudLastDue[i];if(!t.enabled)continue;
    if(!cloudCursors[i].armedAt)cloudCursors[i].arm(t,now);
    if(!cloudCursors[i].due(t,now) || engine.running())continue;
    uint32_t due=cloudCursors[i].next;
    if(!automation.claim(t.id,due)){automationPaused=true;return;}
    cloudCursors[i].consumed(t);
    char id[49];snprintf(id,sizeof(id),"cloudtask-%u-%lu",i,(unsigned long)due);
    int record=-1;if(!acceptCommand(cmd,id,RunSource::Task,record)){runningLabel=t.name;trackCloudAudit(cmd,record,1);}
  }
}
void registerAutomationRoutes() {
  for(const char* path:{"/actions","/tasks"})wm.server->on(path,HTTP_GET,[]{if(localClient())wm.server->send_P(200,"text/html; charset=utf-8",CONTROL_PAGE);});
  wm.server->on("/api/config",HTTP_GET,configGet);
  wm.server->on("/api/actions",HTTP_POST,actionSave);
  wm.server->on("/api/tasks",HTTP_POST,taskSave);
  wm.server->on("/api/power",HTTP_POST,[]{
    StaticJsonDocument<192> d;if(!readJson(d))return;
    if(updating || restartPending){error(409,"updating_or_restarting");return;}
    if(!d["on"].is<bool>()){error(400,"on_must_be_boolean");return;}
    bool on=d["on"];stop("power_switch");engine.power=on;outputPower(on);
    d.clear();d["ok"]=true;d["power_on"]=on;jsonSend(200,d);
  });
  wm.server->on("/api/automation",HTTP_POST,[]{
    StaticJsonDocument<192> d;if(!readJson(d))return;
    if(updating || restartPending){error(409,"updating_or_restarting");return;}
    if(!d["paused"].is<bool>()){error(400,"paused_must_be_boolean");return;}
    automationPaused=d["paused"];resetTaskCursors();
    if(automationPaused)stop("automation_paused");
    d.clear();d["ok"]=true;d["paused"]=automationPaused;jsonSend(200,d);
  });
  wm.server->on("/api/storage/init",HTTP_POST,[]{
    StaticJsonDocument<192> d;if(!readJson(d))return;
    if(engine.running() || updating || restartPending){error(409,"stop_before_saving");return;}
    if(d["confirm"]!="ERASE_TASK_STORAGE"){error(400,"confirmation_required");return;}
    automationPaused=true;flushCloudAudit();
    if(!LittleFS.begin()){error(503,"storage_mount_failed");return;}
    // Reset automation only. Network settings and per-device cloud identity survive.
    for(const char* path:{"/auto-a","/auto-b","/auto-new","/auto-log","/ch-new"})if(LittleFS.exists(path)&&!LittleFS.remove(path)){error(500,"storage_write_failed");return;}
    for(unsigned i=0;i<CloudAuditLog::SLOTS;i++){char path[16];snprintf(path,sizeof(path),"/ch-%02u",i);if(LittleFS.exists(path)&&!LittleFS.remove(path)){error(500,"storage_write_failed");return;}}
    for(auto& a:automation.data.actions)a={};
    for(auto& t:automation.data.tasks)t={};
    memset(automation.data.cloudCommands,0,sizeof(automation.data.cloudCommands));
    memset(automation.data.cloudLastDue,0,sizeof(automation.data.cloudLastDue));
    memset(automation.data.cloudPassword,0,sizeof(automation.data.cloudPassword));
    automation.revision=0;
    if(!automation.begin() || !automation.save()){error(500,automation.problem);return;}
    cloudAudit.begin(true);
    resetTaskCursors();savedReply(0);
  });
}
