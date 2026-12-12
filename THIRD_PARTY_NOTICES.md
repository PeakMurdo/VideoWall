# 第三方组件与许可

本项目自身代码以 MIT 许可发布（见 [LICENSE](LICENSE)）。以下第三方组件各自保留原许可，不与 MIT 冲突。

## FFmpeg（静态链接）

- 组件：libavcodec、libavformat、libavutil、libswscale、libswresample
- 版本：n7.1
- 许可：**LGPL-2.1-or-later**（构建时未启用 `--enable-gpl`，也未启用 `--enable-nonfree`）
- 用途：在系统 Media Foundation 无法解码时作为软解兜底（HEVC / H.264 / AV1 / VP9）
- 修改情况：未修改 FFmpeg 源码，仅按需裁剪编译选项

本项目以**静态链接**方式使用 FFmpeg。依据 LGPL v2.1 第 6 条，我们在此提供合规手段：

1. 完整的 FFmpeg 源码可从 <https://ffmpeg.org/download.html> 获取（对应 n7.1 版本），或向本项目提交 Issue 索取
2. 编译参数公开在 [docs/BUILD.md](docs/BUILD.md)，使用相同参数即可生成功能等价的静态库
3. 若需要以替换库的方式重新链接本程序，请提交 Issue，我们会提供对应的目标文件与重链接说明

FFmpeg 许可全文：<https://ffmpeg.org/legal.html>、<https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html>

## GCC / MinGW-w64 运行时

程序用 MSYS2 UCRT64 的 g++ 静态链接，包含 libstdc++、libgcc、winpthread 的静态部分。
这些运行时带有 GCC Runtime Library Exception，允许随程序一同分发，无需开源本项目代码。

## Windows 系统组件

Media Foundation、Direct3D 11、DirectComposition、DirectWrite、WIC、WTS API 等均为 Windows 操作系统的一部分，
随系统提供，本项目只调用不分发。

## 构建期工具（不随程序分发）

- Inno Setup 6：制作安装包，仅构建期使用
- NASM / MSYS2 工具链：编译 FFmpeg 静态库时使用

## 素材

本仓库**不包含**任何壁纸视频或图片。用户自行放入 `wallpapers` 目录的素材，其版权与使用许可由用户自行负责，
项目作者不对用户素材的合法性作任何担保。