# 构建说明

本文说明从源码编译 VideoWall（Windows 版）。仓库只放代码，FFmpeg 静态库与素材都不入库。

## 1. 工具链

- [MSYS2](https://www.msys2.org/)（UCRT64 环境），安装后执行：

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc make nasm diffutils
```

- [Inno Setup 6](https://jrsoftware.org/isdl.php)（只有打安装包时需要，`ISCC.exe` 会被脚本自动找到）

`build.ps1` 会按 `%MSYS2_ROOT%` → `D:\Msys2` → `C:\msys64` → `%LOCALAPPDATA%\Programs\msys64` 的顺序找工具链，
也可以用 `-Msys2Root <路径>` 显式指定。

## 2. 编译 FFmpeg 静态库

本项目只要解码，不需要编码器、滤镜、网络和设备模块。项目实际使用的 configure 参数：

```bash
./configure \
  --prefix=/e/videowall/third_party/ffmpeg-build \
  --target-os=mingw32 --arch=x86_64 \
  --enable-static --disable-shared \
  --disable-programs --disable-doc --disable-network --disable-autodetect \
  --disable-everything \
  --enable-avcodec --enable-avformat --enable-avutil --enable-swscale --enable-swresample \
  --enable-decoder='hevc,h264,av1,vp9' \
  --enable-parser='hevc,h264,av1,vp9' \
  --enable-demuxer='mov,matroska' \
  --enable-protocol=file \
  --enable-w32threads
make -j && make install
```

注意事项：

- **不要**加 `--enable-gpl` 或 `--enable-nonfree`，本项目按 LGPL-2.1-or-later 使用 FFmpeg
- 目标是 MSYS2 UCRT64 的 gcc，编译前确认 `gcc -dumpmachine` 输出 `x86_64-w64-mingw32`
- 产物目录里需要有 `include\libavcodec\...` 和 `lib\libavcodec.a` 等静态库
- 把产物放到 `third_party\ffmpeg-build`（默认位置），或用 `build.ps1 -FFmpegDir <路径>` 指定

生成静态库时如果报 `nasm` 缺失，先 `pacman -S nasm`；汇编优化对 8K 软解开销影响很大，不要关。

## 3. 编译程序

```powershell
.\build.ps1                                    # 输出 app\VideoWall.exe
.\build.ps1 -Pack                              # 再打安装包，输出 dist\VideoWall_Setup_x.y.z.w.exe
.\build.ps1 -Pack -OutDir D:\Releases          # 安装包另存到指定目录
```

脚本做三件事：`windres` 编 `installer\app.rc` → `g++` 静态链接 `main.cpp` 与全部头文件实现 → （可选）`ISCC` 打安装包。

链接的系统库：`d3d11 dxgi d3dcompiler dcomp dwmapi mfplat mfreadwrite mfuuid windowscodecs uxtheme wtsapi32` 等，
全部来自 Windows SDK / MinGW 运行时，不需要额外依赖。

## 4. 运行与调试

```powershell
$env:VW_LOG = '1'      # 打开 debug.log（写在 exe 同级）
$env:VW_DIAG = '1'     # 额外输出全屏判定过程，排查"为什么没暂停"
.\app\VideoWall.exe
```

- 配置文件在 `HKCU\Software\VideoWallOfficial`
- 壁纸素材目录是 exe 同级的 `wallpapers`
- `-silent` 参数表示静默启动（不弹主窗口，只上壁纸），开机自启用的就是它
- 调试实例可以用环境变量 `VW_DEBUG_INSTANCE=1` 隔离配置

## 5. 自动化测试

```powershell
pwsh -NoProfile -File .\tests\smoke-test.ps1 -AppDir "$env:LOCALAPPDATA\Programs\VideoWall"
```

需要程序已安装、桌面处于解锁状态。脚本会临时改配置并重启程序，结束时还原。
`tests\winprobe.ps1` 是辅助脚本，用来造「无边框全屏」和「普通最大化」两种窗口，验证全屏判定。

## 6. 打包注意事项

- 安装包 `DefaultDirName={localappdata}\Programs\VideoWall`，`PrivilegesRequired=lowest`，不需要管理员权限
- 卸载会清掉 `HKCU\Software\VideoWallOfficial` 与 `Run` 启动项
- 安装包里的许可文本是 `installer\软件许可与免责声明.txt`，改协议时同时改 `src\07_agreement.h` 里的两份文字