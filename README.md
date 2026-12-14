# RC-Touch

适用于部分 ESP8266 16 路点击器的中文固件和本机升级助手。可在浏览器中控制点击头、编排动作、设置定时任务，并独立管理每块板子的云控配置。

[下载最新版](https://github.com/Eyre5300/rc-touch/releases/latest) · [首次刷机和升级](docs/migration.md) · [硬件接线](docs/hardware.md) · [局域网 API](docs/api.md)

## 选择下载文件

| 使用场景 | 选择文件 |
| --- | --- |
| 已安装 RC-Touch，想保留本板设置 | 使用通用 `.bin`，在板子网页的固件更新页上传 |
| 首次迁移，使用 Windows x64 | 下载名称中有 `windows-amd64` 的升级助手 |
| 首次迁移，使用 Apple 芯片 Mac | 下载名称中有 `darwin-arm64` 的压缩包，解压后运行助手 |

仅适用于引脚兼容的 ESP-12E/F、4 MiB Flash 板型。刷写前请核对硬件、备份原固件，并确认有可用的恢复方式。

**首次从原厂固件迁移且要用原厂云控，请先准备本板的授权文件。** 只填写 Wi-Fi 名称、密码和板子名称即可生成局域网版个人固件。原厂应用中的设备名称无法代替设备授权。没有授权且必须保留云控时，请暂缓刷机。

## 可以做什么

- 在局域网中控制 USB0 至 USB15、USB-A 电源，直接发送协议命令。手动单击时可提前点下一次，网页会显示当前接口和等待中的接口。
- 保存动作和任务，支持单次、按星期、周期和随机延迟。通过 NTP 获取北京时间。
- 查看网络、校时和最近 16 条原厂动作。联网后仍能进入设置及更新页面。
- 用蓝灯查看网络状态，用绿灯查看点击输出。长按配网键 3 秒可打开恢复热点。

## USB-A 定时开关

在「任务管理 → USB-A 定时供电」中点「定时通电」或「定时断电」，选择日期、时间和重复方式后保存。无需预先创建动作。每天早上通电、晚上断电需要两个任务。北京时间校准后由板子定时执行，网页可以关闭。

在「动作管理 → 添加动作」中，用「＋ 通电步骤」「＋ 断电步骤」组合电源和点击操作。新建动作时，首个电源步骤会替换尚未编辑的默认单击。选择「断电步骤」，等待填 5000 毫秒，再添加「通电步骤」，即可让全部 USB-A 接口断电约 5 秒后恢复。

**电源开关控制全部 USB-A 接口。** 保存时不会切换供电，点击「测试执行」会立即执行整个动作。首次保存定时电源任务时，每种开关状态各需要一个可用的动作位置，后续同类任务复用该动作。

## 保护个人信息

公开固件的个人配置区为空。升级助手在本机生成个人固件，个人固件包含 Wi-Fi 密码及导入的本板授权。**请勿公开个人固件、配置文件、设备页面截图或未经处理的诊断日志。** 公开反馈问题时，只提供版本、板型、去除个人信息的现象和复现步骤。

局域网接口使用 HTTP，没有账户登录。请只在可信网络使用，勿开放公网端口。云控启用时板子会连接原厂服务，时间同步需要访问 NTP。

## 构建与验证

使用 Python 3.12、PlatformIO、Clang、Node.js 22。建议从全新检出目录构建。克隆后执行以下命令启用本地检查，并验证固件。

```sh
git config core.hooksPath .githooks
python3 -m pip install platformio==6.2.0
python3 build_release.py
python3 tools/privacy_check.py --firmware
python3 tests/run_native.py
python3 -m unittest discover -s tests -p 'test_*.py'
python3 tests/json_response_test.py
npm ci
npx playwright install chromium
npm test
```

在目标系统运行 `python3 -m pip install -r tools/installer-requirements.txt` 和 `python3 tools/build_installer.py` 可打包助手。在源码目录运行 `python3 tools/installer.py` 可直接启动本机页面。

[MIT 许可证](LICENSE) · [第三方组件](THIRD_PARTY.txt)
