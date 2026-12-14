const device='ESP_'+(0x123456).toString(16);
const fs=require('fs'),path=require('path'),assert=require('assert');
const {chromium}=require(process.env.PLAYWRIGHT_MODULE||'playwright');
const embedded=file=>fs.readFileSync(path.join(__dirname,'..',file),'utf8').split('R"HTML(')[1].split(')HTML"')[0];
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM_PATH||chromium.executablePath()});
 try{
  fs.mkdirSync(path.join(__dirname,'artifacts'),{recursive:true});
  const context=await browser.newContext({viewport:{width:1280,height:900},locale:'zh-CN',timezoneId:'America/Los_Angeles'});
  const page=await context.newPage(),errors=[];
  page.on('pageerror',e=>errors.push(e.message));page.on('dialog',d=>d.accept());
  let acceptedAt=0,finishedAt=0,readCount=0,replyLag=0,otherActive=false;
  const sent=[];
  let cfg={revision:0,actions:[],tasks:[],cloud_tasks:[]},boot='boot1',state='idle',last=null,posts=0,power=true,powerPosts=0,drop=false,reset=false,reject=false,paused=false,synced=true,uploaded=false,uploadReject=false,uploadCount=0;
  let cloudCfg={revision:0,enabled:false,configured:false,product_id:'',device_name:device,has_token:false,expires_at:0,storage_ready:true},savedToken='',cloudPosts=0;
  const now=1796202000;
  await context.route('http://rc.test/**',async route=>{
   const req=route.request(),u=new URL(req.url()),method=req.method();
   const json=(x,status=200)=>route.fulfill({status,contentType:'application/json',body:JSON.stringify(x)});
   if(['/','/actions','/tasks','/info','/wifi','/0wifi','/cloud','/update'].includes(u.pathname)&&method==='GET')return route.fulfill({contentType:'text/html',body:embedded('include/web_page.h')});
   if(u.pathname==='/api/status')return json({boot_id:boot,device:device,version:'1.3.4',uptime_ms:3600000,last_time_sync:1796201900,mac:Array(6).fill('00').join(':'),gateway:'10.77.0.1',ip:'10.77.0.25',rssi:-40,wifi_connected:true,lan_ready:true,config_portal_active:false,ap_active:false,ap_ssid:'RC-Touch-'+device.slice(4),ap_ip:'192.168.4.1',ssid:'ExampleWiFi',state,outputs_mask:0,power_on:power,cloud_enabled:true,cloud_connected:false,cloud_error:'mqtt_login_unconfirmed_-4',clock_synced:synced,epoch:synced?now:0,storage_ready:true,automation_paused:paused});
   if(u.pathname==='/api/cloud-history')return json({entries:[{time:now,cmd:'NOW_0S01,1D01_2',state:'completed',source:'command'}]});
   if(u.pathname==='/api/wifi/networks')return json({scanning:false,networks:[{ssid:'ExampleWiFi',rssi:-40,secured:true}]});
   if(u.pathname==='/api/wifi'){assert.equal(req.postDataJSON().ssid,'ExampleWiFi');return json({ok:true,connecting:false});}
   if(u.pathname==='/api/cloud-config'){
    if(method==='GET')return json(cloudCfg);
    const data=req.postDataJSON();cloudPosts++;assert.equal(data.revision,cloudCfg.revision);if(data.token)savedToken=data.token;
    cloudCfg={...cloudCfg,revision:cloudCfg.revision+1,enabled:data.enabled,product_id:data.product_id,device_name:data.device_name,has_token:!!savedToken,configured:!!savedToken,expires_at:2114380800};return json({ok:true,reconnecting:true});
   }
   if(u.pathname==='/api/config')return json(cfg);
   if(u.pathname==='/api/actions'||u.pathname==='/api/tasks'){
    const d=req.postDataJSON();if(d.revision!==cfg.revision)return json({error:'config_changed_reload'},409);
    const key=u.pathname.endsWith('actions')?'actions':'tasks';
    if(key==='tasks'&&Object.hasOwn(d,'usb_power')){
     assert.strictEqual(d.action_id,0);assert.equal(typeof d.usb_power,'boolean');
     const name=d.usb_power?'USB-A 通电':'USB-A 断电',cmd=d.usb_power?'NOW_0Q01_1':'NOW_0P01_1';
     let row=cfg.actions.find(a=>a.name===name&&a.cmd===cmd);
     if(!row){row={id:2147483647-cfg.actions.length,name,cmd};cfg.actions.push(row);}
     d.action_id=row.id;delete d.usb_power;
    }
    if(d.delete&&key==='actions'&&cfg.tasks.some(t=>t.action_id===d.id))return json({error:'action_used_by_task'},409);
    cfg[key]=cfg[key].filter(x=>x.id!==d.id);if(!d.delete){delete d.revision;cfg[key].push(d);}cfg.revision++;return json({ok:true,revision:cfg.revision,id:d.id});
   }
   if(u.pathname==='/api/command'){acceptedAt=Date.now();posts++;last=req.postDataJSON();sent.push({...last,time:acceptedAt});if(reject)return json({error:'busy'},409);state='running';if(reset){boot='boot2';state='idle';return route.abort('timedout');}if(drop)return route.abort('timedout');return json({boot_id:boot,request_id:last.request_id,state},202);}
   if(u.pathname==='/api/request'){
    readCount++;
    if(replyLag)await new Promise(resolve=>setTimeout(resolve,replyLag));
    if(Date.now()-acceptedAt<201)return json({boot_id:boot,request_id:last.request_id,state:'running',execution_completed:false,completed_loops:0});
    finishedAt=Date.now();state='completed';return json({boot_id:boot,request_id:last.request_id,state,execution_completed:true,engine_running:otherActive,completed_loops:1});}
   if(u.pathname==='/api/stop'){state='cancelled';return json({ok:true,outputs_mask:0});}
   if(u.pathname==='/api/power'){powerPosts++;power=req.postDataJSON().on;state='cancelled';return json({ok:true,power_on:power});}
   if(u.pathname==='/api/automation'){paused=req.postDataJSON().paused;return json({ok:true,paused});}
   if(u.pathname==='/update'&&method==='GET')return route.fulfill({contentType:'text/html',body:embedded('src/main.cpp')});
   if(u.pathname==='/update'&&method==='POST'){assert.equal(u.searchParams.get('boot_id'),boot);uploaded=true;boot='boot-updated-'+(++uploadCount);if(uploadReject)return json({error:'test_update_rejected'},500);return json({ok:true,restarting:true});}
   return route.fulfill({status:200,body:'Config'});
  });
  await page.goto('http://rc.test/');await page.getByText('已连接局域网',{exact:true}).waitFor();
  assert.equal(await page.locator('#ports button').count(),16);
  await page.locator('#ports button').first().click();
  assert(await page.locator('#ports button').nth(1).isEnabled());
  await page.getByText('输出序列执行完成。',{exact:true}).waitFor();
  assert(!(await page.locator('#ports button').nth(1).isDisabled()));
  assert(finishedAt-acceptedAt>=201 && finishedAt-acceptedAt<850 && readCount<=5);
  console.log('PASS: single click completion confirmation',finishedAt-acceptedAt,'ms, status reads',readCount);
  assert.equal(posts,1);assert.equal(last.cmd,'NOW_0S01_1');
  drop=true;await page.getByRole('button',{name:'USB15',exact:true}).click();await page.getByText('输出序列执行完成。',{exact:true}).waitFor();assert.equal(posts,2);drop=false;
  await page.locator('#power').click();assert.equal(powerPosts,1);assert.equal(power,false);await page.waitForFunction(()=>document.getElementById('power').getAttribute('aria-pressed')==='false');assert.equal(await page.locator('#power').getAttribute('aria-pressed'),'false');assert((await page.locator('#power').getAttribute('class')).includes('is-off'));assert.equal((await page.locator('#power').innerText()).trim(),'USB-A 电源');
  await page.getByRole('link',{name:'动作管理',exact:true}).click();await page.getByRole('button',{name:'＋ 添加动作',exact:true}).click();
  await page.locator('#actionName').fill('依次点击 USB0、USB1、USB2');await page.locator('#steps input').first().fill('10000');
  await page.locator('#addStep').click();await page.locator('#steps input').nth(1).fill('5000');
  await page.locator('#addStep').click();await page.locator('#steps input').nth(2).fill('10000');
  await page.locator('#saveAction').click();await page.waitForFunction(()=>document.getElementById('actionDirty').textContent==='');
  assert.equal(cfg.actions.length,1);assert.equal(cfg.actions[0].cmd,'NOW_0S2710,1S1388,2S2710_1');
  await page.screenshot({path:path.join(__dirname,'artifacts/actions-desktop.png'),fullPage:true});
  await page.reload();await page.locator('#actionList button').first().click();assert.equal(await page.locator('#steps tr').count(),3);assert.equal(await page.locator('#actionName').inputValue(),'依次点击 USB0、USB1、USB2');
  await page.locator('#testAction').click();await page.getByText('输出序列执行完成。',{exact:true}).waitFor();assert.equal(posts,3);
  await page.getByRole('link',{name:'任务管理',exact:true}).click();await page.locator('#newTask').click();
  await page.locator('#taskName').fill('每天早上执行');await page.locator('#taskType').selectOption('weekly');await page.locator('#taskDate').fill('2026-12-03');await page.locator('#taskTime').fill('08:30:00');
  for(const checkbox of await page.locator('#weekdays input').all())await checkbox.uncheck();await page.locator('#weekdays input[value="1"]').check();await page.locator('#weekdays input[value="3"]').check();await page.locator('#taskJitter').fill('15');
  await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');
  assert.equal(cfg.tasks.length,1);assert.equal(cfg.tasks[0].weekdays,10);assert.equal(cfg.tasks[0].start_at,Date.parse('2026-12-03T08:30:00+08:00')/1000);assert.equal(cfg.tasks[0].seconds_of_day,30600);assert.equal(cfg.tasks[0].jitter_s,15);
  await page.screenshot({path:path.join(__dirname,'artifacts/tasks-desktop.png'),fullPage:true});
  await page.reload();await page.locator('#taskList button').first().click();assert.equal(await page.locator('#taskTime').inputValue(),'08:30:00');assert.equal(await page.locator('#taskType').inputValue(),'weekly');
  await page.locator('#taskType').selectOption('interval');await page.locator('#taskInterval').fill('120');await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');assert.equal(cfg.tasks[0].interval_s,120);
  await page.locator('#pauseAutomation').click();await page.getByText('恢复全部任务',{exact:true}).waitFor();assert(paused);await page.locator('#pauseAutomation').click();await page.getByText('暂停全部任务',{exact:true}).waitFor();assert(!paused);
  synced=false;await page.getByText('等待时间同步，定时任务暂不执行',{exact:true}).waitFor();synced=true;
  await page.getByRole('link',{name:'动作管理',exact:true}).click();await page.locator('#actionList button').first().click();await page.locator('#deleteAction').click();await page.getByText('此动作仍被任务使用，请先删除相关任务。',{exact:true}).waitFor();assert.equal(cfg.actions.length,1);
  // Optimistic concurrency refuses to overwrite changes made in another tab.
  cfg.revision++;await page.locator('#saveAction').click();await page.getByText('其他页面或原厂应用 已修改配置，请先重新载入。',{exact:true}).waitFor();assert.equal(cfg.actions.length,1);
  await page.getByRole('link',{name:'设备控制',exact:true}).click();reject=true;await page.getByRole('button',{name:'USB1',exact:true}).click();await page.getByText('设备正在执行，请先停止或等待。',{exact:true}).waitFor();assert.equal(posts,4);reject=false;
  reset=true;await page.getByRole('button',{name:'USB2',exact:true}).click();await page.getByText('设备已重启，上一请求结果无法确认，请检查实物。',{exact:true}).waitFor();assert.equal(posts,5);reset=false;
  await page.locator('#stop').click();await page.getByText('当前动作已停止，点击输出已释放。',{exact:true}).waitFor();
  await page.setViewportSize({width:390,height:844});
  for(const tab of ['device','actions','tasks']){await page.locator('[data-page="'+tab+'"]').click();assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);await page.screenshot({path:path.join(__dirname,'artifacts/'+tab+'-mobile.png'),fullPage:true});}
  await page.getByRole('link',{name:'任务管理',exact:true}).click();await page.locator('#taskList button').first().click();
  await page.locator('#taskType').selectOption('daily');assert(await page.locator('#weekdaySection').isVisible());
  assert.deepEqual(await page.locator('#weekdays input').evaluateAll(xs=>xs.map(x=>x.value)),['1','2','3','4','5','6','0']);
  await page.locator('#taskJitter').fill('2');await page.locator('#taskJitterUnit').selectOption('3600');await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');assert.equal(cfg.tasks[0].jitter_s,7200);assert.equal(cfg.tasks[0].weekdays,10);
  await page.reload();await page.locator('#taskList button').first().click();assert.equal(await page.locator('#taskJitter').inputValue(),'2');assert.equal(await page.locator('#taskJitterUnit').inputValue(),'3600');
  await page.locator('#reloadCloudHistory').click();await page.getByText('USB0 单击（等待 1 毫秒） → USB1 双击（等待 1 毫秒），循环 2 轮',{exact:true}).waitFor();
  await page.getByRole('link',{name:'设备控制',exact:true}).click();assert(await page.locator('#rawCommand').isVisible());assert.equal(await page.locator('#commandHelp').getAttribute('open'),null);assert.equal(await page.locator('footer').count(),0);
  assert(!/校时独立|ESP Flash|局域网 API|mqtt_login_unconfirmed|\bcompleted\b/.test(await page.locator('body').innerText()));
  for(const route of ['/info','/wifi','/update']){
    await page.goto('http://rc.test'+route);await page.waitForFunction(()=>document.getElementById('deviceLine').textContent.includes('1.3.4'));assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    if(route==='/wifi'){await page.locator('#scanWifi').click();await page.locator('.network-choice').click();await page.locator('#saveWifi').click();await page.getByText('当前网络设置已保存，设备保持连接。',{exact:true}).waitFor();}
    await page.screenshot({path:path.join(__dirname,'artifacts/'+route.slice(1)+'-mobile.png'),fullPage:true});
    await page.setViewportSize({width:1280,height:900});await page.screenshot({path:path.join(__dirname,'artifacts/'+route.slice(1)+'-desktop.png'),fullPage:true});await page.setViewportSize({width:390,height:844});
  }
  await page.goto('http://rc.test/cloud');await page.locator('#saveCloud').waitFor();await page.waitForFunction(()=>!document.getElementById('saveCloud').disabled);
  assert.equal(await page.locator('#cloudDevice').inputValue(),device);assert.equal(await page.locator('#cloudToken').getAttribute('type'),'password');
  const secret='version=2018-10-31&res=products%2Fexample%2Fdevices%2F'+device+'&et=2114380800&method=sha256&sign=dGVzdA%3D%3D';
  await page.locator('#cloudProduct').fill('example');await page.locator('#cloudToken').fill(secret);await page.locator('#saveCloud').click();await page.getByText('配置已保存，正在应用连接设置。',{exact:true}).waitFor();assert.equal(savedToken,secret);assert.equal(await page.locator('#cloudToken').inputValue(),'');
  await page.reload();await page.waitForFunction(()=>!document.getElementById('saveCloud').disabled);assert.equal(await page.locator('#cloudProduct').inputValue(),'example');assert.equal(await page.locator('#cloudToken').inputValue(),'');assert(!await page.locator('body').innerText().then(t=>t.includes(secret)));
  await page.locator('#cloudEnabled').uncheck();await page.locator('#saveCloud').click();await page.getByText('配置已保存，正在应用连接设置。',{exact:true}).waitFor();assert.equal(savedToken,secret);assert(!cloudCfg.enabled);assert.equal(cloudPosts,2);
  await page.locator('#cloudImport').setInputFiles({name:'cloud-config.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify({product_id:'example',device_name:device,token:secret}))});await page.getByText('已读取文件，请核对设备名称后点击保存。',{exact:true}).waitFor();assert.equal(cloudPosts,2);assert.equal(await page.locator('#cloudToken').inputValue(),secret);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
  await page.screenshot({path:path.join(__dirname,'artifacts/cloud-mobile.png'),fullPage:true});await page.setViewportSize({width:1280,height:900});await page.screenshot({path:path.join(__dirname,'artifacts/cloud-desktop.png'),fullPage:true});
  await page.setViewportSize({width:390,height:650});
  await page.goto('http://rc.test/actions');await page.locator('#newAction').click();
  await page.locator('#steps select').nth(1).selectOption('U');
  assert.equal(await page.locator('#steps input').inputValue(),'0');
  assert((await page.locator('#swipeHints').innerText()).includes('USB0 → USB1 → USB2 → USB3 → USB4'));
  assert(await page.locator('#steps select').first().locator('option[value="12"]').isDisabled());
  const initialPosts=posts;
  await page.locator('#steps input').fill('');await page.locator('#testAction').click();
  assert.equal(posts,initialPosts);assert((await page.locator('#actionFeedback').innerText()).includes('请填写毫秒数'));
  assert(await page.locator('#notice').evaluate(el=>el.getBoundingClientRect().bottom>0 && el.getBoundingClientRect().top<innerHeight));
  await page.locator('#steps input').fill('0');await page.locator('#testAction').click();
  await page.getByText('输出序列执行完成。',{exact:true}).waitFor();assert.equal(posts,initialPosts+1);assert.equal(last.cmd,'NOW_0U00_1');
  await page.locator('#saveAction').click();await page.waitForFunction(()=>document.getElementById('actionDirty').textContent==='');
  assert.equal(cfg.actions.at(-1).cmd,'NOW_0U00_1');await page.reload();await page.locator('#actionList button').last().click();
  assert.equal(await page.locator('#steps input').inputValue(),'0');
  await page.locator('#steps select').nth(1).selectOption('N');
  assert((await page.locator('#swipeHints').innerText()).includes('USB4 → USB3 → USB2 → USB1 → USB0'));
  await page.locator('#steps input').fill('30');assert((await page.locator('#swipeHints').innerText()).includes('1.33 秒'));
  await page.goto('http://rc.test/');await page.locator('#quickAction').selectOption('N');
  assert(await page.locator('#ports button').nth(12).isDisabled());await page.locator('#ports button').nth(11).click();
  await page.getByText('输出序列执行完成。',{exact:true}).waitFor();assert.equal(last.cmd,'NOW_bN00_1');
  console.log('PASS: five-channel direction, base bounds, zero interval, inline feedback, save/reload, manual swipe');
  await page.goto('http://rc.test/');await page.waitForFunction(()=>!document.querySelector('#ports button').disabled&&document.getElementById('connection').textContent==='已连接局域网');
  // In one browser turn, before either HTTP response can arrive.
  const burst=async(first,second,abort='')=>page.evaluate(([a,b,abort])=>{
   const el=id=>document.getElementById(id),keys=el('ports').querySelectorAll('button');
   const before=keys[a].getBoundingClientRect().top;
   keys[a].click();
   const ready=!keys[b].disabled,active=keys[a].classList.contains('tap-active');
   keys[b].click();
   const hint=el('tapHint').textContent,locked=Array.from(keys).every(key=>key.disabled);
   keys[15].click(); // A third tap must not be submitted or retained.
   const stable=keys[a].getBoundingClientRect().top===before;
   if(abort==='mode'){el('quickAction').value='D';el('quickAction').dispatchEvent(new Event('change'));}
   if(abort==='stop')el('stop').click();
   if(abort==='power')el('power').click();
   if(abort==='leave')document.querySelector('nav [data-page="actions"]').click();
   return {ready,active,hint,locked,stable};
  },[first,second,abort]);
  const completed=()=>page.getByText('输出序列执行完成。',{exact:true}).waitFor();
  for(const [a,b] of [[0,1],[2,2],[15,0]]){
   const n=posts;
   const result=await burst(a,b);
   assert(result.ready&&result.active&&result.locked&&result.stable);
   assert(result.hint.includes('下一次 USB'+b));
   await completed();
   assert.equal(posts,n+2);
   const [first,second]=sent.slice(-2);
   assert.equal(first.cmd,'NOW_'+a.toString(16)+'S01_1');
   assert.equal(second.cmd,'NOW_'+b.toString(16)+'S01_1');
   assert.notEqual(first.request_id,second.request_id);
   assert(second.time-first.time>=201);
   assert(await page.locator('#ports button').first().isEnabled());
  }
  for(const mode of ['mode','leave','drop','late','stop','power']){
   const n=posts;
   drop=mode==='drop';replyLag=mode==='late'?420:0;
   await burst(3,4,mode);
   if(mode==='stop'||mode==='power'){
    await page.waitForFunction(()=>!document.querySelector('#ports button').disabled);
    await page.waitForTimeout(270);
   }else await completed();
   assert.equal(posts,n+1,'unexpected follow-up after '+mode);
   drop=false;replyLag=0;
   if(mode==='leave')await page.locator('nav [data-page="device"]').click();
   await page.locator('#quickAction').selectOption('S');
  }
  const n=posts;
  otherActive=true;await burst(5,6);await completed();assert.equal(posts,n+1);
  otherActive=false;
  await page.waitForFunction(()=>!document.querySelector('#ports button').disabled);
  await page.locator('#quickAction').selectOption('D');
  await page.locator('#ports button').first().click();
  assert(await page.locator('#ports button').nth(1).isDisabled());
  await completed();assert.equal(posts,n+2);
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
  console.log('PASS: immediate next tap, stable buttons, no overlap, one-slot limit, same port, cancellation, power, hidden page, network loss, expiry and busy engine');
  await page.setViewportSize({width:1280,height:900});
  await page.goto('http://rc.test/update');
  const firmware=Buffer.alloc(128);firmware[0]=0xe9;await page.locator('#file').setInputFiles({name:'test.bin',mimeType:'application/octet-stream',buffer:firmware});await page.locator('#upload').click();await page.getByText('更新完成，设备已重新连接。',{exact:false}).waitFor();assert(uploaded);uploadReject=true;await page.reload();await page.locator('#file').setInputFiles({name:'test.bin',mimeType:'application/octet-stream',buffer:firmware});await page.locator('#upload').click();await page.getByText('设备已重新连接，但更新结果尚未确认，请核对当前版本。',{exact:false}).waitFor();assert.equal(await page.locator('#uploadPercent').innerText(),'设备已重新连接');assert.deepEqual(errors,[]);
  cfg={revision:0,actions:[],tasks:[],cloud_tasks:[]};
  const priorPosts=posts,priorPower=powerPosts;
  await page.setViewportSize({width:390,height:844});await page.goto('http://rc.test/tasks');
  await page.locator('#newTask').click();assert.equal(await page.locator('#taskAction').inputValue(),'');
  await page.locator('#newPowerOn').click();
  assert.equal(await page.locator('#taskAction').inputValue(),'Q');
  await page.locator('#taskType').selectOption('daily');await page.locator('#taskTime').fill('08:00:00');
  await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');
  assert.equal(cfg.actions.length,1);assert.equal(cfg.actions[0].cmd,'NOW_0Q01_1');
  assert.equal(cfg.tasks[0].seconds_of_day,28800);assert.equal(cfg.tasks[0].action_id,cfg.actions[0].id);
  await page.locator('#newPowerOff').click();assert.equal(await page.locator('#taskAction').inputValue(),'P');
  await page.locator('#taskType').selectOption('daily');await page.locator('#taskTime').fill('22:00:00');
  await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');
  assert.equal(cfg.actions.length,2);assert.equal(cfg.actions[1].cmd,'NOW_0P01_1');assert.equal(cfg.tasks[1].seconds_of_day,79200);
  await page.reload();await page.locator('#taskList button').last().click();
  assert.equal(await page.locator('#taskAction').inputValue(),String(cfg.actions[1].id));
  assert((await page.locator('#taskPowerHint').innerText()).includes('关闭全部'));
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
  await page.screenshot({path:path.join(__dirname,'artifacts/supply-tasks.png'),fullPage:true});
  await page.locator('#newPowerOn').click();assert.equal(await page.locator('#taskAction').inputValue(),String(cfg.actions[0].id));
  await page.locator('#taskType').selectOption('interval');await page.locator('#taskInterval').fill('600');
  await page.locator('#saveTask').click();await page.waitForFunction(()=>document.getElementById('taskDirty').textContent==='');
  assert.equal(cfg.tasks.length,3);assert.equal(cfg.actions.length,2);assert.equal(cfg.tasks[2].action_id,cfg.actions[0].id);
  await page.goto('http://rc.test/actions');await page.locator('#newAction').click();
  await page.locator('#actionName').fill('断电再通电');await page.locator('#addPowerOff').click();
  assert.equal(await page.locator('#steps tr').count(),1);
  assert.equal(await page.locator('#steps select').first().inputValue(),'power');
  assert.equal(await page.locator('#steps select').nth(1).inputValue(),'P');
  await page.locator('#steps input').first().fill('5000');await page.locator('#addPowerOn').click();
  await page.locator('#saveAction').click();await page.waitForFunction(()=>document.getElementById('actionDirty').textContent==='');
  assert.equal(cfg.actions.at(-1).cmd,'NOW_0P1388,0Q01_1');assert.equal(cfg.actions.at(-1).name,'断电再通电');
  await page.reload();await page.locator('#actionList button').last().click();
  assert.equal(await page.locator('#steps tr').count(),2);assert.equal(await page.locator('#steps input').first().inputValue(),'5000');
  assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
  await page.screenshot({path:path.join(__dirname,'artifacts/supply-actions.png'),fullPage:true});
  await page.locator('#newAction').click();await page.locator('#steps select').first().selectOption('9');
  await page.locator('#addPowerOff').click();
  assert.equal(await page.locator('#steps tr').count(),2);
  await page.locator('#steps select').first().selectOption('power');
  assert.equal(await page.locator('#steps select').nth(1).inputValue(),'Q');
  await page.locator('#steps select').first().selectOption('3');
  assert.equal(await page.locator('#steps select').nth(1).inputValue(),'S');
  await page.locator('#steps select').nth(1).selectOption('P');
  assert.equal(await page.locator('#steps select').first().inputValue(),'power');
  assert.equal(posts,priorPosts);assert.equal(powerPosts,priorPower);assert.deepEqual(errors,[]);
  console.log('PASS: direct power schedules from blank storage, reuse, actions, mobile layout, channel mapping, no commands on save');
  console.log('PASS: controls, command deduplication, color-only power state, actions, daily weekday selection, hour jitter and reload, Chinese diagnostics/settings, Wi-Fi, independent cloud configuration, masked secrets, import without automatic submission, cloud history, responsive pages, verified OTA reconnect');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
