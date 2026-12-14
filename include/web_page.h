#pragma once
#include <Arduino.h>
const char CONTROL_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>智能点击器</title>
<style>
:root{color-scheme:light;--green:#008d65;--ink:#1f302d;--muted:#61766f;--line:#d9e3de;--bg:#f2f5f3}*{box-sizing:border-box}body{font:15px system-ui,-apple-system,sans-serif;background:var(--bg);color:var(--ink);margin:0}header{background:#fff;border-bottom:1px solid var(--line);padding:20px max(20px,calc((100vw - 1120px)/2));display:flex;justify-content:space-between;gap:20px;align-items:center}h1{font-size:23px;margin:0}header small{display:block;margin-top:5px;color:var(--muted)}nav{display:flex;gap:5px;max-width:1120px;margin:20px auto 0;padding:0 16px}nav a{padding:12px 22px;color:var(--muted);text-decoration:none;border-radius:9px}nav a.active{background:var(--green);color:white;font-weight:650}main{max-width:1120px;margin:auto;padding:18px 16px 50px}section[hidden],[hidden]{display:none!important}h2{font-size:22px;margin:0 0 18px}h3{font-size:17px;margin:0 0 14px}.card{background:white;border:1px solid var(--line);border-radius:12px;padding:22px;margin-bottom:18px}.bar{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:15px}.bar h2{margin:0}.split{display:grid;grid-template-columns:225px minmax(0,1fr);gap:18px}button,input,select{font:inherit}button{border:0;border-radius:7px;padding:10px 16px;background:var(--green);color:white;cursor:pointer}button.secondary{background:#e9f0ec;color:var(--ink)}button.danger{background:#bb3f39}button.warning{background:#b26b00}button{white-space:nowrap}.list button{white-space:normal}button:disabled{opacity:.45;cursor:default}input,select{border:1px solid #bccdc4;border-radius:6px;padding:9px;background:white;color:var(--ink);max-width:100%;width:100%}input[type=checkbox]{width:auto;accent-color:var(--green)}label{display:block;font-weight:550;margin:0 0 14px}label input,label select{margin-top:6px}.grid{display:grid;grid-template-columns:1fr 1fr;gap:0 18px}.stack{display:flex;flex-wrap:wrap;gap:9px;align-items:center}.muted,small{color:var(--muted)}.hint{font-size:13px;line-height:1.7}.notice{white-space:pre-wrap;padding:12px 16px;border-radius:8px;background:#e8f1ec;min-height:44px;margin-bottom:16px;overflow-wrap:anywhere}.notice.error{background:#fdeae6;color:#862f29}#ports{display:grid;grid-template-columns:repeat(8,1fr);gap:8px;margin:15px 0}#ports button{padding:14px 4px;background:#e9f3ee;color:#12694f;border:1px solid #c7dfd1}.statusgrid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:20px}.statusgrid strong{display:block;font-size:18px;margin-top:6px;overflow-wrap:anywhere}.statusgrid span{font-size:13px;color:var(--muted)}.list{display:flex;flex-direction:column;gap:8px}.list button{text-align:left;background:white;border:1px solid var(--line);color:var(--ink);width:100%;overflow-wrap:anywhere}.list button.selected{border-color:var(--green);background:#e8f4ed}.list small{display:block;margin-top:4px}.empty{padding:30px 10px;text-align:center;color:var(--muted);font-size:14px}.steps{width:100%;border-collapse:collapse;margin:15px 0}.steps th{text-align:left;background:#eef4f0;font-size:13px;padding:9px}.steps td{padding:7px 4px;border-bottom:1px solid var(--line)}.steps td:nth-child(1){width:20%}.steps td:nth-child(2){width:28%}.steps td:nth-child(3){width:30%}.steps td:last-child{white-space:nowrap;text-align:right}.steps button{padding:7px 9px}.week{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:15px}.week label{background:#f0f5f2;padding:8px;margin:0;border-radius:5px}.week input{margin:0 5px 0 0}a{color:#087754}footer{color:var(--muted);font-size:12px;line-height:1.8;margin-top:24px}code{word-break:break-all}details{margin-top:15px}summary{cursor:pointer;color:var(--muted)}pre{font-size:12px;white-space:pre-wrap;overflow-wrap:anywhere}.dirty{color:#a05c00;font-size:13px}.tag{background:#e8f3ec;border-radius:20px;padding:7px 12px;font-size:13px}
@media(max-width:700px){header{padding:16px}h1{font-size:20px}.split{grid-template-columns:1fr}.list{flex-direction:row;overflow-x:auto}.list button{min-width:130px;max-width:230px}.card{padding:16px}.statusgrid{grid-template-columns:1fr 1fr}.grid{grid-template-columns:1fr}#ports{grid-template-columns:repeat(4,1fr)}nav a{padding:11px 16px}.steps{font-size:13px}.steps input,.steps select{padding:8px 3px}.steps th{padding:7px 3px}.steps button{padding:7px 5px}.steps .up{display:none}header .tag{display:none}}

.diagnostic-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:14px}.diagnostic{border:1px solid var(--line);border-radius:10px;padding:18px;background:#fbfdfb}.eyebrow{font-size:13px;color:var(--muted);margin:0 0 8px}.health{display:inline-flex;align-items:center;gap:8px;font-size:17px;font-weight:650;margin:4px 0 14px}.health:before{content:'';width:8px;height:8px;background:var(--green);border-radius:50%;flex-shrink:0}.health.wait:before{background:#d68e27}.health.bad:before{background:#b34c42}.facts{margin:0}.facts div{display:flex;justify-content:space-between;gap:16px;padding:9px 0;border-bottom:1px solid #eaf0ec}.facts div:last-child{border:0}.facts dt{font-size:13px;color:var(--muted);flex-shrink:0}.facts dd{margin:0;text-align:right;font-size:14px;overflow-wrap:anywhere}.power-button{min-width:144px;display:inline-flex;gap:9px;align-items:center;justify-content:center;transition:background .2s,border-color .2s;color:white;background:var(--green);border:1px solid var(--green)}.power-button.is-off{color:#6b7671;background:#e8ece9;border-color:#c9d2cd}.power-button svg{width:18px;height:18px}.raw-row{display:flex;align-items:end;gap:12px}.raw-row label{flex:1;margin:0}.raw-row input{font-family:ui-monospace,monospace}.help-table{width:100%;border-collapse:collapse;font-size:13px}.help-table th,.help-table td{padding:11px 8px;border-bottom:1px solid var(--line);text-align:left;vertical-align:top}.help-table th{white-space:nowrap}.help-table code{color:#176b52}.help-box{border-top:1px solid var(--line);padding-top:16px;margin-top:20px}.subnav{display:flex;gap:7px;margin:0 0 22px;flex-wrap:wrap}.subnav a{padding:9px 14px;border-radius:7px;text-decoration:none;background:#e8efea}.subnav a.active{background:#d6e9df;font-weight:650}.page-heading{margin-bottom:22px}.page-heading p{margin:8px 0;color:var(--muted);line-height:1.6}.settings-grid{display:grid;grid-template-columns:1fr 1fr;gap:18px}.settings-grid>.card{margin:0}.network-choice{display:flex;justify-content:space-between;text-align:left;width:100%;gap:12px;border:1px solid var(--line);background:white;color:var(--ink);margin:8px 0}.network-choice small{white-space:nowrap}.unit-input{display:flex;gap:8px;margin-top:6px}.unit-input input,.unit-input select{margin-top:0}.unit-input select{width:90px}.file-drop{border:1.5px dashed #a9c9b9;background:#f5faf7;border-radius:12px;display:flex;flex-direction:column;align-items:center;text-align:center;gap:9px;padding:34px 20px;cursor:pointer;margin:20px 0}.file-drop.over{background:#e5f4ec;border-color:var(--green)}.file-drop svg{width:36px;height:36px;color:var(--green)}.file-drop strong{font-size:17px}.file-drop small{font-weight:400}.file-drop .filename{font-weight:500;overflow-wrap:anywhere;max-width:100%}.update-steps{display:flex;gap:16px;margin:22px 0;color:var(--muted);font-size:13px}.update-steps span{display:flex;align-items:center;gap:7px}.update-steps b{display:grid;place-items:center;background:#e8eeea;border-radius:50%;width:23px;height:23px;font-weight:500}.update-steps .active{color:var(--green);font-weight:600}.update-steps .active b{background:var(--green);color:white}.progress-track{height:9px;background:#e5ece7;border-radius:12px;overflow:hidden;margin:18px 0 9px}.progress-track>div{height:100%;width:0;background:var(--green);transition:width .15s}.result-panel{line-height:1.7;white-space:pre-line;overflow-wrap:anywhere}.timeline{margin:0;padding:0;list-style:none}.timeline li{padding:16px 0;border-bottom:1px solid var(--line)}.timeline li:last-child{border:0}.timeline .event-top{display:flex;justify-content:space-between;gap:12px;margin-bottom:6px}.timeline time{font-size:13px;color:var(--muted)}.timeline p{margin:5px 0;line-height:1.65}.record-state{font-size:12px;color:var(--green)}.muted-note{font-size:13px;line-height:1.7;color:var(--muted)}
@media(max-width:700px){nav{gap:2px;overflow-x:auto}nav a{padding:11px 10px;white-space:nowrap;font-size:14px}.diagnostic-grid,.settings-grid{grid-template-columns:1fr}.raw-row{display:block}.raw-row button{margin-top:12px;width:100%}.help-table td,.help-table th{padding:10px 4px}.help-table th:first-child{width:50px}.diagnostic{padding:16px}.bar{flex-wrap:wrap}.unit-input select{width:90px}.file-drop{padding:26px 12px}.timeline .event-top{flex-wrap:wrap}}
#ports button{touch-action:manipulation}
#ports button.tap-active{background:#007654;color:white;opacity:1;border-color:#007654}
#ports button.tap-next{background:#fff0d1;color:#794800;opacity:1;border-color:#dfaa4d}
#tapHint{min-height:1.5em;margin:0 0 12px}
#deviceFeedback .notice{margin:12px 0 0}
.supply-tools{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:13px 16px;background:#eef6f2;border:1px solid #d5e6dd;border-radius:10px;margin:12px 0}
.supply-tools .description{flex:1;min-width:185px}
.supply-tools small{display:block;margin-top:3px}
.supply-tools button{padding:10px 14px;color:#076244;background:white;border:1px solid #a4cabc}
.supply-tools .off{color:#924616;border-color:#e0b796}
.supply-tools button:hover{background:#f9fcfa}
.steps tr.supply-row td{background:#f2f8f5}
.steps tr.supply-row select{font-weight:600;color:#075c42}
.steps tr.supply-row.off select{color:#924616}
#taskPowerHint{padding:10px 12px;background:#eef6f2;border-radius:8px}
@media(max-width:550px){.supply-tools{padding:12px;gap:8px}.supply-tools .description{flex-basis:100%}.supply-tools button{flex:1;padding:10px 6px}.steps{table-layout:fixed}.steps td:nth-child(1){width:26%}.steps td:nth-child(2){width:32%}.steps td:nth-child(3){width:28%}.steps th:nth-child(1){width:26%}.steps th:nth-child(2){width:32%}.steps th:nth-child(3){width:28%}.steps input,.steps select{min-width:0;font-size:13px}.steps td{padding:7px 2px}}
</style></head><body>
<header><div><h1>智能点击器</h1><small id="deviceLine">正在连接设备…</small></div><span class="tag" id="connection">连接中</span></header>
<nav aria-label="主导航"><a href="/" data-page="device">设备控制</a><a href="/actions" data-page="actions">动作管理</a><a href="/tasks" data-page="tasks">任务管理</a><a href="/info" data-page="info">设备设置</a></nav>
<main><div id="notice" class="notice" role="status">正在读取设备状态…</div>
<section id="devicePage"><div class="card"><div class="statusgrid"><div><span>局域网地址</span><strong id="ip">—</strong></div><div><span>北京时间</span><strong id="clock">等待互联网校时</strong></div><div><span>原厂云端</span><strong id="cloud">—</strong></div></div><p class="hint" id="networkInfo"></p><div class="stack"><a href="/wifi">无线网络</a><a href="/info">设备详情</a><a href="/update">更新固件</a></div></div>
<div class="card"><div class="bar"><h2>手动控制</h2><select id="quickAction" aria-label="手动动作" style="width:125px"><option value="S">单击</option><option value="D">双击</option><option value="L">长按 1 秒</option><option value="U">五路上滑</option><option value="N">五路下滑</option></select></div><p class="hint" id="quickSwipe" hidden>选择五路中编号最小的接口。上滑按编号递增，下滑按编号递减，间隔 30 毫秒。请先确认这五路均接在滑动头上。</p><div id="ports"></div><p class="hint" id="tapHint" role="status"></p><div class="stack"><button class="warning" id="stop">停止当前动作</button><button id="power" class="power-button is-off" aria-pressed="false" disabled><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" aria-hidden="true"><path d="M12 2v10M6.1 5.8a8 8 0 1 0 11.8 0"/></svg>USB-A 电源</button></div><p class="hint">绿灯跟随点击头的接通状态；蓝灯表示网络状态。切换 USB-A 电源会先停止当前动作。</p><p class="hint" id="execution"></p><div id="deviceFeedback"></div></div>
<div class="card"><div class="bar"><h2>网络与时间</h2><span class="muted-note">状态自动更新</span></div><div class="diagnostic-grid">
<article class="diagnostic"><p class="eyebrow">无线网络</p><div class="health" id="diagNetworkState">正在读取</div><dl class="facts"><div><dt>网络名称</dt><dd id="diagSsid">—</dd></div><div><dt>信号强度</dt><dd id="diagSignal">—</dd></div><div><dt>局域网地址</dt><dd id="diagIp">—</dd></div><div><dt>配网热点</dt><dd id="diagAp">—</dd></div></dl><p class="muted-note" id="diagNetworkHelp"></p></article>
<article class="diagnostic"><p class="eyebrow">时间同步</p><div class="health" id="diagClockState">正在读取</div><dl class="facts"><div><dt>当前时间</dt><dd id="diagTime">—</dd></div><div><dt>时区</dt><dd>北京时间</dd></div><div><dt>最近同步</dt><dd id="diagLastSync">—</dd></div></dl><p class="muted-note" id="diagClockHelp"></p></article>
<article class="diagnostic"><p class="eyebrow">原厂远程控制</p><div class="health" id="diagCloudState">正在读取</div><dl class="facts"><div><dt>设备名称</dt><dd id="diagDevice">—</dd></div><div><dt>连续运行</dt><dd id="diagUptime">—</dd></div><div><dt>任务调度</dt><dd id="diagSchedule">—</dd></div></dl><p class="muted-note" id="diagCloudHelp"></p></article></div></div>
<div class="card"><h2>直接发送协议命令</h2><div class="raw-row"><label>命令内容<input id="rawCommand" value="NOW_0S01_1" maxlength="256" spellcheck="false" autocomplete="off"></label><button id="rawRun">发送命令</button></div>
<details class="help-box" id="commandHelp"><summary>命令参数说明</summary><p class="hint">基本格式：<code>NOW_步骤,步骤_循环次数</code>。每个步骤由「接口编号 + 动作类型 + 等待时间」组成。</p><table class="help-table"><thead><tr><th>参数</th><th>说明</th></tr></thead><tbody>
<tr><th>接口</th><td><code>0–9</code> 对应 USB0–USB9；<code>a–f</code> 对应 USB10–USB15。</td></tr><tr><th>动作</th><td><code>S</code> 单击，<code>D</code> 双击，<code>L</code> 长按 1 秒；<code>U / N</code> 上滑 / 下滑，使用连续五路，起始口为 USB0 至 USB11。<code>NOW_0U00_1</code> 从 USB0 滑到 USB4，下滑把 U 换为 N。</td></tr><tr><th>供电</th><td><code>P</code> 关闭全部 USB-A 输出电源，<code>Q</code> 开启电源。此时接口编号统一填 <code>0</code>。</td></tr><tr><th>等待</th><td>十六进制毫秒。<code>00</code> 表示不额外等待。滑动时，00 采用 30 毫秒的阶段间隔，正数则指定每阶段间隔并在十个阶段后再等 1 秒加该间隔。普通点击在完成后等待，<code>01</code> 为 1 毫秒，<code>03e8</code> 为 1 秒，<code>1388</code> 为 5 秒，<code>2710</code> 为 10 秒。随机等待写成 <code>64-1f4</code>，即 100–500 毫秒。</td></tr><tr><th>循环</th><td>使用十进制，范围为 1–65535；填 <code>10</code> 就是执行 10 轮。</td></tr></tbody></table><p class="hint"><code>NOW_0S03e8,1D01_2</code><br>USB0 单击，等待 1 秒；USB1 双击，等待 1 毫秒；整组执行 2 轮。</p><p class="hint">停止：<code>NOW__0</code><br>关闭供电：<code>NOW_0P01_1</code>　开启供电：<code>NOW_0Q01_1</code></p><p class="muted-note">单条命令最多 50 步、256 个字符。发送后会自动显示执行结果。</p></details></div>
<div class="card" id="storageProblem" hidden><h3>任务存储需要处理</h3><p id="storageError" class="hint"></p><button id="initStorage" class="danger">初始化任务存储</button><p class="hint">初始化会清空已保存的动作与任务；无线网络设置保留。</p></div></section>
<section id="actionsPage" hidden><div class="bar"><h2>动作管理</h2><button id="newAction" disabled>＋ 添加动作</button></div><div class="split"><aside class="list" id="actionList"></aside><div class="card"><div id="actionEmpty" class="empty">添加动作后可编排点击、滑动和 USB-A 通断电，也可选择已保存的动作。</div><div id="actionEditor" hidden><div class="grid"><label>动作名称<input id="actionName" maxlength="32" placeholder="例如：依次点击 USB0–USB2"></label><label>循环次数<input id="actionRepeat" type="number" min="1" max="65535" value="1"></label></div><div class="supply-tools"><div class="description"><strong>USB-A 总电源</strong><small>控制全部 USB-A 接口，添加步骤时不切换供电。</small></div><button id="addPowerOn">＋ 通电步骤</button><button class="off" id="addPowerOff">＋ 断电步骤</button></div><table class="steps"><thead><tr><th>控制对象</th><th>动作类型</th><th>等待时间<wbr>（毫秒）</th><th>操作</th></tr></thead><tbody id="steps"></tbody></table><p class="hint">普通点击可填 0，表示完成后不额外等待。滑动只需一步，选择连续五路中编号最小的接口。滑动填 0 时每阶段 30 毫秒，结束后直接进入下一步。</p><div id="swipeHints" class="hint" aria-live="polite"></div><div id="actionFeedback"></div><div class="stack"><button id="addStep" class="secondary">添加步骤</button><button id="testAction">测试执行</button><button id="stopAction" class="warning">停止</button><button id="saveAction">保存动作</button><button id="deleteAction" class="danger">删除动作</button></div><p class="dirty" id="actionDirty"></p></div></div></div></section>
<section id="tasksPage" hidden><div class="bar"><h2>任务管理</h2><button id="newTask" disabled>＋ 添加任务</button></div><div class="card"><div class="bar"><div><strong id="taskClock">等待互联网校时</strong><p class="hint" id="schedulerInfo">任务在板内执行，关闭网页仍有效。</p></div><button id="pauseAutomation" class="secondary">暂停全部任务</button></div><small>所有时间均为北京时间 UTC+8。断电错过的任务不补执行；同时到期的任务依次等待，超过 60 秒跳过本次。</small></div>
<div class="supply-tools"><div class="description"><strong>USB-A 定时供电</strong><small>控制全部 USB-A 接口。每天开关各一次，请分别设置两个任务。</small></div><button id="newPowerOn" disabled>定时通电</button><button class="off" id="newPowerOff" disabled>定时断电</button></div><div class="split"><aside class="list" id="taskList"></aside><div class="card"><div id="taskEmpty" class="empty">可以直接设置 USB-A 定时通电或断电，也可以添加任务执行已保存的动作。</div><div id="taskEditor" hidden><label>任务名称<input id="taskName" maxlength="32" placeholder="例如：每天早上点击"></label><div class="grid"><label>执行动作<select id="taskAction"></select></label><label>任务类型<select id="taskType"><option value="once">单次定时</option><option value="daily">每天</option><option value="weekly">每周</option><option value="interval">固定间隔</option></select></label><label>开始日期（北京时间）<input id="taskDate" type="text" inputmode="numeric" placeholder="年-月-日，例如 2026-12-03" maxlength="10"></label><label id="taskTimeLabel">执行时间<input id="taskTime" type="text" inputmode="numeric" placeholder="时:分:秒，例如 08:30:00" maxlength="8"></label><label id="intervalLabel" hidden>间隔（秒，至少 60 秒）<input id="taskInterval" type="number" min="60" max="31536000" value="3600"></label><label>随机延迟上限<div class="unit-input"><input id="taskJitter" type="number" min="0" max="86400" value="0"><select id="taskJitterUnit" aria-label="随机延迟单位"><option value="1">秒</option><option value="60">分钟</option><option value="3600">小时</option></select></div><small>最多 24 小时；填 0 表示准时执行。</small></label></div><div id="weekdaySection" hidden><p class="hint">选择执行的星期，全部勾选即每天执行。</p><div class="week" id="weekdays"></div></div><p class="hint" id="taskPowerHint" hidden></p><label><input id="taskEnabled" type="checkbox" checked> 启用任务</label><div class="stack"><button id="saveTask">保存任务到板子</button><button id="deleteTask" class="danger">删除任务</button></div><p class="hint" id="taskNext"></p><p class="dirty" id="taskDirty"></p></div></div></div><div class="card" style="margin-top:18px"><div class="bar"><h2>原厂应用记录</h2><button id="reloadCloudHistory" class="secondary">刷新记录</button></div><details><summary>当前原厂任务</summary><div id="cloudTasks" class="hint">暂无原厂任务</div></details><h3 style="margin-top:22px">最近执行的动作</h3><p class="muted-note">保留最近 16 条记录，重启后仍可查看。</p><ol class="timeline" id="cloudHistory"><li class="empty">正在读取记录…</li></ol></div></section>
<div id="settingsNav" class="subnav" hidden><a href="/info" data-page="info">设备信息</a><a href="/wifi" data-page="wifi">无线网络</a><a href="/cloud" data-page="cloud">原厂云控</a><a href="/update" data-page="update">固件更新</a></div>
<section id="infoPage" hidden><div class="page-heading"><h2>设备信息</h2><p>查看当前设备、供电和已保存的内容。</p></div><div class="settings-grid"><div class="card"><h3>当前设备</h3><dl class="facts"><div><dt>设备名称</dt><dd id="infoName">—</dd></div><div><dt>固件版本</dt><dd id="infoVersion">—</dd></div><div><dt>连续运行</dt><dd id="infoUptime">—</dd></div><div><dt>工作状态</dt><dd id="infoState">—</dd></div><div><dt>USB-A 供电</dt><dd id="infoPower">—</dd></div></dl></div><div class="card"><h3>网络连接</h3><dl class="facts"><div><dt>无线网络</dt><dd id="infoSsid">—</dd></div><div><dt>局域网地址</dt><dd id="infoIp">—</dd></div><div><dt>网关地址</dt><dd id="infoGateway">—</dd></div><div><dt>设备网络标识</dt><dd id="infoMac">—</dd></div><div><dt>远程控制</dt><dd id="infoCloud">—</dd></div></dl></div><div class="card"><h3>已保存的内容</h3><dl class="facts"><div><dt>动作</dt><dd id="infoActions">—</dd></div><div><dt>本地任务</dt><dd id="infoTasks">—</dd></div><div><dt>原厂任务</dt><dd id="infoCloudTasks">—</dd></div></dl><p class="muted-note">动作和任务保存在设备中，关闭网页后仍可运行。</p><div class="stack"><a href="/actions">管理动作</a><a href="/tasks">管理任务</a></div></div><div class="card"><h3>指示灯</h3><dl class="facts"><div><dt>蓝灯常亮</dt><dd>已连接无线网络</dd></div><div><dt>蓝灯闪烁</dt><dd>正在联网或等待配网</dd></div><div><dt>绿灯亮起</dt><dd>正在输出点击信号</dd></div></dl><p class="muted-note">长按配网键 3 秒可打开配网热点。</p></div></div></section>
<section id="wifiPage" hidden><div class="page-heading"><h2>无线网络</h2><p>保存一次即可，下次开机会自动连接。</p></div><div class="settings-grid"><div class="card"><h3>连接设置</h3><form id="wifiForm"><label>网络名称<input id="wifiSsid" maxlength="32" autocomplete="off" placeholder="输入网络名称，或从右侧选择" required></label><label>网络密码<input id="wifiPassword" type="password" maxlength="64" autocomplete="new-password" placeholder="当前网络留空可保留原密码"></label><div class="stack" style="margin-bottom:16px"><label><input id="showWifiPassword" type="checkbox"> 显示密码</label><label><input id="wifiOpen" type="checkbox"> 无需密码的网络</label></div><button id="saveWifi" type="submit">保存并连接</button></form><p id="wifiResult" class="muted-note" role="status">更换网络后，局域网地址可能改变。</p></div><div class="card"><div class="bar"><h3>附近的网络</h3><button id="scanWifi" class="secondary">搜索网络</button></div><div id="wifiNetworks" class="muted-note">点击“搜索网络”，或直接输入网络名称。</div><p class="muted-note">设备支持 2.4 GHz 无线网络。</p></div></div></section>
<section id="cloudPage" hidden><div class="page-heading"><h2>原厂云控</h2><p>每块板子保存自己的连接配置，更新固件后仍然保留。</p></div><div class="settings-grid"><div class="card"><div class="bar"><h3>连接设置</h3><span id="cloudSettingsState" class="tag">正在读取</span></div><form id="cloudForm"><label><input type="checkbox" id="cloudEnabled"> 启用原厂远程控制</label><label>产品 ID<input id="cloudProduct" maxlength="64" autocomplete="off" required></label><label>云端设备名称<input id="cloudDevice" maxlength="64" autocomplete="off" required></label><label>设备授权令牌<input id="cloudToken" type="password" maxlength="768" autocomplete="new-password" placeholder="填写本板的设备级令牌"></label><label class="hint"><input id="showCloudToken" type="checkbox"> 显示本次填写的令牌</label><p class="muted-note" id="cloudTokenHint">正在读取保存状态</p><button id="saveCloud" disabled>保存并连接</button></form><details><summary>从配置文件导入</summary><p class="muted-note">选择本板的配置文件，核对后点击保存。</p><input type="file" id="cloudImport" accept=".json,application/json" aria-label="导入本板云端配置"></details><p id="cloudResult" role="status" class="muted-note"></p></div><div class="card"><h3>连接信息</h3><dl class="facts"><div><dt>本板名称</dt><dd id="cloudBoard">—</dd></div><div><dt>授权到期</dt><dd id="cloudExpires">—</dd></div></dl><p class="muted-note">使用原厂提供或自己备份的产品 ID、设备名称和设备级授权令牌。不要填写其他板子的身份，也不要使用整个产品的管理令牌。</p><p class="muted-note">首次从原厂固件迁移，需要准备本板的云端配置。没有配置时，局域网控制和板内任务仍可使用。</p><p class="muted-note">关闭此处的远程连接不会删除动作、任务或记录。</p></div></div></section>
<section id="updatePage" hidden><div class="page-heading"><h2>固件更新</h2><p>上传新固件，更新完成后设备会自动重启。</p></div><div class="settings-grid"><div class="card"><div class="bar"><h3>更新设备</h3><span class="tag" id="updateVersion">正在读取版本</span></div><div class="update-steps"><span class="active" id="updateStep1"><b>1</b>选择文件</span><span id="updateStep2"><b>2</b>上传更新</span><span id="updateStep3"><b>3</b>重新连接</span></div><input type="file" id="file" accept=".bin" hidden><label class="file-drop" id="fileDrop" for="file"><svg viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><path d="M6 23v5h20v-5M16 23V4m-7 7 7-7 7 7"/></svg><strong>选择固件文件</strong><small>也可将 .bin 文件拖到这里</small><span class="filename" id="selectedFile">尚未选择文件</span></label><div id="updateProgress" hidden><div class="progress-track"><div id="uploadBar"></div></div><p class="muted-note" id="uploadPercent">准备上传</p></div><button id="upload" disabled>开始更新</button><div id="result" class="result-panel muted-note" role="status" style="margin-top:16px"></div><a href="/" id="returnAfterUpdate" hidden>返回设备控制</a></div><div class="card"><h3>更新前了解</h3><dl class="facts"><div><dt>保存的内容</dt><dd>动作、任务和网络设置会保留</dd></div><div><dt>正在执行的动作</dt><dd>上传开始时自动停止</dd></div><div><dt>完成后</dt><dd>自动重新连接无线网络</dd></div></dl><p class="muted-note">请使用这块设备对应的 .bin 固件，并在更新期间保持供电。</p></div></div></section>
</main>
<script>
const $=id=>document.getElementById(id);
function humanError(e){const text=typeof e==='string'?e:e?.message||'';return /[\u3400-\u9fff]/.test(text)?text:'连接暂时中断，请检查设备状态后再操作。';}
function cloudState(s){return s.cloud_connected?'已连接':s.cloud_error==='cloud_token_expired'?'授权已到期':s.cloud_configured===false?'未配置':s.cloud_enabled?'正在连接':'未启用';}
function stateText(s){return {idle:'待机',running:'正在执行',completed:'已完成',cancelled:'已停止'}[s]||'正在读取';}
function elapsed(ms){const total=Math.floor((ms||0)/1000),days=Math.floor(total/86400),h=Math.floor(total/3600)%24,m=Math.floor(total/60)%60;return (days?days+' 天 ':'')+(h?h+' 小时 ':'')+(m?m+' 分钟 ':'' )+total%60+' 秒';}
function signalText(rssi){return rssi>=-55?'很好':rssi>=-67?'良好':rssi>=-75?'一般':'较弱';}
function health(id,text,ok){$(id).textContent=text;$(id).classList.toggle('wait',!ok);}
function displayIp(ip){return ip&&/^\d+\.\d+\.\d+\.\d+$/.test(ip)&&ip!=='0.0.0.0'?ip:'暂未获取';}
function renderStatus(s){
 $('deviceLine').textContent=s.device+' · 固件 '+s.version;$('connection').textContent=s.lan_ready?'已连接局域网':'正在连接无线网络';$('ip').textContent=displayIp(s.ip);$('clock').textContent=s.clock_synced?formatTime(s.epoch):'等待时间同步';$('taskClock').textContent=s.clock_synced?'北京时间 '+formatTime(s.epoch):'等待时间同步，定时任务暂不执行';$('cloud').textContent=cloudState(s);
 $('networkInfo').textContent='无线网络：'+(s.ssid||s.preferred_ssid||'未设置')+' · 信号'+signalText(s.rssi)+(s.config_portal_active&&s.ap_active?' · 配网热点已开启':'');
 $('power').classList.toggle('is-off',!s.power_on);$('power').setAttribute('aria-pressed',String(!!s.power_on));$('power').setAttribute('aria-label','USB-A 电源，'+(s.power_on?'已通电，点击断电':'已断电，点击通电'));$('power').title=s.power_on?'已通电，点击断电':'已断电，点击通电';
 const outputs=Array.from({length:16},(_,i)=>i).filter(i=>s.outputs_mask&(1<<i)).map(i=>'USB'+i);$('execution').textContent='当前状态：'+stateText(s.state)+(outputs.length?' · '+outputs.join('、')+' 正在输出':'')+(s.run_source==='task'&&s.running_label?' · '+s.running_label:'');
 $('schedulerInfo').textContent=s.automation_paused?'任务已暂停；手动恢复或重启后重新等待下一次执行。':'任务由设备自动执行，关闭网页仍有效。';$('pauseAutomation').textContent=s.automation_paused?'恢复全部任务':'暂停全部任务';$('storageProblem').hidden=s.storage_ready!==false;$('storageError').textContent=s.storage_ready===false?'保存的内容暂时无法读取，请先备份可查看的动作和任务，再决定是否初始化。':'';
 health('diagNetworkState',s.lan_ready?'已连接':s.wifi_associated?'正在获取地址':'正在连接',s.lan_ready);$('diagSsid').textContent=s.ssid||s.preferred_ssid||'未设置';$('diagSignal').textContent=s.wifi_associated||s.lan_ready?signalText(s.rssi):'—';$('diagIp').textContent=displayIp(s.ip);$('diagAp').textContent=s.ap_active?s.ap_ssid+' · '+displayIp(s.ap_ip):'未开启';$('diagNetworkHelp').textContent=s.lan_ready?'同一网络中的手机和电脑均可打开控制页。':s.wifi_associated?'已找到无线网络，正在等待分配地址。':'设备会自动尝试连接；也可在无线网络设置中重新配网。';
 health('diagClockState',s.clock_synced?'时间已同步':'等待同步',s.clock_synced);$('diagTime').textContent=s.clock_synced?formatTime(s.epoch):'尚未获取时间';$('diagLastSync').textContent=s.last_time_sync?formatTime(s.last_time_sync):'尚未完成';$('diagClockHelp').textContent=s.clock_synced?'定时任务将按北京时间执行。':'联网后会自动同步时间，同步完成前不执行定时任务。';
 health('diagCloudState',cloudState(s),s.cloud_connected);$('diagDevice').textContent=s.device;$('diagUptime').textContent=elapsed(s.uptime_ms);$('diagSchedule').textContent=s.automation_paused?'已暂停':s.clock_synced?'正常运行':'等待时间同步';$('diagCloudHelp').textContent=s.cloud_connected?'可以通过原厂应用远程控制。':s.cloud_configured===false?'请在设备设置的原厂云控页面填写本板配置。':!s.cloud_enabled?'已关闭远程连接，局域网控制仍可使用。':s.cloud_error==='cloud_token_expired'?'请在原厂云控设置中更新设备授权令牌。':'连接恢复后会自动上线，当前网页仍可控制设备。';
 for(const [id,value] of Object.entries({infoName:s.device,infoVersion:s.version,infoUptime:elapsed(s.uptime_ms),infoState:stateText(s.state),infoPower:s.power_on?'已通电':'已断电',infoSsid:s.ssid||'未连接',infoIp:displayIp(s.ip),infoGateway:displayIp(s.gateway),infoMac:s.mac||'—',infoCloud:cloudState(s)}))$(id).textContent=value;
 $('updateVersion').textContent='当前版本 '+s.version;$('cloudSettingsState').textContent=cloudState(s);$('cloudBoard').textContent=s.device;
 if(!wifiFilled){$('wifiSsid').value=s.preferred_ssid||s.ssid||'';wifiFilled=true;}
}
function setJitter(seconds){const unit=seconds&&seconds%3600===0?3600:seconds&&seconds%60===0?60:1;$('taskJitterUnit').value=String(unit);$('taskJitter').value=seconds/unit;$('taskJitter').max=86400/unit;}
function actionSummary(cmd){if(cmd==='NOW__0')return '停止当前动作';try{const a=decodeCommand(cmd);return a.steps.map(s=>s.type==='P'?'关闭 USB-A 电源':s.type==='Q'?'开启 USB-A 电源':'USB'+s.channel+' '+(types[s.type]||'执行动作')+('UN'.includes(s.type)?'（每阶段 '+(s.delay==='0'?'30':s.delay)+' 毫秒）':'（等待 '+s.delay+' 毫秒）')).join(' → ')+(a.repeat>1?'，循环 '+a.repeat+' 轮':'');}catch{return '已接收远程动作';}}
async function loadCloudHistory(){const box=$('cloudHistory');if(!box)return;try{const data=await api('/api/cloud-history');box.replaceChildren();for(const item of data.entries||[]){const li=document.createElement('li'),top=document.createElement('div'),time=document.createElement('time'),badge=document.createElement('span'),body=document.createElement('p'),origin=document.createElement('small');top.className='event-top';time.textContent=item.time?formatTime(item.time):'执行时尚未完成校时';badge.className='record-state';badge.textContent=stateText(item.state);body.textContent=actionSummary(item.cmd);origin.textContent=item.source==='task'?'原厂定时任务':'原厂应用即时指令';top.append(time,badge);li.append(top,body,origin);box.appendChild(li);}if(!box.children.length){const li=document.createElement('li');li.className='empty';li.textContent='暂无记录，执行原厂远程动作后会显示在这里。';box.appendChild(li);}}catch{$('cloudHistory').textContent='暂时无法读取记录，请稍后刷新。';}}
$('reloadCloudHistory').onclick=loadCloudHistory;
$('showWifiPassword').onchange=()=>{$('wifiPassword').type=$('showWifiPassword').checked?'text':'password';};
$('wifiForm').onsubmit=async e=>{e.preventDefault();const button=$('saveWifi');button.disabled=true;try{const data=await api('/api/wifi',{ssid:$('wifiSsid').value,password:$('wifiPassword').value,open:$('wifiOpen').checked});$('wifiPassword').value='';$('wifiResult').textContent=data.connecting?'设置已保存，正在连接。页面可能短暂断开，请稍后重新打开控制页。':'当前网络设置已保存，设备保持连接。';}catch(err){$('wifiResult').textContent=humanError(err);}finally{button.disabled=false;}};
$('scanWifi').onclick=async()=>{const button=$('scanWifi'),box=$('wifiNetworks');button.disabled=true;box.textContent='正在搜索附近的网络…';try{let data=await api('/api/wifi/networks?refresh=1');for(let n=0;data.scanning&&n<15;n++){await new Promise(r=>setTimeout(r,800));data=await api('/api/wifi/networks');}if(data.scanning)throw Error('搜索仍在进行，请稍后重试。');box.replaceChildren();for(const network of data.networks||[]){const b=document.createElement('button'),name=document.createElement('span'),detail=document.createElement('small');b.className='network-choice';name.textContent=network.ssid;detail.textContent=signalText(network.rssi)+(network.secured?' · 需密码':' · 无密码');b.append(name,detail);b.onclick=()=>{$('wifiSsid').value=network.ssid;$('wifiOpen').checked=!network.secured;$('wifiPassword').focus();};box.appendChild(b);}if(!box.children.length)box.textContent='未找到网络，可以直接输入名称连接。';}catch(err){box.textContent=humanError(err);}finally{button.disabled=false;}};
let cloudFormConfig=null,dirtyCloud=false;
async function loadCloudSettings(){try{const c=await api('/api/cloud-config');cloudFormConfig=c;$('cloudProduct').value=c.product_id;$('cloudDevice').value=c.device_name;$('cloudEnabled').checked=c.configured?c.enabled:true;$('cloudToken').value='';$('cloudTokenHint').textContent=c.has_token?'已保存令牌。留空会保留原令牌，页面不会回显。':'尚未保存令牌，请填写本板的设备级令牌。';$('cloudExpires').textContent=c.expires_at?formatTime(c.expires_at):'尚未设置';$('saveCloud').disabled=!c.storage_ready;dirtyCloud=false;}catch(e){$('cloudResult').textContent=humanError(e);}}
for(const id of ['cloudProduct','cloudDevice','cloudToken','cloudEnabled'])$(id).oninput=()=>{dirtyCloud=true;};
$('showCloudToken').onchange=()=>{$('cloudToken').type=$('showCloudToken').checked?'text':'password';};
$('cloudForm').onsubmit=async e=>{e.preventDefault();if(!cloudFormConfig)return;const button=$('saveCloud');button.disabled=true;try{const r=await api('/api/cloud-config',{revision:cloudFormConfig.revision,enabled:$('cloudEnabled').checked,product_id:$('cloudProduct').value.trim(),device_name:$('cloudDevice').value.trim(),token:$('cloudToken').value.trim()});$('cloudToken').value='';dirtyCloud=false;await loadCloudSettings();$('cloudResult').textContent=r.reconnecting?'配置已保存，正在应用连接设置。':'配置已保存。';await refresh();}catch(e){$('cloudResult').textContent=humanError(e)+' 保存结果不明确时，请先检查连接状态，不要重复提交。';}finally{button.disabled=false;}};
$('cloudImport').onchange=async()=>{try{const f=$('cloudImport').files[0];if(!f)return;if(f.size>4096)throw Error('配置文件过大。');const c=JSON.parse(await f.text());if(typeof c.product_id!=='string'||typeof c.device_name!=='string'||typeof c.token!=='string'||c.product_id.length>64||c.device_name.length>64||c.token.length>768)throw Error('配置文件格式不正确。');$('cloudProduct').value=c.product_id;$('cloudDevice').value=c.device_name;$('cloudToken').value=c.token;$('cloudEnabled').checked=c.enabled!==false;dirtyCloud=true;$('cloudResult').textContent='已读取文件，请核对设备名称后点击保存。';}catch(e){$('cloudResult').textContent=humanError(e);}finally{$('cloudImport').value='';}};

let selectedFirmware=null;
function selectFirmware(file){selectedFirmware=file||null;$('selectedFile').textContent=file?file.name+' · '+(file.size/1024).toFixed(1)+' KB':'尚未选择文件';$('upload').disabled=!file||updateBusy;$('result').textContent='';}
$('file').onchange=()=>selectFirmware($('file').files[0]);
$('fileDrop').ondragover=e=>{e.preventDefault();$('fileDrop').classList.add('over');};$('fileDrop').ondragleave=()=>$('fileDrop').classList.remove('over');$('fileDrop').ondrop=e=>{e.preventDefault();$('fileDrop').classList.remove('over');if(!updateBusy)selectFirmware(e.dataTransfer.files[0]);};
function uploadFirmware(file,oldBoot){return new Promise((resolve,reject)=>{const xhr=new XMLHttpRequest();xhr.open('POST','/update?size='+file.size+'&boot_id='+encodeURIComponent(oldBoot));xhr.timeout=45000;xhr.upload.onprogress=e=>{if(e.lengthComputable){const percent=Math.min(100,Math.round(e.loaded/e.total*100));$('uploadBar').style.width=percent+'%';$('uploadPercent').textContent=percent<100?'正在上传 · '+percent+'%':'文件已发送，等待设备完成校验…';}};xhr.onload=()=>{try{const body=JSON.parse(xhr.responseText);if(xhr.status>=200&&xhr.status<300&&body.ok)resolve(body);else reject(Error('设备未能完成更新，请确认固件文件适用于此设备。'));}catch{reject(Error('更新结果暂未确认，正在检查设备。'));}};xhr.onerror=xhr.ontimeout=()=>reject(Error('更新连接已断开，正在检查设备。'));const data=new FormData();data.append('firmware',file);xhr.send(data);});}
$('upload').onclick=async()=>{if(updateBusy||!selectedFirmware)return;updateBusy=true;$('upload').disabled=true;const f=selectedFirmware;let signature=0;try{signature=new Uint8Array(await f.slice(0,1).arrayBuffer())[0];}catch{}if(!/\.bin$/i.test(f.name)||f.size<64||f.size>1044464||signature!==0xe9){$('result').textContent='请选择适用于此设备的有效 .bin 固件。';updateBusy=false;$('upload').disabled=false;return;}$('upload').disabled=true;$('file').disabled=true;$('updateProgress').hidden=false;$('returnAfterUpdate').hidden=true;let oldBoot='',accepted=false;try{const before=await api('/api/status');oldBoot=before.boot_id;$('updateStep2').classList.add('active');$('result').textContent='正在更新，请保持供电。';try{await uploadFirmware(f,oldBoot);accepted=true;$('result').textContent='上传完成，正在重启并重新连接…';}catch(err){$('result').textContent=humanError(err)+'\n请保持供电，不要重复上传。';}$('updateStep3').classList.add('active');for(let n=0;n<12;n++){await new Promise(r=>setTimeout(r,2000));try{const latest=await api('/api/status');if(latest.boot_id!==oldBoot){boot=latest.boot_id;status=latest;renderStatus(latest);$('result').textContent=(accepted||latest.version!==before.version?'更新完成，设备已重新连接。':'设备已重新连接，但更新结果尚未确认，请核对当前版本。')+'\n当前版本：'+latest.version;$('uploadPercent').textContent=accepted||latest.version!==before.version?'更新完成':'设备已重新连接';$('uploadBar').style.width='100%';$('returnAfterUpdate').hidden=false;return;}}catch{}}$('result').textContent='暂时无法重新连接设备。请重新打开控制页确认版本；如果网络地址改变，可通过配网热点进入。';$('returnAfterUpdate').hidden=false;}catch(err){$('result').textContent=humanError(err);}finally{updateBusy=false;$('upload').disabled=false;$('file').disabled=false;}};

let config={revision:0,actions:[],tasks:[],cloud_tasks:[]},status=null,boot='',pending=null,action=null,task=null,dirtyAction=false,dirtyTask=false,mutating=false,powerPending=false,updateBusy=false,currentPage='device',wifiFilled=false;
const types={S:'单击',D:'双击',L:'长按 1 秒',U:'上滑（连续五路）',N:'下滑（连续五路）',P:'USB-A 断电',Q:'USB-A 通电'};
const kinds={once:'单次',daily:'每天',weekly:'每周',interval:'固定间隔'};
const messages={invalid_power_task:'电源任务设置无效，请重新选择通电或断电。',swipe_requires_five_channels_base_0_to_11:'五路滑动的起始接口只能选 USB0 至 USB11。',cloud_config_changed:'云端配置已被其他页面修改，请重新打开此页再保存。',invalid_cloud_config:'请检查产品 ID、设备名称和令牌。',invalid_cloud_token:'令牌格式、设备范围或有效期不正确，请使用本板的设备级令牌。',cloud_token_required_for_identity:'修改产品或设备名称时，需要同时填写对应的新令牌。',cloud_storage_unavailable:'云端配置存储暂时无法读取，请保留当前配置文件。',cloud_storage_write_failed:'云端配置保存失败，原设置仍然保留。',device_busy:"设备正忙，请稍后再试。",invalid_wifi_ssid:'网络名称不能为空，且最多 32 字节。',invalid_wifi_password:'请输入有效的无线网络密码；更换网络时需要重新填写。',stop_before_wifi_scan:'请先停止当前动作，再搜索无线网络。',updating_or_restarting:'设备正在更新或重启，请稍后再试。',invalid_delay:'等待时间无效，请参考命令参数说明。',unsupported_action:'动作类型无效，请参考命令参数说明。',expected_NOW_prefix:'命令需要以 NOW_ 开头。',repeat_must_be_decimal_1_to_65535:'循环次数应为 1–65535 的十进制整数。',invalid_step:'步骤格式有误，请参考命令参数说明。',invalid_channel:'接口编号无效。',command_too_long:'命令过长，最多输入 256 个字符。',busy:'设备正在执行，请先停止或等待。',stop_before_saving:'请先停止当前动作再保存。',config_changed_reload:'其他页面或原厂应用 已修改配置，请先重新载入。',action_used_by_task:'此动作仍被任务使用，请先删除相关任务。',one_time_task_is_in_the_past:'单次任务时间已过去，请设置将来的时间。',invalid_schedule_or_missing_action:'请检查时间、周期、星期和执行动作。',action_limit_16:'最多保存 16 个动作。',task_limit_16:'最多保存 16 个本地任务。'};
function placeNotice(){
 const el=$('notice');
 if(currentPage==='actions'&&!$('actionEditor').hidden)$('actionFeedback').append(el);
 else if(currentPage==='device')$('deviceFeedback').append(el);
 else document.querySelector('main').prepend(el);
}
function note(text,error=false){placeNotice();$('notice').hidden=!text;$('notice').textContent=text;$('notice').classList.toggle('error',error);}
async function api(path,data){const r=await fetch(path,{method:data!==undefined?'POST':'GET',cache:'no-store',headers:data!==undefined?{'Content-Type':'application/json'}:{},body:data!==undefined?JSON.stringify(data):undefined,signal:AbortSignal.timeout(12000)});const j=await r.json();if(!r.ok){const e=Error(messages[j.error]||'设备暂时无法完成此操作，请检查输入和当前状态。');e.rejected=true;e.code=j.error;throw e;}return j;}
function newId(){return Math.floor(Math.random()*2147483646)+1;}
function formatTime(epoch){return epoch?new Intl.DateTimeFormat('zh-CN',{timeZone:'Asia/Shanghai',year:'numeric',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit',second:'2-digit',hour12:false}).format(new Date(epoch*1000)):'—';}
function dateParts(epoch){const iso=new Date(epoch*1000+28800000).toISOString();return [iso.slice(0,10),iso.slice(11,19)];}
function uint(v,min,max,label){const n=Number(v);if(!Number.isInteger(n)||n<min||n>max)throw Error(label+'超出范围');return n;}
function nameValid(name){if(!name.trim()||new TextEncoder().encode(name).length>64)throw Error('名称不能为空；名称较长时请缩短后再保存。');return name.trim();}
function showPage(page){if(page!=='device')closeTapWindow();currentPage=page;placeNotice();for(const p of ['device','actions','tasks','info','wifi','cloud','update'])$(p+'Page').hidden=page!==p;$('settingsNav').hidden=!['info','wifi','cloud','update'].includes(page);document.querySelectorAll('nav [data-page]').forEach(a=>a.classList.toggle('active',a.dataset.page===page||(a.dataset.page==='info'&&['wifi','cloud','update'].includes(page))));document.querySelectorAll('#settingsNav [data-page]').forEach(a=>a.classList.toggle('active',a.dataset.page===page));document.title=({device:'设备控制',actions:'动作管理',tasks:'任务管理',info:'设备信息',wifi:'无线网络',cloud:'原厂云控',update:'固件更新'}[page]||'点击器')+' · 点击器';if(page==='tasks')loadCloudHistory();if(page==='cloud'&&!cloudFormConfig)loadCloudSettings();}
document.querySelectorAll('nav a,#settingsNav a').forEach(a=>a.onclick=e=>{e.preventDefault();history.pushState({},'',a.getAttribute('href'));showPage(a.dataset.page);});
window.onpopstate=()=>showPage(({ '/actions':'actions','/tasks':'tasks','/cloud':'cloud','/info':'info','/wifi':'wifi','/0wifi':'wifi','/wifisave':'wifi','/update':'update','/u':'update'})[location.pathname]||'device');window.onpopstate();
// A manual single tap may hold exactly one more intentional tap. The
// second command gets its own ID only after the first is confirmed idle.
let stopping=false;
const TAP_WINDOW=500;
function canBuffer(p){
 return p?.open && p.boot===boot && currentPage==='device' && !document.hidden &&
  $('quickAction').value==='S' && !mutating && !powerPending && !stopping &&
  !updateBusy && !status?.updating && performance.now()-p.started<TAP_WINDOW;
}
function closeTapWindow(){
 const p=pending;
 if(!p?.open)return;
 p.open=false;p.next=null;clearTimeout(p.timer);refreshButtons();
}
function refreshButtons(){
 const blocked=!boot||!!pending||mutating||powerPending||stopping||updateBusy||status?.updating||status?.state==='running';
 const action=$('quickAction').value,swipe=['U','N'].includes(action);
 const current=pending?.tap,next=pending?.next,ready=canBuffer(pending)&&next==null;
 $('quickSwipe').hidden=!swipe;
 $('tapHint').hidden=action!=='S';
 $('tapHint').textContent=next!=null?'当前 USB'+current+' · 下一次 USB'+next:
  current!=null?'正在处理 USB'+current+(ready?'，可再点一次。':'。'):'可提前点下一次，最多等待一次。';
 document.querySelectorAll('#ports button').forEach((b,i)=>{
  b.disabled=(blocked&&!ready)||(swipe&&i>11);
  b.classList.toggle('tap-active',i===current);
  b.classList.toggle('tap-next',i===next&&current!==next);
 });
 $('testAction').disabled=$('rawRun').disabled=!!blocked;
 $('power').disabled=!status||powerPending||stopping||!!status.updating;
}
function runId(){return Date.now().toString(36)+'-'+Math.random().toString(36).slice(2,12);}
// Only the command POST drives outputs. All progress checks are reads.
let statusVersion=0;
function finishRequest(p,reply){
 if(pending!==p||reply.request_id!==p.id||reply.boot_id!==p.boot)return false;
 const done=reply.state==='completed'&&reply.execution_completed===true;
 if(!done&&reply.state!=='cancelled')return false;
 const next=done&&reply.engine_running===false&&canBuffer(p)?p.next:null;
 clearTimeout(p.timer);pending=null;
 // Discard any full status response sampled before this acknowledgement.
 statusVersion++;
 if(status){
  const other=reply.engine_running===true;
  status={...status,state:other?'running':reply.state,outputs_mask:0,run_source:other?'lan':'idle',running_label:''};
  $('execution').textContent='当前状态：'+stateText(status.state);
 }
 if(next!=null){manualTap(next);return true;}
 note(done?'输出序列执行完成。':'动作已停止。');refreshButtons();return true;
}
async function watchRequest(p){
 if(pending!==p)return;
 let delay=70;
 try{
  const reply=await api('/api/request?id='+encodeURIComponent(p.id)+'&boot_id='+encodeURIComponent(p.boot));
  if(pending!==p)return;
  if(reply.request_id!==p.id||reply.boot_id!==p.boot)throw Error('请求身份不匹配');
  if(finishRequest(p,reply))return;
  const elapsed=performance.now()-p.started;
  delay=p.tap!=null&&elapsed<350?25:elapsed<1000?65:elapsed<5000?200:elapsed<30000?500:1000;
  note('正在执行，已完成 '+reply.completed_loops+' 轮。');
 }catch(e){
  if(pending!==p)return;
  closeTapWindow();delay=1000;
  if(e.code==='boot_id_mismatch'||e.code==='request_unknown_or_evicted'){
   const fresh=await refresh();
   if(pending!==p)return;
   if(fresh&&fresh.state!=='running'&&e.code==='request_unknown_or_evicted'){
    pending=null;refreshButtons();note('未查到本次执行记录，请核对实际输出。命令未自动重发。',true);return;
   }
  }
  note('正在确认原请求状态，命令不会自动重发。',true);
 }
 if(pending===p)setTimeout(()=>watchRequest(p),delay);
}
function manualTap(n){
 if(pending){
  if(canBuffer(pending)&&pending.next==null){pending.next=n;refreshButtons();}
  return;
 }
 run('NOW_'+n.toString(16)+'S01_1',n);
}
async function run(cmd,tap=null){
 if(!boot||pending||mutating||powerPending||stopping||updateBusy||status?.updating||status?.state==='running')return;
 const p={id:runId(),boot,started:performance.now(),tap,next:null,open:tap!=null};
 pending=p;statusVersion++;
 if(p.open)p.timer=setTimeout(()=>{if(pending===p)closeTapWindow();},TAP_WINDOW);
 refreshButtons();note('正在发送…');
 try{
  const j=await api('/api/command',{cmd,request_id:p.id,boot_id:p.boot});
  if(pending!==p)return;
  if(j.request_id!==p.id||j.boot_id!==p.boot)throw Error('请求身份不匹配');
  if(finishRequest(p,j))return;
  note('命令已接收：'+stateText(j.state));
 }catch(e){
  if(pending!==p)return;
  closeTapWindow();
  if(e.rejected){pending=null;note(humanError(e),true);refreshButtons();await refresh();return;}
  note('提交结果尚未确认；仅查询原请求，不会自动重发。',true);
  await refresh();
 }
 // Check around the expected release time, then follow the actual record.
 // Never use the estimate alone to re-enable outputs.
 const quick=/^NOW_[0-9a-f]([SDLUN])0[01]_1$/i.exec(cmd);
 const first=quick?({S:205,D:480,L:1105,U:305,N:305})[quick[1]]:150;
 if(pending===p)setTimeout(()=>watchRequest(p),Math.max(0,first-(performance.now()-p.started)));
}
async function stop(){
 if(stopping)return;
 stopping=true;closeTapWindow();refreshButtons();
 try{await api('/api/stop',{});pending=null;note('当前动作已停止，点击输出已释放。');await refresh();}
 catch(e){note('停止未确认：'+humanError(e),true);}
 finally{stopping=false;refreshButtons();}
}
$('stop').onclick=stop;$('stopAction').onclick=stop;
$('quickAction').onchange=()=>{closeTapWindow();refreshButtons();};
document.addEventListener('visibilitychange',()=>{if(document.hidden)closeTapWindow();});
window.addEventListener('pagehide',closeTapWindow);
window.addEventListener('offline',closeTapWindow);
for(let n=0;n<16;n++){
 const b=document.createElement('button');b.textContent='USB'+n;
 b.onkeydown=e=>{if(e.repeat&&(e.key==='Enter'||e.key===' '))e.preventDefault();};
 b.onclick=()=>{
  const a=$('quickAction').value;
  if(a==='S')manualTap(n);
  else run('NOW_'+n.toString(16)+a+('UN'.includes(a)?'00':'01')+'_1');
 };
 $('ports').appendChild(b);
}
$('rawRun').onclick=()=>run($('rawCommand').value);
$('power').onclick=async()=>{if(!status||powerPending||stopping)return;powerPending=true;closeTapWindow();const target=!status.power_on;refreshButtons();try{await api('/api/power',{on:target});pending=null;note('USB-A 电源已'+(target?'开启':'关闭'));}catch(e){note('电源切换未确认，请查看当前状态；不会自动重试。 '+humanError(e),true);}finally{powerPending=false;await refresh();}};
async function loadConfig(){config=await api('/api/config');for(const id of ['newTask','newAction','newPowerOn','newPowerOff'])$(id).disabled=false;renderLists();$('infoActions').textContent=config.actions.length+' / 16 个';$('infoTasks').textContent=config.tasks.length+' / 16 个';$('infoCloudTasks').textContent=(config.cloud_tasks||[]).length+' / 16 个';}
function isSupply(type){return type==='P'||type==='Q';}
function powerChoice(code){
 const saved=config.actions.find(a=>a.name===types[code]&&a.cmd==='NOW_0'+code+'01_1');
 return saved?String(saved.id):code;
}
function powerType(value){
 if(isSupply(value))return value;
 const a=config.actions.find(a=>String(a.id)===String(value));
 const match=a&&/^NOW_0([PQ])[0-9a-f]+_1$/i.exec(a.cmd);
 return match?match[1]:'';
}
function taskSummary(t){
 const a=config.actions.find(a=>a.id===t.action_id);
 const label=types[powerType(t.action_id)],name=label||a?.name||'';
 const duplicate=label&&t.name===label.replace('USB-A ','USB-A 定时');
 const when=t.type==='interval'?'每 '+t.interval_s+' 秒':kinds[t.type]+' '+dateParts(t.start_at)[1];
 return (t.enabled?'启用 · ':'停用 · ')+when+(name&&!duplicate?' · '+name:'');
}
function renderLists(){
 renderList('actionList',config.actions,action?.id,selectAction,a=>{const label=types[powerType(a.id)];return label&&label!==a.name?label:decodeCommand(a.cmd).steps.length+' 步';});
 renderList('taskList',config.tasks,task?.id,selectTask,taskSummary);
 const select=$('taskAction'),old=select.value;
 select.replaceChildren(new Option('请选择执行动作',''));
 const supply=document.createElement('optgroup');supply.label='USB-A 总电源';
 const builtins=['Q','P'].map(powerChoice);
 for(const code of ['Q','P'])supply.append(new Option(types[code],powerChoice(code)));
 select.append(supply);
 const actions=document.createElement('optgroup');actions.label='已保存的动作';
 for(const a of config.actions)if(!builtins.includes(String(a.id)))actions.append(new Option(a.name,a.id));
 if(actions.childElementCount)select.append(actions);
 const selected=dirtyTask&&old?old:task?String(task.action_id):old;
 select.value=isSupply(selected)?powerChoice(selected):selected;
 const box=$('cloudTasks');box.replaceChildren();for(const c of config.cloud_tasks||[]){const p=document.createElement('p');p.textContent='槽位 '+c.slot+' · '+(c.valid?(c.enabled?'已启用':'已停用')+' · '+kinds[c.type]:'无法解析')+' · 下次 '+formatTime(c.next_at);box.appendChild(p);}if(!box.children.length)box.textContent='暂无原厂任务；本地创建的任务不会写入原厂云端。';}
function renderList(id,items,selected,choose,detail){const box=$(id);box.replaceChildren();if(!items.length){const p=document.createElement('div');p.className='empty';p.textContent='尚未保存';box.appendChild(p);}for(const item of items){const b=document.createElement('button');b.textContent=item.name;b.classList.toggle('selected',item.id===selected);const small=document.createElement('small');small.textContent=detail(item);b.appendChild(small);b.onclick=()=>choose(item.id);box.appendChild(b);}}
function decodeCommand(cmd){const match=/^NOW_(.+)_(\d+)$/.exec(cmd);if(!match)throw Error('动作命令无法解析');return {repeat:Number(match[2]),steps:match[1].split(',').map(s=>({channel:parseInt(s[0],16),type:s[1],delay:s.slice(2).split('-').map(v=>parseInt(v,16)).join('-')}))};}
function encodeAction(){const name=nameValid($('actionName').value),repeat=uint($('actionRepeat').value,1,65535,'循环次数');if(!action.steps.length)throw Error('至少添加一个步骤');const steps=action.steps.map((s,i)=>{const label='第 '+(i+1)+' 步';
if('UN'.includes(s.type)&&s.channel>11)throw Error(label+'需要连续五路，请选择 USB0 至 USB11。');
const ch=isSupply(s.type)?0:uint(s.channel,0,15,'点击头');if(!types[s.type])throw Error('动作类型无效');if(!/^\d+(-\d+)?$/.test(String(s.delay)))throw Error(label+'请填写毫秒数或范围，例如 0、30、30-50。');const ends=String(s.delay).split('-');const lo=uint(ends[0],0,65535000,label+'等待时间');const hi=ends.length===2?uint(ends[1],lo,65535000,'随机等待上限'):lo;return ch.toString(16)+s.type+lo.toString(16).padStart(2,'0')+(ends.length===2?'-'+hi.toString(16).padStart(2,'0'):'');});const cmd='NOW_'+steps.join(',')+'_'+repeat;if(cmd.length>256)throw Error('动作过长，请减少步骤（命令最多 256 字符）。');return {id:action.id,name,cmd};}
function markAction(){
 action.pristineStep=false;dirtyAction=true;$('actionDirty').textContent='有未保存的修改';
 if(action.autoName){
  const single=action.steps.length===1&&isSupply(action.steps[0].type);
  $('actionName').value=single?types[action.steps[0].type]:action.name;
 }
}
function selectAction(id){if(dirtyAction&&!confirm('放弃当前未保存的动作修改？'))return;const a=config.actions.find(a=>a.id===id);action={...a,...decodeCommand(a.cmd)};dirtyAction=false;renderAction();}
function renderAction(){$('actionEmpty').hidden=true;$('actionEditor').hidden=false;placeNotice();$('actionName').value=action.name;$('actionRepeat').value=action.repeat;$('actionDirty').textContent=dirtyAction?'尚未保存到板子':'';renderSteps();renderLists();}
function swipeHints(){
 const box=$('swipeHints');box.replaceChildren();
 action.steps.forEach((s,i)=>{
  if(!'UN'.includes(s.type))return;
  const msg=document.createElement('p'),n=s.channel,v=String(s.delay);
  const path=Array.from({length:5},(_,k)=>'USB'+(n+(s.type==='U'?k:4-k))).join(' → ');
  const time=v==='0'?'每阶段 30 毫秒，约 0.3 秒，无额外等待。':/^\d+$/.test(v)&&Number(v)>0?'每阶段 '+v+' 毫秒，含末尾等待共约 '+Number(((11*Number(v)+1000)/1000).toFixed(3))+' 秒。':'可填写 0 或正整数毫秒，支持范围。';
  msg.textContent='第 '+(i+1)+' 步 · '+(n>11?'请选择 USB0 至 USB11 作为起始口。':path+'。'+time);box.appendChild(msg);
 });
}
function renderSteps(){
 swipeHints();
 const body=$('steps');body.replaceChildren();
 action.steps.forEach((s,i)=>{
  const tr=document.createElement('tr'),power=isSupply(s.type);
  if(power)tr.className='supply-row'+(s.type==='P'?' off':'');
  const td=()=>{const c=document.createElement('td');tr.appendChild(c);return c;};
  const channel=document.createElement('select');channel.setAttribute('aria-label','步骤 '+(i+1)+' 控制对象');
  channel.add(new Option('USB-A','power'));
  for(let n=0;n<16;n++){
   const opt=new Option('USB'+n,n);opt.disabled='UN'.includes(s.type)&&n>11;channel.add(opt);
  }
  channel.value=power?'power':String(s.channel);
  channel.onchange=()=>{
   if(channel.value==='power'){s.channel=0;s.type='Q';}
   else{s.channel=Number(channel.value);if(power)s.type='S';}
   markAction();renderSteps();
  };
  td().appendChild(channel);
  const type=document.createElement('select');type.setAttribute('aria-label','步骤 '+(i+1)+' 动作');
  for(const [key,value] of Object.entries(types)){
   if(!power||isSupply(key))type.add(new Option(power?value.replace('USB-A ',''):value,key));
  }
  type.value=s.type;
  type.onchange=()=>{
   if(!'UN'.includes(s.type)&&'UN'.includes(type.value)&&s.delay==='1000')s.delay='0';
   if(isSupply(type.value))s.channel=0;
   s.type=type.value;markAction();renderSteps();
  };
  td().appendChild(type);
  const delay=document.createElement('input');delay.inputMode='numeric';delay.value=s.delay;delay.setAttribute('aria-label','步骤 '+(i+1)+' 等待时间');delay.oninput=()=>{s.delay=delay.value;markAction();swipeHints();};td().appendChild(delay);const ops=td();const up=document.createElement('button');up.textContent='↑';up.className='secondary up';up.title='上移步骤';up.disabled=i===0;up.onclick=()=>{[action.steps[i-1],action.steps[i]]=[action.steps[i],action.steps[i-1]];markAction();renderSteps();};ops.appendChild(up);const del=document.createElement('button');del.textContent='×';del.className='danger';del.title='删除步骤';del.onclick=()=>{action.steps.splice(i,1);markAction();renderSteps();};ops.appendChild(del);body.appendChild(tr);});}
$('newAction').onclick=()=>{if(dirtyAction&&!confirm('放弃当前未保存的动作修改？'))return;action={id:newId(),name:'动作 '+(config.actions.length+1),repeat:1,pristineStep:true,steps:[{channel:0,type:'S',delay:'1000'}]};dirtyAction=true;renderAction();};
$('addStep').onclick=()=>{if(action.steps.length>=50){note('最多 50 个步骤，且总命令不超过 256 字符。',true);return;}action.steps.push({channel:Math.min(action.steps.length,15),type:'S',delay:'1000'});markAction();renderSteps();};
function addPowerStep(type){
 const only=action.pristineStep||!action.steps.length;
 if(!only&&action.steps.length>=50){note('最多 50 个步骤。',true);return;}
 const step={channel:0,type,delay:'1'};
 if(only){
  action.steps=[step];
  if(action.pristineStep&&$('actionName').value===action.name)action.autoName=true;
 }else action.steps.push(step);
 markAction();renderSteps();
}
$('addPowerOn').onclick=()=>addPowerStep('Q');
$('addPowerOff').onclick=()=>addPowerStep('P');
$('actionName').oninput=$('actionRepeat').oninput=e=>{if(e.target===$('actionName'))action.autoName=false;dirtyAction=true;$('actionDirty').textContent='有未保存的修改';};
$('testAction').onclick=()=>{try{run(encodeAction().cmd);}catch(e){note(humanError(e),true);}};
async function save(path,data){if(mutating)return false;mutating=true;refreshButtons();try{await api(path,{...data,revision:config.revision});await loadConfig();note('已保存到设备中，关闭网页或断电后仍保留。');return true;}catch(e){note(humanError(e)+(e.rejected?'':'。保存结果未确认，请重新载入板内列表核对，不要连续重复提交。'),true);if(e.rejected&&e.message===messages.config_changed_reload)await loadConfig();return false;}finally{mutating=false;refreshButtons();}}
$('saveAction').onclick=async()=>{try{const a=encodeAction();if(await save('/api/actions',a)){action={...a,...decodeCommand(a.cmd)};dirtyAction=false;renderAction();}}catch(e){note(humanError(e),true);}};
$('deleteAction').onclick=async()=>{if(!action||!confirm('删除这个动作？正在引用它的任务需要先删除。'))return;if(await save('/api/actions',{id:action.id,delete:true})){action=null;dirtyAction=false;$('actionEditor').hidden=true;$('actionEmpty').hidden=false;renderLists();}};
function markTask(){dirtyTask=true;$('taskDirty').textContent='有未保存的修改';}
function typeVisibility(){
 const selected=$('taskAction').value,code=powerType(selected);
 $('taskPowerHint').hidden=!code;
 $('taskPowerHint').textContent=code?'到时将'+(code==='Q'?'开启':'关闭')+'全部 USB-A 供电。'+(isSupply(selected)?'首次保存会同时创建一个可复用的电源动作。':''):'';
 $('taskJitter').max=86400/Number($('taskJitterUnit').value);$('intervalLabel').hidden=$('taskType').value!=='interval';$('weekdaySection').hidden=!['daily','weekly'].includes($('taskType').value);}
for(const [day,name] of [[1,'一'],[2,'二'],[3,'三'],[4,'四'],[5,'五'],[6,'六'],[0,'日']]){const label=document.createElement('label');const input=document.createElement('input');input.type='checkbox';input.value=day;input.onchange=markTask;label.append(input,'周'+name);$('weekdays').appendChild(label);}
function selectTask(id){if(dirtyTask&&!confirm('放弃当前未保存的任务修改？'))return;task={...config.tasks.find(t=>t.id===id)};dirtyTask=false;renderTask();}
function renderTask(){$('taskEditor').hidden=false;$('taskEmpty').hidden=true;renderLists();$('taskName').value=task.name;$('taskType').value=task.type;$('taskAction').value=task.action_id;const [date,time]=dateParts(task.start_at);$('taskDate').value=date;$('taskTime').value=time;$('taskInterval').value=task.interval_s;setJitter(task.jitter_s);$('taskEnabled').checked=task.enabled;document.querySelectorAll('#weekdays input').forEach(c=>c.checked=!!(task.weekdays&(1<<Number(c.value))));$('taskNext').textContent='下次预计：'+formatTime(task.next_at)+'；上次已处理：'+formatTime(task.last_due);$('taskDirty').textContent=dirtyTask?'尚未保存到板子':'';typeVisibility();}
function newTask(code){
 if(dirtyTask&&!confirm('放弃当前未保存的任务修改？'))return;
 const start=(status?.epoch||Math.floor(Date.now()/1000))+300;
 task={id:newId(),name:code?'USB-A 定时'+(code==='Q'?'通电':'断电'):'任务 '+(config.tasks.length+1),
  action_id:code?powerChoice(code):(config.actions.find(a=>!powerType(a.id))?.id||''),type:'once',enabled:true,start_at:start,
  seconds_of_day:(start+28800)%86400,weekdays:127,interval_s:3600,jitter_s:0};
 dirtyTask=true;renderTask();
}
$('newTask').onclick=()=>newTask();
$('newPowerOn').onclick=()=>newTask('Q');
$('newPowerOff').onclick=()=>newTask('P');
for(const id of ['taskName','taskAction','taskType','taskDate','taskTime','taskInterval','taskJitter','taskJitterUnit','taskEnabled'])$(id).oninput=()=>{
 if(id==='taskAction'&&/^USB-A 定时(通电|断电)$/.test($('taskName').value)){
  const code=powerType($('taskAction').value);
  $('taskName').value=code?'USB-A 定时'+(code==='Q'?'通电':'断电'):'任务 '+(config.tasks.length+1);
 }
 markTask();typeVisibility();
};
function taskTarget(){
 const value=$('taskAction').value;
 if(isSupply(value))return {action_id:0,usb_power:value==='Q'};
 if(!value)throw Error('请选择 USB-A 通电、断电或已保存的动作。');
 return {action_id:uint(value,1,2147483647,'执行动作')};
}
function encodeTask(){const date=$('taskDate').value,time=$('taskTime').value;if(!/^\d{4}-\d{2}-\d{2}$/.test(date)||!/^([01]\d|2[0-3]):[0-5]\d(:[0-5]\d)?$/.test(time))throw Error('日期请填写 年-月-日，时间请填写 24 小时制的 时:分:秒');const start=Date.parse(date+'T'+time+'+08:00')/1000;if(!Number.isInteger(start)||start<1735689600||start>=4102444800||dateParts(start)[0]!==date)throw Error('请选择有效的日期和时间');const parts=time.split(':').map(Number);const kind=$('taskType').value;let weekdays=0;document.querySelectorAll('#weekdays input:checked').forEach(c=>weekdays|=1<<Number(c.value));const enabled=$('taskEnabled').checked;if(['daily','weekly'].includes(kind)&&enabled&&!weekdays)throw Error('至少选择一个星期');const interval=uint($('taskInterval').value,60,31536000,'周期'),jitter=uint(Number($('taskJitter').value)*Number($('taskJitterUnit').value),0,86400,'随机延迟');if(kind==='interval'&&jitter>=interval)throw Error('随机延迟必须小于周期');return {id:task.id,name:nameValid($('taskName').value),...taskTarget(),type:kind,enabled,start_at:start,seconds_of_day:parts[0]*3600+parts[1]*60+(parts[2]||0),weekdays,interval_s:interval,jitter_s:jitter};}
$('saveTask').onclick=async()=>{try{const t=encodeTask();if(await save('/api/tasks',t)){task={...config.tasks.find(x=>x.id===t.id)};dirtyTask=false;renderTask();}}catch(e){note(humanError(e),true);}};
$('deleteTask').onclick=async()=>{if(!task||!confirm('删除这个任务？'))return;if(await save('/api/tasks',{id:task.id,delete:true})){task=null;dirtyTask=false;$('taskEditor').hidden=true;$('taskEmpty').hidden=false;renderLists();}};
$('pauseAutomation').onclick=async()=>{try{await api('/api/automation',{paused:!status.automation_paused});note(status.automation_paused?'任务已恢复，等待下次到期。':'全部定时任务已暂停，当前动作已停止；重启后会恢复。');await refresh();}catch(e){note(humanError(e),true);}};
$('initStorage').onclick=async()=>{if(!confirm('这会清空保存的动作、任务及原厂动作记录。确定初始化？'))return;try{await api('/api/storage/init',{confirm:'ERASE_TASK_STORAGE'});action=task=null;dirtyAction=dirtyTask=false;await loadConfig();await refresh();note('存储已初始化。任务暂时暂停，可在任务页恢复。');}catch(e){note(humanError(e),true);}};
async function refresh(){
 if(updateBusy)return;
 const version=++statusVersion;
 try{
  const s=await api('/api/status');
  if(version!==statusVersion)return;
  if(pending&&s.boot_id!==pending.boot){closeTapWindow();note('设备已重启，上一请求结果无法确认，请检查实物。',true);pending=null;}
  boot=s.boot_id;status=s;renderStatus(s);refreshButtons();return s;
 }catch(e){
  if(version!==statusVersion)return;
  closeTapWindow();$('connection').textContent='连接或查询失败';refreshButtons();
 }
}
async function poll(){if(!pending||performance.now()-pending.started>750)await refresh();setTimeout(poll,1000);}loadConfig().then(()=>note('')).catch(e=>note('读取配置失败：'+humanError(e),true));poll();
window.addEventListener('beforeunload',e=>{if(dirtyAction||dirtyTask||dirtyCloud||updateBusy){e.preventDefault();e.returnValue='';}});
</script></body></html>)HTML";
