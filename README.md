# VideoWall 动态壁纸（Windows）

[![最新版本](https://img.shields.io/github/v/release/PeakMurdo/VideoWall)](https://github.com/PeakMurdo/VideoWall/releases/latest)
[![许可证](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![平台](https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-lightgrey)]()

把本地视频、图片渲染成桌面动态壁纸的小工具：单文件 exe、不联网、不上传、无广告统计。
纯 Win32 + Direct3D 11 实现，解码优先走系统 Media Foundation，缺解码器时用静态链接的 FFmpeg 兜底。

- 桌面图层直绘：挂到 `WorkerW`，不吃一台机器两份解码
- HEVC / H.264 / AV1 / VP9，最高支持 8K（能不能硬解看显卡）
- 自动暂停：锁屏、显示器休眠、夜间时段、电池供电、前台全屏应用（可逐项开关）
- 高负载自动降帧、全屏时自动降速
- 轮换播放：播完就换 / 播 N 秒就换 / 一直循环这条；图片单独设停留时间
- 支持多显示器、填充方式（适应 / 拉伸 / 平铺）、亮度对比度饱和度 gamma 微调
- 托盘常驻、开机自启（可选）、Ctrl + Alt + W 快速退出

> 仓库**不包含任何壁纸素材**。请使用你自己拥有权利的视频/图片，素材版权责任自负。

## 系统要求

- Windows 10 1809 及以上 / Windows 11，x64
- 显卡支持 Direct3D 11（8K、HEVC 硬解需要较新的 GPU）
- 源码构建：MSYS2 UCRT64（g++ 13+）、Inno Setup 6（仅打安装包时需要）

## 下载安装

最新版安装包：[VideoWall_Setup_2.3.8.5.exe](https://github.com/PeakMurdo/VideoWall/releases/download/v2.3.8.5/VideoWall_Setup_2.3.8.5.exe)（8.7 MB，无需管理员权限，装到 `%LOCALAPPDATA%\Programs\VideoWall`）

所有版本见 [Releases](https://github.com/PeakMurdo/VideoWall/releases/latest)。Windows 可能会对未签名的安装包弹 SmartScreen 提示，点「更多信息 → 仍要运行」即可。

装好之后：

1. 打开程序，点「＋ 添加」选择视频，双击列表项上壁纸
2. 素材也可以直接丢进程序目录的 `wallpapers` 文件夹
3. 设置里可以调换片时机、全屏暂停、开机自启等

## 从源码构建

```powershell
# 准备 FFmpeg 静态库（见 docs\BUILD.md），默认放在 third_party\ffmpeg-build
.\build.ps1            # 只编 exe -> app\VideoWall.exe
.\build.ps1 -Pack      # 编 exe + 打安装包 -> dist\
```

## 目录结构

```
main.cpp              入口：单实例、托盘、主窗口
src/00_common.h       公共：版本号、日志、路径、显卡选择
src/01_media.h        解码：Media Foundation 优先，FFmpeg 软解兜底
src/02_render.h       D3D11 + DirectComposition 渲染
src/03_wallpaper.h    壁纸引擎线程：挂 WorkerW、播放、淡入、自愈
src/04_state.h        全局状态与配置：暂停判定、全屏判定、配置读写
src/05_settings.h     设置窗口
src/06_ui.h           主界面、托盘、列表、状态栏
src/07_agreement.h    隐私政策 / 用户协议文本
src/softdec.h         FFmpeg 软解封装
installer/            Inno Setup 脚本、图标、许可文本
tests/                自动化冒烟测试（PowerShell）
docs/BUILD.md         构建与 FFmpeg 编译细节
```

## 自动化测试

`tests\smoke-test.ps1` 通过「改注册表配置 + 重启进程 + 造窗口 + 读 debug.log + 桌面截图差分」跑一遍核心链路，覆盖安装完整性、单实例、启动链路、短片循环不冻结、最大化不误判、全屏暂停与恢复、定时换片、图片壁纸、8K 素材。

```powershell
# 需要已安装的版本；建议先关掉其它会抢焦点的窗口
pwsh -NoProfile -File .\tests\smoke-test.ps1
```

跑完会在 `tests\` 下生成 Markdown 报告。视觉类断言需要桌面处于解锁状态。锁屏、显示器休眠、夜间时段、电池供电这类需要真机状态的用例，脚本里标注为人工验证。

调试时打开日志：设置环境变量 `VW_LOG=1` 再启动，日志写在程序目录 `debug.log`；再加 `VW_DIAG=1` 会把全屏判定的每一步打出来。

## 已知限制

- 8K 或冷门编码能否播放取决于显卡解码能力，缺硬解会退回软解，CPU 占用明显升高
- 少数素材（例如时长信息缺失的分片 MP4）读不到时长，进度条不显示，播放本身正常
- 只在 Windows 上验证过；高 DPI 多屏混合缩放场景未做穷举测试
- 桌面图层依赖 explorer 的 `WorkerW`，第三方桌面整理软件可能冲突

## 许可证

代码以 [MIT](LICENSE) 发布，Copyright (c) 2026 PeakMurdo。
第三方组件与静态链接的合规说明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

## English

VideoWall is a lightweight live-wallpaper app for Windows: it draws local videos and images
onto the desktop layer (WorkerW) with Direct3D 11, decodes through Media Foundation with a
static FFmpeg fallback, and pauses automatically for lock screen, display sleep, night hours,
battery power and fullscreen apps. No network, no telemetry, no bundled wallpapers.
Source is MIT licensed. Build instructions: [docs/BUILD.md](docs/BUILD.md).