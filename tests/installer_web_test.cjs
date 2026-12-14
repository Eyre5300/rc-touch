const device='ESP_'+(0x123456).toString(16);
const fs=require('fs'),path=require('path'),assert=require('assert');
const {chromium}=require(process.env.PLAYWRIGHT_MODULE||'playwright');
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM_PATH||chromium.executablePath()});
 try{
  const context=await browser.newContext({viewport:{width:1160,height:950},acceptDownloads:true}),page=await context.newPage(),errors=[];
  page.on('pageerror',e=>errors.push(e.message));let generated=0,flash=0,completed=false;
  const html=fs.readFileSync(path.join(__dirname,'../tools/installer.html'),'utf8');
  await context.route('http://installer.test/**',async route=>{
   const req=route.request(),url=new URL(req.url()),reply=data=>route.fulfill({contentType:'application/json',body:JSON.stringify(data)});
   if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:html});
   assert.equal(req.headers()['x-rc-session'],'SESSION_TOKEN');
   if(url.pathname==='/generate'){generated++;const d=req.postDataJSON();assert.equal(d.device,device);assert.equal(d.ssid,'ExampleWiFi');assert.equal(d.cloud,null);return reply({version:'1.3.4',device:d.device,filename:'rc-touch-private-1.3.4.bin',size:537040});}
   if(url.pathname==='/check')return reply({found:true,ip:'192.168.1.20',url:'http://192.168.1.20/',version:completed?'1.3.4':'1.3.0',updated:completed,wifi:true,cloud:completed,clock:completed,saved:completed,complete:completed,can_update:!completed});
   if(url.pathname==='/download')return route.fulfill({contentType:'application/octet-stream',body:Buffer.from('synthetic-firmware')});
   if(url.pathname==='/flash'){flash++;completed=true;return reply({submitted:true,message:'固件已上传，正在等待自动联网和校时。'});}
   if(url.pathname==='/quit')return reply({ok:true});
   throw Error('Unexpected request '+url.pathname);
  });
  await page.goto('http://installer.test/');assert.equal(generated,0);assert.equal(await page.locator('#generated').isVisible(),false);
  await page.getByLabel('Wi-Fi 名称',{exact:true}).fill('ExampleWiFi');await page.getByLabel('Wi-Fi 密码',{exact:true}).fill('example-password');await page.getByLabel('板子名称',{exact:true}).fill(device);
  await page.getByRole('button',{name:'生成我的固件',exact:true}).click();await page.locator('#generated').waitFor();assert.equal(generated,1);for(const id of ['password','device','ssid'])assert.equal(await page.locator('#'+id).inputValue(),'');assert(!(await page.locator('body').innerText()).includes(device));
  const download=page.waitForEvent('download');await page.getByRole('button',{name:'保存固件',exact:true}).click();assert.equal((await download).suggestedFilename(),'rc-touch-private-1.3.4.bin');
  await page.locator('#flash').waitFor();await page.getByRole('button',{name:'更新这块板子的固件',exact:true}).click();await page.locator('#success').waitFor();assert.equal(flash,1);assert.equal(await page.locator('#openBoard').getAttribute('href'),'http://192.168.1.20/');
  fs.mkdirSync(path.join(__dirname,'artifacts'),{recursive:true});await page.screenshot({path:path.join(__dirname,'artifacts/installer-desktop.png'),fullPage:true});
  await page.setViewportSize({width:390,height:844});assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));await page.screenshot({path:path.join(__dirname,'artifacts/installer-mobile.png'),fullPage:true});
  await page.getByRole('button',{name:'退出助手'}).click();await page.getByRole('heading',{name:'助手已退出'}).waitFor();assert.deepEqual(errors,[]);
  console.log('PASS: three fields, no early cloud request, password cleared, download, one OTA, five checks, mobile layout, quit');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exit(1)});
