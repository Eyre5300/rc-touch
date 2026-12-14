# 局域网 API

HTTP 80，JSON 响应。写请求使用 `Content-Type: application/json`。仅接受本地网段或本板恢复热点客户端；浏览器写操作还检查 Origin。接口没有账户登录，应放在可信局域网中。

| 路径 | 方法 | 用途 |
|---|---|---|
| `/api/status` | GET | 设备、联网、校时、执行和云控状态，不返回密钥 |
| `/api/command` | POST | `cmd`，可附 `request_id` 和对应 `boot_id` |
| `/api/request?id=…&boot_id=…` | GET | 查询已接受请求；超时后只查结果，不自动重发点击 |
| `/api/stop` | POST | `{}` 停止当前动作 |
| `/api/power` | POST | `{"on":true}` / `false`，先停止动作再切换 |
| `/api/config` | GET | 动作、本地任务、原厂任务及 revision |
| `/api/actions`、`/api/tasks` | POST | 保存/删除，必须携带当前配置 revision |
| `/api/automation` | POST | `{"paused":true}` / `false` |
| `/api/cloud-history` | GET | 最近 16 条原厂动作记录 |
| `/api/cloud-config` | GET | 云控配置摘要、独立 revision、has_token、到期时间；不返回 token |
| `/api/cloud-config` | POST | `revision, enabled, product_id, device_name, token` |
| `/api/wifi/networks` | GET | 扫描结果；`?refresh=1` 启动异步扫描 |
| `/api/wifi` | POST | `ssid, password, open`；同网络空密码保留原密码 |
| `/api/reboot` | POST | `{}` 软件重启 |

`/api/cloud-config` 的 revision 与动作任务 revision 相互独立。`token` 为空仅在产品/设备名称未改变时保留旧令牌。只接受作用范围精确匹配此产品和设备的令牌，拒绝产品级管理令牌。配置保存在本板 Flash，不会向原厂上传本地动作列表。

命令示例：`NOW_0S1f4,1S1f4,2S1f4_1`，USB0、USB1、USB2 顺序单击，每步等待 500ms。`NOW__0` 停止。动作码 S/D/L 为单击/双击/长按，U/N 为相邻五路滑动，P/Q 为 USB-A 断电/通电。步骤等待时间采用十六进制毫秒，循环次数采用十进制。完整说明位于设备控制页的参数帮助。

发送命令后，设备以 HTTP 202 确认接收，独立定时器按阶段驱动输出。同一时刻只运行一组动作，执行中提交其他动作会得到忙碌响应。网页按请求编号查询完成状态，普通单击约 201 毫秒，网络耗时另计。

操作系统或 HTTP 回包不明确时，不应自动重发物理操作。`completed` 仅表示输出序列完成，没有触摸识别反馈。

## 五路滑动

将五路触点按顺序接在连续的 USB 接口上，起始口可选 USB0 至 USB11。只添加一步，选择这五路中编号最小的接口。请先确认这五路均已接到对应的滑动头。建议首次循环 1 次。

| 从 USB0 开始 | 命令 | 输出顺序 |
| --- | --- | --- |
| 上滑 | `NOW_0U00_1` | USB0 → USB1 → USB2 → USB3 → USB4 |
| 下滑 | `NOW_0N00_1` | USB4 → USB3 → USB2 → USB1 → USB0 |

自 1.3.2 起，动作管理可填写 0。协议对应两位 `00`。普通点击保留按下和释放时长，完成后不额外等待。滑动使用 10 个阶段，相邻触点短暂重叠。填 0 时每阶段 30 毫秒，全程约 300 毫秒，之后不额外等待。

正数滑动参数保留原有节奏。按每阶段 30 毫秒计算，命令为 `NOW_0U1e_1`，十个阶段后再等 1030 毫秒，一轮约 1.33 秒。实际方向取决于触点排列，方向相反时切换上滑和下滑即可。旧固件不接受 `00`，请使用正数。
