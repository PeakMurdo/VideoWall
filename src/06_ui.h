//  主界面：壁纸库（图墙 + 详情面板）、实时状态、预览窗口、轮换调度、托盘
//  1.0.0 新界面：卡片式布局，选中即看详情，应用壁纸有明确回执
#pragma once

#include <map>

#define ID_LIST        2001
#define ID_BTN_ADD     2002
#define ID_BTN_APPLY   2003
#define ID_BTN_DEL     2004
#define ID_BTN_STOP    2005
#define ID_BTN_STAR    2006
#define ID_BTN_UP      2007
#define ID_BTN_DN      2008
#define ID_BTN_SET     2009
#define ID_SEARCH      2010
#define ID_KIND        2011
#define ID_SORT        2012
#define ID_BTN_PREVIEW 2014
#define ID_BTN_PV      2015
#define ID_BTN_FULL    2016
#define ID_GRID        2017
#define ID_ZOOM_OUT    2018
#define ID_ZOOM_IN     2019
#define ID_BTN_LIGHT   2020
#define ID_BTN_GRID    2021
#define ID_TRAY        2100
#define WM_TRAYICON    (WM_APP + 1)
#define WM_APP_THUMB   (WM_APP + 2)
#define HOTKEY_ID      1
#define TIMER_TICK     1

// 调试实例：设 VW_DEBUG_INSTANCE=1 时主窗口用独立类名、跳过单实例检查，
// 好让开发版能跟用户正在用的安装版同时开着截图比对（只用于开发，不影响正常启动）。
static bool DebugInstance()
{
    static int cached = -1;
    if (cached < 0) cached = GetEnvironmentVariableW(L"VW_DEBUG_INSTANCE", nullptr, 0) != 0 ? 1 : 0;
    return cached != 0;
}
static const wchar_t* MainClassName()
{
    return DebugInstance() ? L"VideoWallMainDbg" : L"VideoWallMain";
}

// 主题色板定义在 04_state.h（设置窗口也要用，那边先 include）
static bool EnvOff(const wchar_t* n) { wchar_t b[8] = {}; return GetEnvironmentVariableW(n, b, 8) > 0 && _wtoi(b) != 0; }

// g_wp 定义在 04_state.h

static HWND      g_main = nullptr;
static HWND      g_list = nullptr;
static HWND      g_search = nullptr;
static HWND      g_grid = nullptr;          // 旧的页脚下拉（已不用，保留空指针）
static HIMAGELIST g_imgList = nullptr;
static HFONT     g_fTitle = nullptr, g_fBody = nullptr, g_fSmall = nullptr, g_fBold = nullptr;
static HFONT     g_fLogo = nullptr, g_fChip = nullptr, g_fPaneName = nullptr, g_fHero = nullptr;
static HICON     g_icon = nullptr;
static bool      g_inTray = false;
static bool      g_trayAdded = false;
static bool      g_quitting = false;
static bool      g_stopped = false;      // 用户点了"停止壁纸"，别被守护逻辑救活
static UINT      g_taskbarMsg = 0;
static int       g_dpi = 96;
static int       g_paused = 0;
static std::wstring g_stateText;
static std::wstring g_markPath;       // 上次画 ▶ 标记时的壁纸路径
static ULONGLONG g_applyTick = 0;
static bool      g_readyWarned = false;  // 应用后迟迟没出画面，只提示一次
static int       g_retry = 0;
static int       g_throttled = 0;
static std::vector<int> g_view;                 // 当前可见顺序（g_lib 下标）
static int       g_thumbW = 96, g_thumbH = 54;  // 底部胶片条缩略图（逻辑像素）
static int       g_paneThumbW = 760, g_paneThumbH = 428;  // 主视觉大图
static const wchar_t* kGridName[5] = { L"小", L"中", L"大", L"特大", L"超大" };

// 布局缓存
static RECT      g_rcHeader = {}, g_rcListCard = {}, g_rcPane = {}, g_rcFooter = {}, g_rcToast = {};
static RECT      g_rcHero = {};             // 大图
static RECT      g_rcBar = {};              // 底部悬浮控制条
static RECT      g_rcStrip = {};            // 控制条里的胶片条可视区
static int       g_stripX = 0;              // 胶片条滚动偏移（像素，负值向左）
static int       g_stripHot = -1;           // 鼠标悬停的胶片序号

// 提示条
static std::wstring g_toastText;
static bool      g_toastOk = true;
static ULONGLONG g_toastUntil = 0;
static bool      g_toastWas = false;

// 媒体信息（分辨率 / 帧率 / 时长）
struct MediaMeta { int w = 0, h = 0, fps = 0; long long dur = 0; };

// 大图缩略图（主视觉用）
static std::map<std::wstring, HBITMAP> g_bigThumbs;
// 胶片条小图
static std::map<std::wstring, HBITMAP> g_stripThumbs;
// 网格墙中图（比胶片条大、比主视觉小，数量多的时候才够看）
static std::map<std::wstring, HBITMAP> g_gridThumbs;
static std::vector<std::wstring>       g_gridThumbOrder;
// 媒体信息随缩略图一起缓存在磁盘
static std::map<std::wstring, MediaMeta> g_meta;

// 换片时的交叉淡入：老图压在新图上慢慢化开，切换才不"硬跳"
static std::wstring g_heroPath;          // 当前大图显示的是谁
static std::wstring g_heroFadeFrom;
static ULONGLONG  g_heroFadeT0 = 0;
#define TIMER_ANIM 2

static int D(int v) { return MulDiv(v, g_dpi, 96); }
static void Layout();

// 标题栏
// 系统标题栏跟随界面配色。不染色的标题栏是一条纯白横条 + 系统字体 + 系统按钮，
// 挂在整个自绘的界面上，是"看着旧"的最大来源。Win11 22H2 起这些属性才生效，
// 更早的系统会直接忽略返回值，不影响启动。切主题时要重调一次。
static void ApplyCaptionTheme()
{
    if (!g_main) return;
    int lum = GetRValue(TH().bg) + GetGValue(TH().bg) + GetBValue(TH().bg);
    DWORD dark = lum < 384 ? 1 : 0;
    DwmSetWindowAttribute(g_main, 20, &dark, sizeof(dark));      // DWMWA_USE_IMMERSIVE_DARK_MODE
    DWORD cap = (DWORD)TH().bg, txt = (DWORD)TH().ink, bd = (DWORD)TH().border;
    DwmSetWindowAttribute(g_main, 35, &cap, sizeof(cap));         // DWMWA_CAPTION_COLOR
    DwmSetWindowAttribute(g_main, 36, &txt, sizeof(txt));         // DWMWA_TEXT_COLOR
    DwmSetWindowAttribute(g_main, 34, &bd, sizeof(bd));           // DWMWA_BORDER_COLOR
}

static COLORREF MixC(COLORREF a, COLORREF b, int t)
{
    if (t < 0) t = 0;
    if (t > 100) t = 100;
    int r = (GetRValue(a) * (100 - t) + GetRValue(b) * t) / 100;
    int g = (GetGValue(a) * (100 - t) + GetGValue(b) * t) / 100;
    int bl = (GetBValue(a) * (100 - t) + GetBValue(b) * t) / 100;
    return RGB(r, g, bl);
}

// 自绘控件（全部画在同一张缓冲里，才能做出真正的半透明）
// 以前每个按钮一个子窗口，子窗口必须先铺一块不透明的底色，压在模糊背景上就是
// 一个个灰方块。现在整窗只有搜索框还是 EDIT 子窗口，其余全部自己画自己测坐标。
struct HitBox { int id; RECT r; };
static std::vector<HitBox> g_hits;
static int g_hotId = 0;                    // 悬停控件
static bool g_hotTracked = false;
enum { HS_GLASS = 0, HS_PRIMARY = 1, HS_POPUP = 2, HS_SEG = 3, HS_MINI = 4, HS_TRANSPORT = 5 };

// 类型/排序两个下拉改成自绘按钮（点开弹菜单）。原生 COMBOBOX 在 Win11 上是
// 灰面 + 3D 边 + 系统小三角，跟一排扁平按钮放一起，整条工具栏就它俩显旧。
static int g_kindIdx = 0;                     // 0 全部 / 1 视频 / 2 图片
static std::wstring g_kindText = L"全部类型";
static std::wstring g_sortText = L"按名称";
static const int kKindCount = 4;
static const wchar_t* const kKindNames[kKindCount] = { L"全部类型", L"视频", L"图片", L"星标" };
static const wchar_t* const kKindShort[kKindCount] = { L"全部", L"视频", L"图片", L"星标" };
static const wchar_t* const kSortNames[4] = { L"按名称", L"按大小", L"最近添加", L"自定义顺序" };

// 视图模式
// 壁纸一多，一条胶片条怎么翻都翻不过来。网格墙一次给十几二十张，
// 挑东西靠眼睛扫，不用一张张往右推。
static int  g_viewMode = 0;          // 0 大图预览 / 1 网格墙
static int  g_gridScrollY = 0;
static int  g_gridHot = -1;          // 网格里悬停的格子
static RECT g_rcGrid = { 0, 0, 0, 0 };
static int  g_gridCols = 4, g_gridCellW = 0, g_gridCellH = 0, g_gridGap = 0;
static bool g_viewModeInit = false;

// 网格多选：点一批、删一批，不用一张一张来
static std::vector<std::wstring> g_multi;
static std::wstring g_multiAnchor;   // Shift 连选的起点

// 缩略图（自己解码首帧，比系统缩略图清楚）
struct ThumbJob { std::wstring path; int w, h; };
struct ThumbRes { std::wstring path; int w, h; HBITMAP bmp; MediaMeta meta; };
static std::vector<ThumbJob> g_thumbQueue;
static CRITICAL_SECTION g_thumbCs;
static bool g_thumbCsReady = false;
static std::thread g_thumbThread;
static std::atomic<bool> g_thumbQuit{ false };

static std::wstring ThumbCachePath(const std::wstring& media, int cx, int cy)
{
    WIN32_FILE_ATTRIBUTE_DATA fa = {};
    ULONGLONG sz = 0, tm = 0;
    if (GetFileAttributesExW(media.c_str(), GetFileExInfoStandard, &fa))
    {
        sz = ((ULONGLONG)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
        tm = ((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
    }
    ULONGLONG h = 0x9E3779B1ULL ^ sz ^ (tm * 1000003ULL) ^ (ULONGLONG)cx ^ ((ULONGLONG)cy << 20);
    for (wchar_t c : BaseName(media)) h = h * 131ULL + (ULONGLONG)(unsigned)c;
    wchar_t b[64];
    swprintf(b, 64, L"%016llx.bmp", (unsigned long long)h);
    return PathJoin(PathJoin(g_exeDir, L"thumbs"), b);
}

static HBITMAP LoadBmpFile(const std::wstring& p)
{
    if (!FileExists(p)) return nullptr;
    return (HBITMAP)LoadImageW(nullptr, p.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
}

// 媒体信息跟着缩略图缓存一起写盘，重开程序也能显示分辨率/帧率/时长
static bool LoadMetaFile(const std::wstring& p, MediaMeta& m)
{
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"rb") != 0 || !f) return false;
    int w = 0, h = 0, fps = 0;
    long long dur = 0;
    int n = fscanf_s(f, "%d %d %d %lld", &w, &h, &fps, &dur);
    fclose(f);
    if (n != 4 || w <= 0 || h <= 0) return false;
    m.w = w; m.h = h; m.fps = fps; m.dur = dur;
    return true;
}

static void SaveMetaFile(const std::wstring& p, const MediaMeta& m)
{
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"wb") != 0 || !f) return;
    fprintf(f, "%d %d %d %lld", m.w, m.h, m.fps, m.dur);
    fclose(f);
}

static bool SaveBmpFile(HBITMAP hb, const std::wstring& p)
{
    BITMAP bi = {};
    if (!GetObject(hb, sizeof(bi), &bi) || bi.bmWidth <= 0) return false;
    BITMAPFILEHEADER fh = {};
    BITMAPINFOHEADER ih = {};
    ih.biSize = sizeof(ih);
    ih.biWidth = bi.bmWidth;
    ih.biHeight = bi.bmHeight;
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    DWORD imgSize = (DWORD)bi.bmWidth * bi.bmHeight * 4;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + imgSize;
    FILE* f = _wfopen(p.c_str(), L"wb");
    if (!f) return false;
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    std::vector<BYTE> bits(imgSize);
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bmi = {};
    bmi.bmiHeader = ih;
    bmi.bmiHeader.biHeight = bi.bmHeight;        // BMP 文件是自下而上存的
    GetDIBits(dc, hb, 0, bi.bmHeight, bits.data(), &bmi, DIB_RGB_COLORS);
    DeleteDC(dc);
    fwrite(bits.data(), 1, imgSize, f);
    fclose(f);
    return true;
}

// 把 BGRA 帧画进目标尺寸的 DIB（cover 裁切 + HALFTONE 缩放），再叠时长角标
static HBITMAP FrameToThumb(const VideoFrame& f, int cx, int cy, bool video, LONGLONG durMs)
{
    if (!f.w || !f.h || f.px.empty() || cx < 4 || cy < 4) return nullptr;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = (LONG)f.w;
    bi.bmiHeader.biHeight = -(LONG)f.h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* srcBits = nullptr;
    HBITMAP srcBmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &srcBits, nullptr, 0);
    if (!srcBmp) return nullptr;
    memcpy(srcBits, f.px.data(), (size_t)f.w * 4 * (size_t)f.h);

    BITMAPINFO tb = bi;
    tb.bmiHeader.biWidth = cx;
    tb.bmiHeader.biHeight = -cy;
    void* dstBits = nullptr;
    HBITMAP dstBmp = CreateDIBSection(nullptr, &tb, DIB_RGB_COLORS, &dstBits, nullptr, 0);
    if (!dstBmp) { DeleteObject(srcBmp); return nullptr; }

    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ old = SelectObject(dc, dstBmp);
    HDC sdc = CreateCompatibleDC(nullptr);
    HGDIOBJ olds = SelectObject(sdc, srcBmp);

    // cover：按较大比例铺满，居中裁切
    double k = std::max((double)cx / f.w, (double)cy / f.h);
    int dw = (int)(f.w * k + 0.5), dh = (int)(f.h * k + 0.5);
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchBlt(dc, (cx - dw) / 2, (cy - dh) / 2, dw, dh, sdc, 0, 0, (int)f.w, (int)f.h, SRCCOPY);

    // 时长角标（视频）
    if (video && durMs > 0)
    {
        int total = (int)(durMs / 1000);
        wchar_t buf[32];
        swprintf(buf, 32, L"%d:%02d", total / 60, total % 60);
        HFONT fnt = CreateFontW(-(int)(cy * 0.115), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei UI");
        SelectObject(dc, fnt ? fnt : g_fSmall);
        int tw = 0, th = 0;
        {
            SIZE sz = {};
            GetTextExtentPoint32W(dc, buf, (int)wcslen(buf), &sz);
            tw = sz.cx; th = sz.cy;
        }
        int padX = (int)(cx * 0.035); if (padX < 4) padX = 4;
        RECT chip = { cx - tw - padX * 3, cy - th - padX * 2, cx - padX, cy - padX };
        AAFillRound(dc, chip, (th + padX) / 2, RGB(16, 18, 22), 235);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        DrawTextW(dc, buf, -1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (fnt) DeleteObject(fnt);
    }

    SelectObject(sdc, olds);
    SelectObject(dc, old);
    DeleteDC(sdc);
    DeleteDC(dc);
    DeleteObject(srcBmp);
    return dstBmp;
}

// 圆角：缩略图自己做圆角（角上填图墙底色），四角因此干净地"贴"在页面上，
// 不再靠描边或白卡纸划边界。macOS 照片、音乐都是这么处理封面图的。
static HBITMAP AddMatte(HBITMAP src)
{
    if (!src) return nullptr;
    BITMAP bi = {};
    if (!GetObject(src, sizeof(bi), &bi)) return nullptr;
    int cx = bi.bmWidth, cy = bi.bmHeight;
    if (cx < 40 || cy < 24) return nullptr;

    BITMAPINFO tb = {};
    tb.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    tb.bmiHeader.biWidth = cx;
    tb.bmiHeader.biHeight = -cy;
    tb.bmiHeader.biPlanes = 1;
    tb.bmiHeader.biBitCount = 32;
    tb.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP dst = CreateDIBSection(nullptr, &tb, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dst) return nullptr;

    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ old = SelectObject(dc, dst);

    RECT all = { 0, 0, cx, cy };
    HBRUSH bg = CreateSolidBrush(TH().bg);
    FillRect(dc, &all, bg);
    DeleteObject(bg);

    int rad = cx * 5 / 100;             // 视觉半径约 5%，跟 macOS 缩略图一致
    if (rad < 6) rad = 6;
    if (rad > 16) rad = 16;

    HRGN rgn = CreateRoundRectRgn(0, 0, cx + 1, cy + 1, rad * 2, rad * 2);
    SelectClipRgn(dc, rgn);
    {
        HDC sdc = CreateCompatibleDC(nullptr);
        HGDIOBJ olds = SelectObject(sdc, src);
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, nullptr);
        StretchBlt(dc, 0, 0, cx, cy, sdc, 0, 0, cx, cy, SRCCOPY);
        SelectObject(sdc, olds);
        DeleteDC(sdc);
    }
    SelectClipRgn(dc, nullptr);
    DeleteObject(rgn);

    SelectObject(dc, old);
    DeleteDC(dc);
    return dst;
}

static bool FrameLooksBlack(const VideoFrame& f)
{
    if (!f.w || !f.h || f.px.empty()) return true;
    size_t n = (size_t)f.w * (size_t)f.h;
    long long sum = 0; int cnt = 0;
    for (size_t i = 0; i < n; i += 97)
    {
        const BYTE* p = &f.px[i * 4];
        sum += p[0] + p[1] + p[2];
        ++cnt;
    }
    if (!cnt) return true;
    return (double)sum / (cnt * 3.0) < 14.0;
}

static HBITMAP MakeThumb(const std::wstring& path, int cx, int cy, MediaMeta* outMeta = nullptr)
{
    VideoSource src;
    // 请求 2 倍尺寸解码：屏幕缩放后仍然锐利
    if (!src.Open(path, (UINT)std::min(cx * 2, 640), (UINT)std::min(cy * 2, 400), false))
        return nullptr;

    if (outMeta)
    {
        outMeta->w = (int)src.SrcWidth();
        outMeta->h = (int)src.SrcHeight();
        outMeta->fps = (int)(src.Fps() + 0.5);
        outMeta->dur = src.DurationMs();
    }

    VideoFrame f;
    bool eos = false;
    bool got = false;
    for (int i = 0; i < 8; ++i)              // 片头黑场：往后挪几帧再截
    {
        if (!src.Read(f, eos) || f.px.empty()) break;
        got = true;
        if (!FrameLooksBlack(f) || eos || src.Still()) break;
        if (i >= 2) break;
    }
    // 还是黑的就干脆跳到中间几处取帧
    if (got && FrameLooksBlack(f) && !src.Still())
    {
        LONGLONG dur = src.DurationMs();
        if (dur > 0)
        {
            const double spots[3] = { 0.12, 0.35, 0.62 };
            for (int i = 0; i < 3; ++i)
            {
                src.SeekTo(dur / 1000.0 * spots[i]);
                VideoFrame f2;
                bool e2 = false;
                if (src.Read(f2, e2) && !f2.px.empty())
                {
                    f = std::move(f2);
                    got = true;
                    if (!FrameLooksBlack(f)) break;
                }
            }
        }
    }
    if (!got) return nullptr;

    // 界面上大图和小图都不烙时长角标：时长下面那行字里已经有了，烙在图上只会显得花
    return FrameToThumb(f, cx, cy, !src.Still(), 0);
}

static void ThumbWorker()
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    while (!g_thumbQuit)
    {
        ThumbJob job;
        bool has = false;
        EnterCriticalSection(&g_thumbCs);
        if (!g_thumbQueue.empty()) { job = g_thumbQueue.front(); g_thumbQueue.erase(g_thumbQueue.begin()); has = true; }
        LeaveCriticalSection(&g_thumbCs);
        if (!has) { Sleep(40); continue; }

        std::wstring cache = ThumbCachePath(job.path, job.w, job.h);
        MediaMeta meta;
        bool hasMeta = LoadMetaFile(cache + L".meta", meta);
        HBITMAP bmp = LoadBmpFile(cache);
        if (!bmp)
        {
            bmp = MakeThumb(job.path, job.w, job.h, &meta);
            if (bmp)
            {
                SaveBmpFile(bmp, cache);
                hasMeta = meta.w > 0;
                if (hasMeta) SaveMetaFile(cache + L".meta", meta);
            }
        }
        else if (!hasMeta)
        {
            // 旧缓存没有信息文件：顺手补一次（只解码头部，代价很小）
            VideoSource s;
            if (s.Open(job.path, 64, 36, false))
            {
                meta.w = (int)s.SrcWidth();
                meta.h = (int)s.SrcHeight();
                meta.fps = (int)(s.Fps() + 0.5);
                meta.dur = s.DurationMs();
                if (meta.w > 0) SaveMetaFile(cache + L".meta", meta);
            }
        }
        if (bmp)
        {
            // 缓存里永远存裸画面，装裱只在送进界面前做一次：以后想换风格不用清缓存
            HBITMAP m = AddMatte(bmp);
            if (m) { DeleteObject(bmp); bmp = m; }
        }
        if (bmp && g_main)
        {
            ThumbRes* r = new ThumbRes{ job.path, job.w, job.h, bmp, meta };
            PostMessageW(g_main, WM_APP_THUMB, 0, (LPARAM)r);
        }
    }
    CoUninitialize();
}

static void QueueThumb(const std::wstring& path, int w, int h)
{
    if (!g_thumbCsReady) return;
    EnterCriticalSection(&g_thumbCs);
    bool dup = false;
    for (auto& j : g_thumbQueue)
        if (j.w == w && j.h == h && _wcsicmp(j.path.c_str(), path.c_str()) == 0) { dup = true; break; }
    if (!dup) g_thumbQueue.push_back({ path, w, h });
    LeaveCriticalSection(&g_thumbCs);
}

static void StartThumbThread()
{
    if (!g_thumbCsReady)
    {
        InitializeCriticalSection(&g_thumbCs);
        g_thumbCsReady = true;
    }
    if (!g_thumbThread.joinable())
        g_thumbThread = std::thread(ThumbWorker);
}

// 快捷键 / 自启
static bool AutoStartOn()
{
    wchar_t buf[1024] = {};
    DWORD cb = sizeof(buf);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                        L"VideoWall", RRF_RT_REG_SZ, nullptr, buf, &cb) == ERROR_SUCCESS;
}

void SetAutoStart(bool on)
{
    HKEY k = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                        0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
    if (on)
    {
        std::wstring cmd = L"\"" + PathJoin(g_exeDir, L"VideoWall.exe") + L"\" -silent";
        RegSetValueExW(k, L"VideoWall", 0, REG_SZ, (const BYTE*)cmd.c_str(),
                       (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
    }
    else
    {
        RegDeleteValueW(k, L"VideoWall");
    }
    RegCloseKey(k);
}

// 导入
static std::wstring UniqueTarget(const std::wstring& name)
{
    std::wstring path = PathJoin(g_wallDir, name);
    if (!FileExists(path)) return path;
    std::wstring stem = StripExt(name);
    std::wstring ext = name.substr(stem.size());
    for (int n = 2; n < 999; ++n)
    {
        wchar_t buf[32];
        swprintf(buf, 32, L" (%d)", n);
        path = PathJoin(g_wallDir, stem + buf + ext);
        if (!FileExists(path)) return path;
    }
    return path;
}

static int ImportFiles(const std::vector<std::wstring>& src, bool showError = false)
{
    int added = 0;
    for (const auto& s : src)
    {
        if (!IsMediaFile(s)) continue;
        std::wstring dst = PathJoin(g_wallDir, BaseName(s));
        if (_wcsicmp(dst.c_str(), s.c_str()) == 0) continue;          // 已经在库里
        dst = UniqueTarget(BaseName(s));
        if (!CopyFileW(s.c_str(), dst.c_str(), TRUE))
        {
            LogLine("copy fail %ls -> %ls", s.c_str(), dst.c_str());
            if (showError)
                MessageBoxW(g_main, (L"添加失败：" + BaseName(s) + L"\n文件可能被占用或没有写入权限。").c_str(),
                            L"VideoWall", MB_ICONWARNING);
            continue;
        }
        ListAddUnique(g_order, BaseName(dst));
        ++added;
    }
    if (added) { ScanLibrary(); SaveCfg(); }
    return added;
}

bool PickWallpaperFile(HWND owner, std::wstring& out)
{
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_IFileOpenDialog, (void**)&dlg)))
        return false;
    COMDLG_FILTERSPEC specs[2] = {
        { L"视频与图片", L"*.mp4;*.mkv;*.mov;*.avi;*.wmv;*.webm;*.m4v;*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.webp" },
        { L"所有文件", L"*.*" },
    };
    dlg->SetFileTypes(2, specs);
    dlg->SetOptions(FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM);
    bool ok = false;
    if (SUCCEEDED(dlg->Show(owner)))
    {
        IShellItem* it = nullptr;
        if (SUCCEEDED(dlg->GetResult(&it)) && it)
        {
            wchar_t* p = nullptr;
            if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p)
            {
                out = p;
                CoTaskMemFree(p);
                ok = true;
            }
            it->Release();
        }
    }
    dlg->Release();
    if (!ok) return false;

    if (_wcsnicmp(out.c_str(), g_wallDir.c_str(), g_wallDir.size()) == 0 && FileExists(out))
        return true;
    {
        std::wstring dst = UniqueTarget(BaseName(out));
        if (CopyFileW(out.c_str(), dst.c_str(), TRUE)) out = dst;
    }
    return true;
}

// 提示 / 托盘气泡
static void InvalidateToast()
{
    InvalidateRect(g_main, &g_rcToast, FALSE);
}

static void Toast(const std::wstring& text, bool ok = true)
{
    g_toastText = text;
    g_toastOk = ok;
    g_toastUntil = GetTickCount64() + 4000;
    g_toastWas = true;
    InvalidateToast();
}

static void Balloon(const std::wstring& title, const std::wstring& msg)
{
    if (!g_trayAdded) return;
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_main;
    nid.uID = ID_TRAY;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO;
    lstrcpynW(nid.szInfoTitle, title.c_str(), 63);
    lstrcpynW(nid.szInfo, msg.c_str(), 255);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

// 状态
static void StatusInfo(std::wstring& txt, COLORREF& col)
{
    if (g_stopped || (!g_cfg.last.empty() && g_wp.Count() == 0))
    {
        txt = L"壁纸已停止";
        col = TH().dim;
    }
    else if (g_cfg.last.empty())
    {
        txt = L"还没有启用壁纸";
        col = TH().dim;
    }
    else if (g_paused)
    {
        txt = L"已暂停";
        if (!g_pauseWhy.empty()) txt += L" · " + g_pauseWhy;
        col = kAmber;
    }
    else if (!g_wp.AnyRunning())
    {
        txt = L"壁纸未运行";
        col = TH().dim;
    }
    else if (!g_wp.Ready())
    {
        txt = L"正在上屏…";
        col = kAmber;
    }
    else
    {
        txt = L"正在桌面播放";
        col = kGreen;
    }
}

static void UpdateStatus()
{
    COLORREF c = TH().dim;
    StatusInfo(g_stateText, c);
    if (g_main)
    {
        InvalidateRect(g_main, &g_rcHeader, FALSE);
        InvalidateRect(g_main, &g_rcPane, FALSE);
    }
}

// 应用 / 轮换
// resetRetry=false：这是自动重试，不能把重试计数清零（否则会无限重挂）
static bool ApplyPath(const std::wstring& path, bool quiet = false, bool preview = false,
                      bool resetRetry = true)
{
    if (!FileExists(path))
    {
        if (!quiet) MessageBoxW(g_main, L"这个壁纸文件已经不在了。", L"VideoWall", MB_ICONWARNING);
        return false;
    }
    g_cfg.last = path;
    ListAddUnique(g_order, BaseName(path));
    SaveCfg();
    g_stopped = false;
    CfgSetDword(L"stopped", 0);
    bool ok = g_wp.Apply(path, g_cfg, preview);
    if (!ok && !quiet)
    {
        Toast(L"播放失败，可能是不支持的文件格式", false);
        Balloon(L"VideoWall", L"壁纸播放失败：" + BaseName(path));
    }
    g_applyTick = GetTickCount64();
    if (resetRetry)
    {
        g_retry = 0;
        g_readyWarned = false;
    }
    SetDesktopIconsVisible(!g_cfg.hideIcons);
    if (ok && !quiet)
    {
        Toast(L"已应用到桌面壁纸　" + BaseName(path), true);
        Balloon(L"VideoWall 动态壁纸", L"已应用到桌面壁纸\n" + BaseName(path));
    }
    UpdateStatus();
    InvalidateRect(g_main, &g_rcPane, FALSE);
    return ok;
}

static void StopWallpaper()
{
    bool was = g_wp.AnyRunning();
    g_wp.Stop();
    RestoreDesktopWallpaper();
    g_stopped = true;
    CfgSetDword(L"stopped", 1);
    g_paused = 0;
    g_pauseWhy.clear();
    UpdateStatus();
    InvalidateRect(g_main, &g_rcPane, FALSE);
    if (was) Toast(L"已停止壁纸，桌面恢复静态壁纸", true);
}

static void RotateNext()
{
    std::wstring next = NextWallpaper(g_cfg.last);
    if (next.empty() || _wcsicmp(next.c_str(), g_cfg.last.c_str()) == 0)
    {
        g_wp.PushLoop(true);
        g_applyTick = GetTickCount64();
        return;
    }
    ApplyPath(next, true);
}

// 列表
static int SelectedLibIndex(){
    int sel = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= (int)g_view.size()) return -1;
    return g_view[sel];
}

static LibItem* SelectedItem()
{
    int i = SelectedLibIndex();
    return (i >= 0) ? &g_lib[i] : nullptr;
}

static LibItem* PaneItem()
{
    LibItem* s = SelectedItem();
    if (s) return s;
    if (!g_cfg.last.empty()) return FindLib(g_cfg.last);
    return nullptr;
}

static bool KindMatch(const LibItem& it)
{
    int kind = g_kindIdx;
    if (kind == 1 && it.image) return false;
    if (kind == 2 && !it.image) return false;
    if (kind == 3 && !it.star) return false;
    return true;
}

// 多选
static bool MultiHas(const std::wstring& name)
{
    for (auto& s : g_multi)
        if (_wcsicmp(s.c_str(), name.c_str()) == 0) return true;
    return false;
}

static void MultiClear()
{
    g_multi.clear();
    g_multiAnchor.clear();
}

static void MultiToggle(const std::wstring& name)
{
    for (size_t i = 0; i < g_multi.size(); ++i)
        if (_wcsicmp(g_multi[i].c_str(), name.c_str()) == 0)
        {
            g_multi.erase(g_multi.begin() + i);
            return;
        }
    g_multi.push_back(name);
}

// Shift 连选：按当前列表（所见即所选）把一段圈进来
static void MultiRange(const std::wstring& a, const std::wstring& b)
{
    int ia = -1, ib = -1;
    for (size_t i = 0; i < g_view.size(); ++i)
    {
        const std::wstring& n = g_lib[g_view[i]].name;
        if (ia < 0 && _wcsicmp(n.c_str(), a.c_str()) == 0) ia = (int)i;
        if (ib < 0 && _wcsicmp(n.c_str(), b.c_str()) == 0) ib = (int)i;
    }
    if (ia < 0 || ib < 0) return;
    if (ia > ib) std::swap(ia, ib);
    for (int i = ia; i <= ib; ++i)
    {
        const std::wstring& n = g_lib[g_view[i]].name;
        if (!MultiHas(n)) g_multi.push_back(n);
    }
}

static void RequestPaneThumb(const std::wstring& path)
{
    QueueThumb(path, D(g_paneThumbW), D(g_paneThumbH));
}

// 网格墙一格一张，尺寸固定 320×180：太大解码慢，太小放大后糊
static int const kGridThumbW = 320, kGridThumbH = 180;
static void RequestGridThumb(const std::wstring& path)
{
    QueueThumb(path, D(kGridThumbW), D(kGridThumbH));
}

// 自定义顺序里第几位（不在列表里的排最后）
static int OrderIndexOf(const std::wstring& name)
{
    for (size_t i = 0; i < g_order.size(); ++i)
        if (_wcsicmp(g_order[i].c_str(), name.c_str()) == 0) return (int)i;
    return -1;
}

// 第一次用"自定义顺序"时，把库里还没进顺序表的按名称补进去
static void EnsureOrderFull()
{
    for (auto& it : g_lib)
        if (OrderIndexOf(it.name) < 0) g_order.push_back(it.name);
}

static void RebuildList()
{
    std::wstring q = LowerStr([](HWND e) {
        wchar_t b[256] = {};
        GetWindowTextW(e, b, 256);
        return std::wstring(b);
    }(g_search));

    // 重建会清空选中，先把"刚才选的是谁"记下来，重建完再选回去
    int sel0 = SelectedLibIndex();
    std::wstring keepSel = (sel0 >= 0) ? g_lib[sel0].name : L"";

    g_view.clear();
    for (size_t i = 0; i < g_lib.size(); ++i)
    {
        if (!KindMatch(g_lib[i])) continue;
        if (!q.empty() && LowerStr(g_lib[i].name).find(q) == std::wstring::npos) continue;
        g_view.push_back((int)i);
    }

    int sortMode = g_cfg.sortMode;
    if (sortMode == 1)
        std::sort(g_view.begin(), g_view.end(), [](int a, int b) { return g_lib[a].size > g_lib[b].size; });
    else if (sortMode == 2)
        std::sort(g_view.begin(), g_view.end(), [](int a, int b) {
            WIN32_FILE_ATTRIBUTE_DATA x = {}, y = {};
            GetFileAttributesExW(g_lib[a].path.c_str(), GetFileExInfoStandard, &x);
            GetFileAttributesExW(g_lib[b].path.c_str(), GetFileExInfoStandard, &y);
            return CompareFileTime(&x.ftLastWriteTime, &y.ftLastWriteTime) > 0;
        });
    else if (sortMode == 3)
        std::sort(g_view.begin(), g_view.end(), [](int a, int b) {
            int ia = OrderIndexOf(g_lib[a].name), ib = OrderIndexOf(g_lib[b].name);
            if (ia < 0 && ib < 0) return _wcsicmp(g_lib[a].name.c_str(), g_lib[b].name.c_str()) < 0;
            if (ia < 0) return false;
            if (ib < 0) return true;
            return ia < ib;
        });

    SendMessageW(g_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_list);
    if (g_imgList) ImageList_Remove(g_imgList, -1);

    for (size_t r = 0; r < g_view.size(); ++r)
    {
        LibItem& it = g_lib[g_view[r]];
        bool cur = !g_cfg.last.empty() && _wcsicmp(it.path.c_str(), g_cfg.last.c_str()) == 0;
        std::wstring label = (cur ? L"▶ " : L"") + std::wstring(it.star ? L"★ " : L"") + it.name;
        LVITEMW li = {};
        li.mask = LVIF_TEXT | LVIF_PARAM;
        li.iItem = (int)r;
        li.pszText = const_cast<wchar_t*>(label.c_str());
        li.lParam = (LPARAM)g_view[r];
        ListView_InsertItem(g_list, &li);
    }
    g_markPath = g_cfg.last;
    SendMessageW(g_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_list, nullptr, TRUE);

    ShowWindow(g_list, SW_HIDE);        // 只当数据模型用，画面全部自己画

    for (size_t r = 0; r < g_view.size() && r < 60; ++r)
        QueueThumb(g_lib[g_view[r]].path, D(g_thumbW), D(g_thumbH));

    if (!keepSel.empty())
    {
        for (int r = 0; r < (int)g_view.size(); ++r)
        {
            if (_wcsicmp(g_lib[g_view[r]].name.c_str(), keepSel.c_str()) == 0)
            {
                ListView_SetItemState(g_list, r, LVIS_SELECTED | LVIS_FOCUSED,
                                      LVIS_SELECTED | LVIS_FOCUSED);
                break;
            }
        }
    }

    // 什么都没选时默认落在正在播的那张（没有就第一张）：
    // 打开就是一张大图，而不是一句"库是空的"
    if (SelectedLibIndex() < 0 && !g_view.empty())
    {
        int row = 0;
        if (!g_cfg.last.empty())
            for (int r = 0; r < (int)g_view.size(); ++r)
                if (_wcsicmp(g_lib[g_view[r]].path.c_str(), g_cfg.last.c_str()) == 0) { row = r; break; }
        ListView_SetItemState(g_list, row, LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
    }

    LibItem* p = PaneItem();
    if (p) RequestPaneThumb(p->path);
    g_gridScrollY = 0;
    g_gridHot = -1;
    InvalidateRect(g_main, nullptr, FALSE);
}

// 胶片条尺寸（Ctrl+滚轮可调）
static void SyncGridDims()
{
    // 现在没有图墙了，这个档位调的是底部胶片条的缩略图大小
    static const int kW[5] = { 72, 84, 96, 110, 128 };
    int i = g_cfg.gridIdx;
    if (i < 0 || i > 4) i = 2;
    g_thumbW = kW[i];
    g_thumbH = (g_thumbW * 9 + 8) / 16;
}

// 换档位：重建图像列表 + 重新排队生成新尺寸缩略图 + 重排网格间距
static void ApplyGridSize(bool save)
{
    SyncGridDims();
    if (save) SaveCfg();
    if (g_grid) SendMessageW(g_grid, CB_SETCURSEL, g_cfg.gridIdx, 0);
    if (g_list)
    {
        SendMessageW(g_list, LVM_SETIMAGELIST, LVSIL_NORMAL, 0);
        if (g_imgList) { ImageList_Destroy(g_imgList); g_imgList = nullptr; }
        g_imgList = ImageList_Create(D(g_thumbW), D(g_thumbH), ILC_COLOR32, 8, 16);
        if (g_imgList) SendMessageW(g_list, LVM_SETIMAGELIST, LVSIL_NORMAL, (LPARAM)g_imgList);
        RebuildList();
    }
    Layout();
    InvalidateRect(g_main, nullptr, TRUE);
}

static void ZoomGrid(int delta)
{
    int ni = g_cfg.gridIdx + delta;
    if (ni < 0) ni = 0;
    if (ni > 4) ni = 4;
    if (ni == g_cfg.gridIdx) return;
    g_cfg.gridIdx = ni;
    ApplyGridSize(true);
    wchar_t b[64];
    swprintf(b, 64, L"缩略图大小：%ls", kGridName[g_cfg.gridIdx]);
    Toast(b, true);
}

// 重建列表后把某一条重新选中（上移/下移后接着调）
static void SelectByName(const std::wstring& name)
{
    ListView_SetItemState(g_list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);   // 先清掉旧选中
    for (int r = 0; r < (int)g_view.size(); ++r)
    {
        if (_wcsicmp(g_lib[g_view[r]].name.c_str(), name.c_str()) == 0)
        {
            ListView_SetItemState(g_list, r, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(g_list, r, FALSE);
            return;
        }
    }
}

// 应用壁纸后只改标签，不重建列表（避免缩略图闪一下）
static void RefreshCurrentMark()
{
    for (int r = 0; r < (int)g_view.size(); ++r)
    {
        LibItem& it = g_lib[g_view[r]];
        bool cur = !g_cfg.last.empty() && _wcsicmp(it.path.c_str(), g_cfg.last.c_str()) == 0;
        std::wstring label = (cur ? L"▶ " : L"") + std::wstring(it.star ? L"★ " : L"") + it.name;
        LVITEMW li = {};
        li.mask = LVIF_TEXT;
        li.iItem = r;
        li.pszText = const_cast<wchar_t*>(label.c_str());
        ListView_SetItem(g_list, &li);
    }
    InvalidateRect(g_list, nullptr, TRUE);
}

static void SyncMarkIfChanged()
{
    if (g_view.empty()) return;
    if (_wcsicmp(g_markPath.c_str(), g_cfg.last.c_str()) == 0) return;
    g_markPath = g_cfg.last;
    RefreshCurrentMark();
}

static void AcceptThumb(ThumbRes* r)
{
    if (!r) return;
    if (r->meta.w > 0) g_meta[LowerStr(r->path)] = r->meta;
    if (!r->bmp) { delete r; return; }

    bool isPane = (r->w == D(g_paneThumbW) && r->h == D(g_paneThumbH));
    bool isStrip = (r->w == D(g_thumbW) && r->h == D(g_thumbH));
    bool isGrid = (r->w == D(kGridThumbW) && r->h == D(kGridThumbH));

    if (isStrip)
    {
        std::wstring key = LowerStr(r->path);
        auto it = g_stripThumbs.find(key);
        if (it != g_stripThumbs.end())
        {
            if (it->second) DeleteObject(it->second);
            it->second = r->bmp;
        }
        else g_stripThumbs[key] = r->bmp;
        InvalidateRect(g_main, &g_rcBar, FALSE);
    }
    else if (isPane)
    {
        std::wstring key = LowerStr(r->path);
        auto it = g_bigThumbs.find(key);
        if (it != g_bigThumbs.end())
        {
            if (it->second) DeleteObject(it->second);
            it->second = r->bmp;
        }
        else g_bigThumbs[key] = r->bmp;
        InvalidateRect(g_main, &g_rcPane, FALSE);
    }
    else if (isGrid)
    {
        std::wstring key = LowerStr(r->path);
        auto it = g_gridThumbs.find(key);
        if (it != g_gridThumbs.end())
        {
            if (it->second) DeleteObject(it->second);
            it->second = r->bmp;
        }
        else
        {
            g_gridThumbs[key] = r->bmp;
            g_gridThumbOrder.push_back(key);
        }
        InvalidateRect(g_main, &g_rcGrid, FALSE);
        // 库里几百张的话，全留在内存里就是几百兆：只留最近看过的 90 张
        while (g_gridThumbOrder.size() > 90)
        {
            auto old = g_gridThumbs.find(g_gridThumbOrder.front());
            if (old != g_gridThumbs.end())
            {
                if (old->second) DeleteObject(old->second);
                g_gridThumbs.erase(old);
            }
            g_gridThumbOrder.erase(g_gridThumbOrder.begin());
        }
    }
    else
    {
        // 换档位后旧尺寸的图已经没用了
        DeleteObject(r->bmp);
    }
    delete r;
}

// 托盘
static void TrayAdd()
{
    if (g_trayAdded) return;
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_main;
    nid.uID = ID_TRAY;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = g_icon ? g_icon : LoadIconW(nullptr, IDI_APPLICATION);
    lstrcpyW(nid.szTip, L"VideoWall 动态壁纸 v" APP_VERSION);
    if (Shell_NotifyIconW(NIM_ADD, &nid)) g_trayAdded = true;
    nid.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &nid);
}

static void TrayRemove()
{
    if (!g_trayAdded) return;
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_main;
    nid.uID = ID_TRAY;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_trayAdded = false;
}

static void ShowMain()
{
    ShowWindow(g_main, SW_SHOWNORMAL);
    SetForegroundWindow(g_main);
    g_inTray = false;
}

// 全屏
static bool  g_fs = false;
static RECT  g_fsRect = {};
static DWORD g_fsStyle = 0, g_fsExStyle = 0;

static void ToggleFullscreen(HWND h)
{
    if (!g_fs)
    {
        GetWindowRect(h, &g_fsRect);
        g_fsStyle = (DWORD)GetWindowLongPtrW(h, GWL_STYLE);
        g_fsExStyle = (DWORD)GetWindowLongPtrW(h, GWL_EXSTYLE);

        HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = { sizeof(mi) };
        GetMonitorInfoW(mon, &mi);

        SetWindowLongPtrW(h, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN);
        SetWindowPos(h, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        g_fs = true;
    }
    else
    {
        SetWindowLongPtrW(h, GWL_STYLE, g_fsStyle);
        SetWindowLongPtrW(h, GWL_EXSTYLE, g_fsExStyle);
        SetWindowPos(h, nullptr, g_fsRect.left, g_fsRect.top,
                     g_fsRect.right - g_fsRect.left, g_fsRect.bottom - g_fsRect.top,
                     SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
        g_fs = false;
    }
    Layout();
    InvalidateRect(h, nullptr, TRUE);
}

// 预览窗口
static HWND            g_prevWnd = nullptr;
static HWND            g_prevHost = nullptr;
static WallpaperEngine g_prevEng;
static std::wstring    g_prevName;

static void PreviewPause(bool on);

static LRESULT CALLBACK PreviewProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        HBRUSH b = CreateSolidBrush(RGB(8, 9, 11));
        FillRect(dc, &rc, b);
        DeleteObject(b);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) PostMessageW(h, WM_CLOSE, 0, 0);
        return 0;
    case WM_CLOSE:
        g_prevEng.Stop();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_prevWnd = nullptr;
        g_prevHost = nullptr;
        PreviewPause(false);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// 预览期间把桌面壁纸暂停：少一份解码，8K 素材不再吃两倍内存
static void PreviewPause(bool on)
{
    if (on)
    {
        if (!g_paused)
        {
            g_paused = 1;
            g_pauseWhy = L"正在预览";
            g_wp.SetPaused(true);
            UpdateStatus();
        }
    }
    else if (g_pauseWhy == L"正在预览")
    {
        g_paused = 0;
        g_pauseWhy.clear();
        g_wp.SetPaused(false);
        g_applyTick = GetTickCount64();
        UpdateStatus();
    }
}

static void ClosePreview()
{
    if (!g_prevWnd) return;
    g_prevEng.Stop();                 // 先让引擎线程收工，再销毁窗口
    DestroyWindow(g_prevWnd);         // 子画布是界面线程建的，随父窗口一起销毁
    g_prevHost = nullptr;
    g_prevWnd = nullptr;
}

static void OpenPreview(const std::wstring& path)
{
    if (path.empty() || !FileExists(path)) return;
    ClosePreview();
    PreviewPause(true);

    static bool cls = false;
    if (!cls)
    {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = PreviewProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hIcon = g_icon;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"VideoWallPreview";
        RegisterClassExW(&wc);
        cls = true;
    }

    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ph = (int)((wa.bottom - wa.top) * 0.70);
    int pw = ph * 16 / 9;
    if (pw > (wa.right - wa.left) * 0.78)
    {
        pw = (int)((wa.right - wa.left) * 0.78);
        ph = pw * 9 / 16;
    }

    RECT wr = { 0, 0, pw, ph };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRect(&wr, style, FALSE);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    int wx = wa.left + ((wa.right - wa.left) - ww) / 2;
    int wy = wa.top + ((wa.bottom - wa.top) - wh) / 2;

    g_prevName = BaseName(path);
    std::wstring title = L"预览 · " + g_prevName;
    g_prevWnd = CreateWindowExW(0, L"VideoWallPreview", title.c_str(), style,
                                wx, wy, ww, wh, g_main, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_prevWnd) return;

    // 预览画布放在界面线程上建：引擎线程只往里渲染，退出时不会跨线程销毁卡死
    g_prevHost = CreateWindowExW(0, VW_HOST_CLASS, L"", WS_CHILD | WS_VISIBLE,
                                 0, 0, pw, ph, g_prevWnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_prevHost)
    {
        DestroyWindow(g_prevWnd);
        g_prevWnd = nullptr;
        return;
    }
    ShowWindow(g_prevWnd, SW_SHOWNORMAL);

    EngineCfg ec;
    ec.path = path;
    ec.fill = g_cfg.fill;
    ec.speed = g_cfg.speed;
    ec.fpsCap = g_cfg.fpsCap;
    memcpy(ec.look, g_cfg.look, sizeof(ec.look));
    ec.loop = true;
    ec.audio = !g_cfg.mute;
    ec.volume = g_cfg.volume;
    ec.previewHost = g_prevWnd;
    ec.host = g_prevHost;
    ec.mon = { 0, 0, pw, ph };
    g_prevEng.Apply(ec);
    SetForegroundWindow(g_prevWnd);
}

// 托盘里的"卸载"：找 Inno 写进去的卸载命令跑一下
static void RunUninstaller()
{
    std::wstring cmd;
    HKEY un = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",
                      0, KEY_READ, &un) == ERROR_SUCCESS)
    {
        for (DWORD i = 0; i < 256 && cmd.empty(); ++i)
        {
            wchar_t sub[256] = {};
            DWORD len = 256;
            if (RegEnumKeyExW(un, i, sub, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            HKEY k = nullptr;
            if (RegOpenKeyExW(un, sub, 0, KEY_READ, &k) != ERROR_SUCCESS) continue;
            wchar_t name[256] = {}, us[1024] = {};
            DWORD cb = sizeof(name), type = 0, cb2 = sizeof(us);
            if (RegQueryValueExW(k, L"DisplayName", nullptr, &type, (BYTE*)name, &cb) == ERROR_SUCCESS &&
                wcsstr(name, L"VideoWall") &&
                RegQueryValueExW(k, L"UninstallString", nullptr, &type, (BYTE*)us, &cb2) == ERROR_SUCCESS)
                cmd = us;
            RegCloseKey(k);
        }
        RegCloseKey(un);
    }
    if (cmd.empty())
    {
        MessageBoxW(g_main, L"没找到卸载程序，可能这一份是绿色版（直接删掉文件夹即可）。",
                    APP_NAME, MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(g_main, L"要卸载 VideoWall 吗？卸载后会退出程序并恢复原来的静态壁纸。",
                    APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    g_quitting = true;
    ClosePreview();
    g_wp.Stop();
    RestoreDesktopWallpaper();
    TrayRemove();
    ShellExecuteW(nullptr, L"open", cmd.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    DestroyWindow(g_main);
}

static void TrayMenu(POINT anchor, bool useAnchor)
{
    // 防重入：TrackPopupMenu 自己带消息循环，期间若有第二批托盘事件进来，
    // 会再弹一层菜单把当前这层挤掉。用一个标志位直接挡掉。
    static bool s_inTrayMenu = false;
    if (s_inTrayMenu) return;
    s_inTrayMenu = true;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"打开主界面");
    AppendMenuW(m, MF_STRING, 2, g_paused ? L"恢复壁纸" : L"暂停壁纸");
    AppendMenuW(m, MF_STRING, 3, L"停止壁纸");
    AppendMenuW(m, MF_STRING, 4, L"隐藏桌面图标");
    CheckMenuItem(m, 4, g_cfg.hideIcons ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 5, L"设置…");
    AppendMenuW(m, MF_STRING, 7, std::wstring(L"关于 VideoWall v").append(APP_VERSION).c_str());
    AppendMenuW(m, MF_STRING, 8, L"卸载 VideoWall…");
    AppendMenuW(m, MF_STRING, 6, L"退出");
    POINT pt;
    if (useAnchor) pt = anchor;
    else GetCursorPos(&pt);
    LogLine("tray menu popup at %ld,%ld", pt.x, pt.y);
    // 托盘菜单必须挂在一个"可见、置顶、且能成为前台"的窗口上，否则 Win10/11 会立刻把菜单收走。
    // 注意：千万不能加 WS_EX_TOOLWINDOW —— 这类窗口永远无法成为前台窗口，SetForegroundWindow 必然失败，
    // 表现就是菜单"一闪而过"。主窗口在托盘态是隐藏的，同理不能当地锚点。
    // 锚点放在屏幕中央而不是光标处：光标在任务栏/屏幕边缘时，锚点会被任务栏压住，前台随即丢失，菜单又闪掉。
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    HWND anchorWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED,
                                     L"STATIC", L"", WS_POPUP, sw / 2, sh / 2, 8, 8,
                                     nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (anchorWnd)
    {
        SetLayeredWindowAttributes(anchorWnd, 0, 1, LWA_ALPHA);   // 1/255 透明度，肉眼不可见
        ShowWindow(anchorWnd, SW_SHOW);
        SetForegroundWindow(anchorWnd);
        BringWindowToTop(anchorWnd);
        if (GetForegroundWindow() != anchorWnd)
        {
            // 前台锁兜底：别的程序正前台时，系统可能直接拒绝 SetForegroundWindow，
            // 菜单就会瞬间被收走。SwitchToThisWindow 不受这条限制（虽未文档化，但长期可用）。
            typedef void (WINAPI *PFN_SWITCH)(HWND, BOOL);
            static PFN_SWITCH pSwitch = (PFN_SWITCH)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SwitchToThisWindow");
            if (pSwitch) pSwitch(anchorWnd, TRUE);
        }
        LogLine("tray anchor %p fg=%d", (void*)anchorWnd, (int)(GetForegroundWindow() == anchorWnd));
    }
    DWORD t0 = GetTickCount();
    int cmd = TrackPopupMenu(m, TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
                             pt.x, pt.y, 0, anchorWnd ? anchorWnd : g_main, nullptr);
    LogLine("tray cmd=%d dt=%lums", cmd, (unsigned long)(GetTickCount() - t0));
    if (anchorWnd) { PostMessageW(anchorWnd, WM_NULL, 0, 0); DestroyWindow(anchorWnd); }
    DestroyMenu(m);
    s_inTrayMenu = false;
    switch (cmd)
    {
    case 1: ShowMain(); break;
    case 2:
        g_paused = !g_paused;
        if (g_paused) g_pauseWhy = L"手动暂停";
        else g_pauseWhy.clear();
        g_wp.SetPaused(g_paused != 0);
        UpdateStatus();
        break;
    case 3: StopWallpaper(); break;
    case 4:
        g_cfg.hideIcons = !g_cfg.hideIcons;
        SaveCfg();
        SetDesktopIconsVisible(!g_cfg.hideIcons);
        break;
    case 5: OpenSettings(g_main); break;
    case 8:
        RunUninstaller();
        break;
    case 7:
        MessageBoxW(g_main,
                    (std::wstring(L"VideoWall 动态壁纸  v") + APP_VERSION +
                     L"\n\n视频 / 图片桌面动态壁纸，系统 Media Foundation 解码，D3D11 + DirectComposition 渲染。\n"
                     L"多屏、自动轮换、画面微调、全屏/锁屏/电池自动暂停。\n\n"
                     L"快捷键：Ctrl+Alt+W　打开主界面").c_str(),
                    APP_NAME, MB_ICONINFORMATION);
        break;
    case 6:
        g_quitting = true;
        PostMessageW(g_main, WM_CLOSE, 0, 0);
        break;
    }
}

// 绘制工具
static void RoundRectC(HDC dc, RECT rc, int rad, COLORREF fill, COLORREF border)
{
    AAFillRound(dc, rc, rad, fill);
    if (border) AAStrokeRound(dc, rc, rad, border);
}

static int TextW(HDC dc, HFONT f, const wchar_t* s)
{
    SelectObject(dc, f);
    SIZE sz = {};
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    return sz.cx;
}

static void DotC(HDC dc, int cx, int cy, int r, COLORREF c)
{
    AAFillCircle(dc, cx, cy, r, c);
}

static void DrawBmp(HDC dc, HBITMAP bmp, RECT r)
{
    if (!bmp) return;
    HDC mdc = CreateCompatibleDC(dc);
    HGDIOBJ old = SelectObject(mdc, bmp);
    BITMAP bi = {};
    GetObject(bmp, sizeof(bi), &bi);
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top,
               mdc, 0, 0, bi.bmWidth, bi.bmHeight, SRCCOPY);
    SelectObject(mdc, old);
    DeleteDC(mdc);
}

// 圆角贴图：先把图拉进一张 32 位画布，四角按圆算 alpha（4×4 超采样），再用
// AlphaBlend 贴上去。原来图省事用 GDI 的圆角裁剪区直接 StretchBlt，GDI 在
// 裁剪边界的圆弧上会漏一圈黑边（1~2px），浅色主题下像角落有黑点。
static void DrawBmpRound(HDC dc, HBITMAP bmp, RECT r, int rad)
{
    if (!bmp) return;
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    BITMAP b0 = {};
    if (!GetObject(bmp, sizeof(b0), &b0) || b0.bmWidth <= 0 || b0.bmHeight <= 0) return;
    if (rad <= 0) { DrawBmp(dc, bmp, r); return; }

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP tmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!tmp || !bits) { DrawBmp(dc, bmp, r); return; }

    HDC m = CreateCompatibleDC(dc);
    HGDIOBJ om = SelectObject(m, tmp);
    HDC s = CreateCompatibleDC(dc);
    HGDIOBJ os = SelectObject(s, bmp);
    SetStretchBltMode(m, HALFTONE);
    SetBrushOrgEx(m, 0, 0, nullptr);
    StretchBlt(m, 0, 0, w, h, s, 0, 0, b0.bmWidth, b0.bmHeight, SRCCOPY);
    SelectObject(s, os);
    DeleteDC(s);

    BYTE* p = (BYTE*)bits;
    const int stride = w * 4;
    // 内部一律不透明，只有四个角需要算
    for (int i = 0; i < w * h; ++i) p[i * 4 + 3] = 255;

    const int R = rad, RR16 = R * R * 16;
    for (int cy = 0; cy < 2; ++cy)
        for (int cx = 0; cx < 2; ++cx)
        {
            int ox = cx ? (w - R) : R;      // 该角圆心
            int oy = cy ? (h - R) : R;
            for (int yy = 0; yy < R; ++yy)
                for (int xx = 0; xx < R; ++xx)
                {
                    int x = cx ? (w - 1 - xx) : xx;
                    int y = cy ? (h - 1 - yy) : yy;
                    int cov = 0;
                    for (int sy = 0; sy < 4; ++sy)
                        for (int sx = 0; sx < 4; ++sx)
                        {
                            int X = 4 * x + 2 * sx + 1 - 4 * ox;
                            int Y = 4 * y + 2 * sy + 1 - 4 * oy;
                            if (X * X + Y * Y <= RR16) ++cov;
                        }
                    if (cov >= 16) continue;
                    int a = cov * 255 / 16;
                    BYTE* q = p + (size_t)y * stride + (size_t)x * 4;
                    q[0] = (BYTE)(q[0] * a / 255);   // AC_SRC_ALPHA 要预乘
                    q[1] = (BYTE)(q[1] * a / 255);
                    q[2] = (BYTE)(q[2] * a / 255);
                    q[3] = (BYTE)a;
                }
        }

    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    AlphaBlend(dc, r.left, r.top, w, h, m, 0, 0, w, h, bf);
    SelectObject(m, om);
    DeleteDC(m);
    DeleteObject(tmp);
}

// 半透明合成
// GDI 的 FillRect 一律不透明，压在模糊壁纸上就是一块死板的灰。这里用 1×1 DIB
// 走 AlphaBlend 拉伸，才能把"玻璃"真正叠在下面的画面之上。
static std::map<int, HBITMAP> g_solidCache;
static HBITMAP SolidBmp(COLORREF c)
{
    auto it = g_solidCache.find((int)c);
    if (it != g_solidCache.end()) return it->second;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = 1;
    bi.bmiHeader.biHeight = -1;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP hb = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (hb && bits)
    {
        BYTE* p = (BYTE*)bits;
        p[0] = GetBValue(c); p[1] = GetGValue(c); p[2] = GetRValue(c); p[3] = 255;
    }
    g_solidCache[(int)c] = hb;
    return hb;
}

static void FillA(HDC dc, RECT r, COLORREF c, int alpha)
{
    if (r.right <= r.left || r.bottom <= r.top) return;
    if (alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    HBITMAP hb = SolidBmp(c);
    if (!hb) return;
    HDC m = CreateCompatibleDC(dc);
    HGDIOBJ o = SelectObject(m, hb);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, 0 };
    AlphaBlend(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, m, 0, 0, 1, 1, bf);
    SelectObject(m, o);
    DeleteDC(m);
}

static void RoundA(HDC dc, RECT r, int rad, COLORREF c, int alpha)
{
    if (r.right <= r.left || r.bottom <= r.top) return;
    // 不透明填充走抗锯齿；半透明层继续用裁剪 + 整块扑色（成本低，且不会和窗口合成打架）
    if (alpha >= 250) { AAFillRound(dc, r, rad, c, alpha); return; }
    int sv = SaveDC(dc);
    HRGN rgn = CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, rad * 2, rad * 2);
    SelectClipRgn(dc, rgn);
    FillA(dc, r, c, alpha);
    RestoreDC(dc, sv);
    DeleteObject(rgn);
}

// 圆角渐变（主按钮 / 徽标），横向从 accent 过渡到 accent2
static void GradRound(HDC dc, RECT r, int rad, COLORREF c1, COLORREF c2)
{
    AAFillRoundGradH(dc, r, rad, c1, c2);
}

static void FrameRound(HDC dc, RECT r, int rad, COLORREF c)
{
    AAStrokeRound(dc, r, rad, c);
}

// 带透明度的贴图：换片交叉淡入用
static void DrawBmpA(HDC dc, HBITMAP bmp, RECT r, int alpha)
{
    if (!bmp || alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    BITMAP bi = {};
    if (!GetObject(bmp, sizeof(bi), &bi)) return;
    HDC m = CreateCompatibleDC(dc);
    HGDIOBJ o = SelectObject(m, bmp);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, 0 };
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    AlphaBlend(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, m, 0, 0, bi.bmWidth, bi.bmHeight, bf);
    SelectObject(m, o);
    DeleteDC(m);
}

static std::wstring MmSs(double sec)
{
    if (sec < 0) sec = 0;
    int t = (int)sec;
    wchar_t b[32];
    swprintf(b, 32, L"%d:%02d", t / 60, t % 60);
    return b;
}

// 背景
// 选中的壁纸铺满整窗：先缩到 64×36 再放大回来，等于做了一次廉价高斯模糊，
// 得到一团有颜色的光；再压一层上深下浅的渐变，文字就永远压得住。
// g_bgBlur 是"再糊一层"的同一张图，专门给底部玻璃条当磨砂底，条内外才有层次。
static HBITMAP g_bgBlur = nullptr;

static void PaintBackdrop(HDC dc, const RECT& rc)
{
    HBRUSH bg = CreateSolidBrush(TH().bg);
    FillRect(dc, &rc, bg);
    DeleteObject(bg);

    HBITMAP src = nullptr;
    LibItem* it = PaneItem();
    if (it)
    {
        auto f = g_bigThumbs.find(LowerStr(it->path));
        if (f != g_bigThumbs.end()) src = f->second;
    }
    if (src)
    {
        BITMAP bi = {};
        if (GetObject(src, sizeof(bi), &bi) && bi.bmWidth > 0)
        {
            const int sw = 96, sh = 54;
            BITMAPINFO ti = {};
            ti.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            ti.bmiHeader.biWidth = sw;
            ti.bmiHeader.biHeight = -sh;
            ti.bmiHeader.biPlanes = 1;
            ti.bmiHeader.biBitCount = 32;
            ti.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            HBITMAP tb = CreateDIBSection(nullptr, &ti, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (tb && bits)
            {
                HDC tiny = CreateCompatibleDC(dc);
                HGDIOBJ ot = SelectObject(tiny, tb);
                HDC sdc = CreateCompatibleDC(dc);
                HGDIOBJ os = SelectObject(sdc, src);
                SetStretchBltMode(tiny, HALFTONE);
                SetBrushOrgEx(tiny, 0, 0, nullptr);
                StretchBlt(tiny, 0, 0, sw, sh, sdc, 0, 0, bi.bmWidth, bi.bmHeight, SRCCOPY);
                SelectObject(sdc, os);
                DeleteDC(sdc);
                SelectObject(tiny, ot);
                DeleteDC(tiny);

                // 小图上做两遍盒式模糊再放大：不然 64×36 的色块放大后是一格格的方块
                BYTE* p = (BYTE*)bits;
                std::vector<BYTE> tmp((size_t)sw * sh * 4);
                for (int pass = 0; pass < 2; ++pass)
                {
                    for (int y = 0; y < sh; ++y)
                        for (int x = 0; x < sw; ++x)
                            for (int c = 0; c < 3; ++c)
                            {
                                int sum = 0, n = 0;
                                for (int k = -2; k <= 2; ++k)
                                {
                                    int xx = x + k;
                                    if (xx < 0) xx = 0;
                                    if (xx >= sw) xx = sw - 1;
                                    sum += p[((size_t)y * sw + xx) * 4 + c];
                                    ++n;
                                }
                                tmp[((size_t)y * sw + x) * 4 + c] = (BYTE)(sum / n);
                            }
                    for (size_t i = 0; i < (size_t)sw * sh; ++i)
                        for (int c = 0; c < 3; ++c) p[i * 4 + c] = tmp[i * 4 + c];

                    for (int y = 0; y < sh; ++y)
                        for (int x = 0; x < sw; ++x)
                            for (int c = 0; c < 3; ++c)
                            {
                                int sum = 0, n = 0;
                                for (int k = -2; k <= 2; ++k)
                                {
                                    int yy = y + k;
                                    if (yy < 0) yy = 0;
                                    if (yy >= sh) yy = sh - 1;
                                    sum += p[((size_t)yy * sw + x) * 4 + c];
                                    ++n;
                                }
                                tmp[((size_t)y * sw + x) * 4 + c] = (BYTE)(sum / n);
                            }
                    for (size_t i = 0; i < (size_t)sw * sh; ++i)
                        for (int c = 0; c < 3; ++c) p[i * 4 + c] = tmp[i * 4 + c];
                }

                // 分两级放大，边缘才够柔
                const int mw = 320, mh = 180;
                HDC mid = CreateCompatibleDC(dc);
                HBITMAP mb = CreateCompatibleBitmap(dc, mw, mh);
                HGDIOBJ om = SelectObject(mid, mb);
                HDC tdc = CreateCompatibleDC(dc);
                HGDIOBJ ot2 = SelectObject(tdc, tb);
                SetStretchBltMode(mid, HALFTONE);
                SetBrushOrgEx(mid, 0, 0, nullptr);
                StretchBlt(mid, 0, 0, mw, mh, tdc, 0, 0, sw, sh, SRCCOPY);
                SelectObject(tdc, ot2);
                DeleteDC(tdc);
                SetStretchBltMode(dc, HALFTONE);
                SetBrushOrgEx(dc, 0, 0, nullptr);
                StretchBlt(dc, -D(24), -D(24), rc.right + D(48), rc.bottom + D(48),
                           mid, 0, 0, mw, mh, SRCCOPY);
                SelectObject(mid, om);
                DeleteDC(mid);
                DeleteObject(mb);

                // 再造一张更糊的（同样的盒式模糊，半径放大到 5，再做两遍），
                // 底部玻璃条拿它当底——比背景更软，才像真磨砂而不是一块半透明色板
                for (int pass = 0; pass < 2; ++pass)
                {
                    for (int y = 0; y < sh; ++y)
                        for (int x = 0; x < sw; ++x)
                            for (int c = 0; c < 3; ++c)
                            {
                                int sum = 0, n = 0;
                                for (int k = -7; k <= 7; ++k)
                                {
                                    int xx = x + k;
                                    if (xx < 0) xx = 0;
                                    if (xx >= sw) xx = sw - 1;
                                    sum += p[((size_t)y * sw + xx) * 4 + c];
                                    ++n;
                                }
                                tmp[((size_t)y * sw + x) * 4 + c] = (BYTE)(sum / n);
                            }
                    for (size_t i = 0; i < (size_t)sw * sh; ++i)
                        for (int c = 0; c < 3; ++c) p[i * 4 + c] = tmp[i * 4 + c];
                    for (int y = 0; y < sh; ++y)
                        for (int x = 0; x < sw; ++x)
                            for (int c = 0; c < 3; ++c)
                            {
                                int sum = 0, n = 0;
                                for (int k = -7; k <= 7; ++k)
                                {
                                    int yy = y + k;
                                    if (yy < 0) yy = 0;
                                    if (yy >= sh) yy = sh - 1;
                                    sum += p[((size_t)yy * sw + x) * 4 + c];
                                    ++n;
                                }
                                tmp[((size_t)y * sw + x) * 4 + c] = (BYTE)(sum / n);
                            }
                    for (size_t i = 0; i < (size_t)sw * sh; ++i)
                        for (int c = 0; c < 3; ++c) p[i * 4 + c] = tmp[i * 4 + c];
                }
                {
                    if (g_bgBlur) DeleteObject(g_bgBlur);
                    BITMAPINFO bi2 = {};
                    bi2.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                    bi2.bmiHeader.biWidth = mw;
                    bi2.bmiHeader.biHeight = -mh;
                    bi2.bmiHeader.biPlanes = 1;
                    bi2.bmiHeader.biBitCount = 32;
                    bi2.bmiHeader.biCompression = BI_RGB;
                    void* bits2 = nullptr;
                    g_bgBlur = CreateDIBSection(nullptr, &bi2, DIB_RGB_COLORS, &bits2, nullptr, 0);
                    if (g_bgBlur && bits2)
                    {
                        HDC m2 = CreateCompatibleDC(dc);
                        HGDIOBJ o2 = SelectObject(m2, g_bgBlur);
                        HDC t2 = CreateCompatibleDC(dc);
                        HGDIOBJ ot3 = SelectObject(t2, tb);
                        SetStretchBltMode(m2, HALFTONE);
                        SetBrushOrgEx(m2, 0, 0, nullptr);
                        StretchBlt(m2, 0, 0, mw, mh, t2, 0, 0, sw, sh, SRCCOPY);
                        SelectObject(t2, ot3);
                        DeleteDC(t2);
                        SelectObject(m2, o2);
                        DeleteDC(m2);
                    }
                }
                DeleteObject(tb);
            }
        }
    }

    // 渐变压暗：顶部压住标题，中段留给画面，底部托住控制条。
    // 以前是拿一张 1×64 的 DIB 拉伸做 AlphaBlend，GDI 对这种一像素宽的源做拉伸时
    // 会读到源外内存，整窗画出一片彩色噪点（深色主题下被底色盖住没发现，浅色下就露了）。
    // 现在改成一条条横带用 1×1 实色叠，跟全程序其它"玻璃"走同一条可靠路径。
    {
        const int N = 40;
        int H = rc.bottom - rc.top;
        COLORREF scrim = LGT() ? RGB(246, 247, 250) : RGB(10, 11, 14);
        for (int i = 0; i < N; ++i)
        {
            int y0 = rc.top + H * i / N;
            int y1 = rc.top + H * (i + 1) / N;
            if (y1 <= y0) continue;
            double t = (i + 0.5) / (double)N;
            int a;
            if (LGT())
            {
                // 浅色：顶部压得住黑字，中段留给壁纸的颜色，底部托住白条
                if (t < 0.18)      a = 240 - (int)((t / 0.18) * 25);
                else if (t < 0.70) a = 215 - (int)(((t - 0.18) / 0.52) * 15);
                else               a = 200 + (int)(((t - 0.70) / 0.30) * 25);
            }
            else
            {
                if (t < 0.18)      a = 224 - (int)((t / 0.18) * 84);
                else if (t < 0.70) a = 140 - (int)(((t - 0.18) / 0.52) * 85);
                else               a = 55 + (int)(((t - 0.70) / 0.30) * 85);
            }
            RECT br = { rc.left, y0, rc.right, y1 };
            if (!EnvOff(L"VW_NOGRAD")) FillA(dc, br, scrim, a);
        }
    }
}

// 顶栏
static void PaintTopBar(HDC dc)
{
    int m = D(22);
    // 徽标：圆角方块 + 渐变 + 白色 V
    int s = D(34);
    RECT lr = { m, D(17), m + s, D(17) + s };
    GradRound(dc, lr, D(10), TH().accent, TH().accent2);
    DrawTextEx2(dc, g_fLogo, RGB(255, 255, 255), lr.left, lr.top, s, s, L"V",
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    int tx = lr.right + D(12);
    DrawTextEx2(dc, g_fTitle, TH().ink, tx, D(14), D(300), D(26), L"VideoWall", DT_LEFT | DT_SINGLELINE);

    std::wstring ver = std::wstring(L"v") + APP_VERSION;
    int titleW = TextW(dc, g_fTitle, L"VideoWall");
    DrawTextEx2(dc, g_fChip, MixC(TH().dim, TH().bg, 25), tx + titleW + D(8), D(21),
                D(90), D(14), ver.c_str(), DT_LEFT | DT_SINGLELINE);

    // 状态 + 库统计，一行小字
    std::wstring st;
    COLORREF col;
    StatusInfo(st, col);
    DotC(dc, tx + D(4), D(47), D(3), col);
    DrawTextEx2(dc, g_fChip, MixC(TH().dim, TH().ink, 30), tx + D(12), D(38), D(260), D(16),
                st.c_str(), DT_LEFT | DT_SINGLELINE);
}

// 主视觉
// 很多壁纸是别人转存来的，文件名是一串哈希（680d7f78e0666a85c125452e.mp4）。
// 这种名字摆在最显眼的位置除了占地方没有任何信息量，统一显示成"未命名视频"。
static std::wstring DispTitle(const LibItem* it)
{
    const std::wstring& n = it->name;
    size_t dot = n.rfind(L'.');
    std::wstring stem = (dot == std::wstring::npos) ? n : n.substr(0, dot);
    if (stem.size() >= 12)
    {
        bool hex = true;
        for (wchar_t c : stem)
            if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F')))
            { hex = false; break; }
        if (hex) return it->image ? L"未命名图片" : L"未命名视频";
    }
    // 去掉 "xxx.3840x2160.mp4" 里的分辨率段，文件名更短更好认
    size_t dot2 = stem.rfind(L'.');
    if (dot2 != std::wstring::npos && dot2 > 0)
    {
        std::wstring tail = stem.substr(dot2 + 1);
        int xs = 0, dg = 0;
        bool ok = tail.size() >= 3;
        for (wchar_t c : tail)
        {
            if (c == L'x' || c == L'X') xs++;
            else if (c >= L'0' && c <= L'9') dg++;
            else { ok = false; break; }
        }
        if (ok && xs == 1 && dg + 1 == (int)tail.size()) stem = stem.substr(0, dot2);
    }
    if (stem.empty()) return n;
    return stem;
}

static void PaintHero(HDC dc, const RECT& rc)
{
    RECT hRc = g_rcHero;
    LibItem* it = PaneItem();
    int rad = D(15);

    if (!it)
    {
        RECT a = { D(80), g_rcHeader.bottom + D(40), rc.right - D(80), g_rcBar.top - D(30) };
        DrawTextEx2(dc, g_fHero, MixC(TH().ink, TH().bg, 30), a.left, a.top + (a.bottom - a.top) / 2 - D(40),
                    a.right - a.left, D(38), L"壁纸库还是空的", DT_CENTER | DT_SINGLELINE);
        DrawTextEx2(dc, g_fSmall, TH().dim, a.left, a.top + (a.bottom - a.top) / 2 + D(4),
                    a.right - a.left, D(24),
                    L"把视频或图片直接拖进窗口，或者点右上角的 ＋ 添加", DT_CENTER | DT_SINGLELINE);
        return;
    }

    HBITMAP bmp = nullptr;
    auto f = g_bigThumbs.find(LowerStr(it->path));
    if (f != g_bigThumbs.end()) bmp = f->second;

    if (bmp) DrawBmpRound(dc, bmp, hRc, rad);
    else
    {
        RoundA(dc, hRc, rad, SurfC(), SurfA(7));
        DrawTextEx2(dc, g_fSmall, TH().dim, hRc.left, hRc.top, hRc.right - hRc.left,
                    hRc.bottom - hRc.top, L"正在解码首帧…",
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RequestPaneThumb(it->path);
    }

    // 换片：老图压在新图上慢慢化开，切换才不硬跳
    if (!g_heroFadeFrom.empty() && g_heroFadeT0)
    {
        ULONGLONG el = GetTickCount64() - g_heroFadeT0;
        if (el < 260)
        {
            auto of = g_bigThumbs.find(LowerStr(g_heroFadeFrom));
            if (of != g_bigThumbs.end())
                DrawBmpA(dc, of->second, hRc, 255 - (int)(el * 255 / 260));
        }
    }
    // 画面自己已经有抗锯齿的圆角，再描一圈 GDI 圆角线会在弧上留下 1px 亮点，
    // 所以只在还没有图（占位卡）的时候描边。
    if (!bmp) FrameRound(dc, hRc, rad, MixC(TH().bg, TH().ink, LGT() ? 12 : 18));

    WallpaperEngine* e = nullptr;
    bool isCur = !g_cfg.last.empty() && _wcsicmp(it->path.c_str(), g_cfg.last.c_str()) == 0;
    if (isCur) e = g_wp.First();

    // 正在播放：贴在大图底边上的一条细进度
    if (isCur && e && e->DurMs() > 0 && e->Pos() > 0)
    {
        double dur = e->DurMs() / 1000.0, pos = e->Pos();
        if (dur > 0)
        {
            double pr = pos / dur;
            if (pr < 0) pr = 0;
            if (pr > 1) pr = 1;
            int l = hRc.left + D(16), r2 = hRc.right - D(16);
            int yy = hRc.bottom - D(12);
            RECT tr = { l, yy, r2, yy + D(3) };
            RoundA(dc, tr, D(2), SurfC(), SurfA(55));
            int w2 = (int)((r2 - l) * pr);
            if (w2 > 2)
            {
                RECT fr = { l, yy, l + w2, yy + D(3) };
                RoundA(dc, fr, D(2), TH().accent, 255);
            }
        }
    }

    // 标题 / 参数 / 状态
    int y = hRc.bottom + D(18);
    std::wstring titleText = DispTitle(it);
    DrawTextEx2(dc, g_fHero, TH().ink, hRc.left, y, hRc.right - hRc.left, D(32),
                titleText.c_str(), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    y += D(34);

    MediaMeta mm;
    bool hasMeta = false;
    auto mi = g_meta.find(LowerStr(it->path));
    if (mi != g_meta.end() && mi->second.w > 0) { mm = mi->second; hasMeta = true; }
    if (!hasMeta && isCur && e && e->SrcW())
    {
        mm.w = (int)e->SrcW(); mm.h = (int)e->SrcH();
        mm.fps = (int)(e->SrcFps() + 0.5); mm.dur = e->DurMs();
        hasMeta = mm.w > 0;
    }
    std::wstring meta = it->image ? L"图片" : L"视频";
    if (hasMeta && mm.w > 0)
    {
        wchar_t b[96];
        swprintf(b, 96, L"　·　%d×%d", mm.w, mm.h);
        meta += b;
        if (!it->image && mm.fps > 0)
        {
            swprintf(b, 96, L"　·　%d fps", mm.fps);
            meta += b;
        }
        if (mm.dur > 0) meta += L"　·　" + MmSs(mm.dur / 1000.0);
    }
    meta += L"　·　" + SizeText(it->size);
    DrawTextEx2(dc, g_fSmall, MixC(TH().dim, TH().ink, 25), hRc.left, y, hRc.right - hRc.left, D(18),
                meta.c_str(), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    y += D(24);

    std::wstring st;
    COLORREF col;
    StatusInfo(st, col);
    if (!isCur)
    {
        st = g_stopped ? L"未播放（壁纸已停止）" : L"未在桌面播放";
        col = MixC(TH().dim, TH().bg, 30);
    }
    DotC(dc, hRc.left + D(4), y + D(8), D(4), col);
    DrawTextEx2(dc, g_fSmall, MixC(TH().ink, col, 40), hRc.left + D(15), y, D(420), D(18),
                st.c_str(), DT_LEFT | DT_SINGLELINE);
    if (isCur && e && e->DurMs() > 0)
    {
        std::wstring tt = MmSs(e->Pos()) + L" / " + MmSs(e->DurMs() / 1000.0);
        DrawTextEx2(dc, g_fChip, MixC(TH().dim, TH().bg, 30), hRc.right - D(140), y + D(2), D(140), D(16),
                    tt.c_str(), DT_RIGHT | DT_SINGLELINE);
    }
}

// 胶片条
static int StripSelRow()
{
    int i = SelectedLibIndex();
    if (i < 0) return -1;
    for (size_t r = 0; r < g_view.size(); ++r)
        if (g_view[r] == i) return (int)r;
    return -1;
}

static void EnsureStripVisible()
{
    int row = StripSelRow();
    int w = g_rcStrip.right - g_rcStrip.left;
    if (row < 0 || w <= D(40)) return;
    int adv = D(g_thumbW) + D(10), tw = D(g_thumbW);
    int x = g_stripX + row * adv;
    if (x < 0) g_stripX = -row * adv;
    else if (x + tw > w) g_stripX = w - tw - row * adv;
    int total = (int)g_view.size() * adv - D(10);
    if (total <= w) g_stripX = 0;
    else
    {
        if (g_stripX > 0) g_stripX = 0;
        if (g_stripX < w - total) g_stripX = w - total;
    }
}

static void PaintStrip(HDC dc)
{
    if (g_view.empty())
    {
        DrawTextEx2(dc, g_fChip, TH().dim, g_rcStrip.left, g_rcStrip.top,
                    g_rcStrip.right - g_rcStrip.left, g_rcStrip.bottom - g_rcStrip.top,
                    L"还没有壁纸", DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        return;
    }

    int sv = SaveDC(dc);
    IntersectClipRect(dc, g_rcStrip.left - D(2), g_rcStrip.top - D(14),
                      g_rcStrip.right + D(2), g_rcStrip.bottom + D(14));
    int tw = D(g_thumbW), th = D(g_thumbH), adv = tw + D(10);
    // 同心圆：外条圆角 26 - 内边距 18 ≈ 8，缩略图跟着这个数走，视觉上才是一家人
    int rad = D(8);
    int selRow = StripSelRow();

    auto one = [&](int i, bool hovered) {
        int x = g_rcStrip.left + g_stripX + i * adv;
        if (x + tw < g_rcStrip.left - D(12)) return;
        if (x > g_rcStrip.right + D(12)) return;

        LibItem& item = g_lib[g_view[i]];
        RECT r = { x, g_rcStrip.top, x + tw, g_rcStrip.top + th };
        if (hovered) InflateRect(&r, D(2), D(2));   // 悬停微放大，像被指尖掂起来
        bool sel = (i == selRow);
        bool cur = !g_cfg.last.empty() && _wcsicmp(item.path.c_str(), g_cfg.last.c_str()) == 0;

        if (hovered)
        {
            RECT sh = r;
            OffsetRect(&sh, 0, D(4));
            RoundA(dc, sh, rad, RGB(0, 0, 0), LGT() ? 26 : 74);   // 落影，浮起来才有立体感
        }

        HBITMAP bmp = nullptr;
        auto f = g_stripThumbs.find(LowerStr(item.path));
        if (f != g_stripThumbs.end()) bmp = f->second;
        if (bmp) DrawBmpRound(dc, bmp, r, rad);
        else
        {
            RoundA(dc, r, rad, SurfC(), SurfA(9));
            QueueThumb(item.path, tw, th);
        }

        if (hovered && !sel) RoundA(dc, r, rad, SurfC(), SurfA(hovered ? 12 : 0));
        if (sel)
        {
            HPEN pen = CreatePen(PS_SOLID, D(2), TH().accent);
            HGDIOBJ op = SelectObject(dc, pen);
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
            RoundRect(dc, r.left, r.top, r.right, r.bottom, rad * 2, rad * 2);
            SelectObject(dc, op);
            SelectObject(dc, ob);
            DeleteObject(pen);
        }
        else if (cur) FrameRound(dc, r, rad, MixC(TH().bg, TH().accent, 60));

        if (cur) DotC(dc, r.right - D(7), r.top + D(7), D(3), TH().accent);
        if (item.star)
            DrawTextEx2(dc, g_fChip, TH().accent, r.left + D(5), r.bottom - D(16), D(14), D(12),
                        L"★", DT_LEFT | DT_SINGLELINE);
    };

    for (size_t i = 0; i < g_view.size(); ++i)
        if ((int)i != g_stripHot) one((int)i, false);
    if (g_stripHot >= 0 && g_stripHot < (int)g_view.size())
        one(g_stripHot, true);      // 悬停项最后画，放大时才压在邻居上面

    RestoreDC(dc, sv);
}

// 底部控制条
static void PaintBar(HDC dc)
{
    RECT b = g_rcBar;
    int rad = D(26);

    // 投影：条浮在壁纸上，不是从画面里切出来的一条
    RECT sh = b;
    OffsetRect(&sh, 0, D(6));
    RoundA(dc, sh, rad, RGB(0, 0, 0), LGT() ? 24 : 60);

    // 磨砂底：把"再糊一层"的背景图裁进圆角重铺一遍。条内比条外更柔，这才是玻璃；
    // 直接在背景上盖一层半透明色，看着就是一块塑料板。
    if (g_bgBlur && !EnvOff(L"VW_NOFROST"))
    {
        RECT rc;
        GetClientRect(g_main, &rc);
        int sv = SaveDC(dc);
        HRGN rgn = CreateRoundRectRgn(b.left, b.top, b.right + 1, b.bottom + 1, rad * 2, rad * 2);
        SelectClipRgn(dc, rgn);
        HDC m = CreateCompatibleDC(dc);
        HGDIOBJ o = SelectObject(m, g_bgBlur);
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, nullptr);
        StretchBlt(dc, -D(24), -D(24), rc.right + D(48), rc.bottom + D(48), m, 0, 0, 320, 180, SRCCOPY);
        SelectObject(m, o);
        DeleteDC(m);
        RestoreDC(dc, sv);
        DeleteObject(rgn);
    }

    RoundA(dc, b, rad, LGT() ? RGB(255, 255, 255) : RGB(12, 13, 17), LGT() ? 196 : 168);
    // 顶边一道极淡的高光，玻璃才有厚度
    RECT hl = { b.left + D(16), b.top + D(1), b.right - D(16), b.top + D(2) };
    FillA(dc, hl, RGB(255, 255, 255), LGT() ? 150 : 16);
    FrameRound(dc, b, rad, LGT() ? MixC(RGB(255, 255, 255), TH().ink, 9)
                                 : MixC(RGB(12, 13, 17), RGB(255, 255, 255), 26));

    PaintStrip(dc);
}

// 网格墙
// 库大起来以后，胶片条再顺也只是"一条"：一次能看见 7 张，翻到第 40 张手就酸了。
// 网格墙按窗口宽度自动排列，一屏十几二十张，靠眼睛扫不用一个个推。
static void GridMetrics()
{
    int contentW = g_rcGrid.right - g_rcGrid.left;
    if (contentW < D(200)) contentW = D(200);
    g_gridGap = D(16);
    int minW = D(206);
    int cols = (contentW + g_gridGap) / (minW + g_gridGap);
    if (cols < 2) cols = 2;
    if (cols > 8) cols = 8;
    g_gridCols = cols;
    g_gridCellW = (contentW - (cols - 1) * g_gridGap) / cols;
    if (g_gridCellW < D(90)) g_gridCellW = D(90);
    int th = g_gridCellW * 9 / 16;
    g_gridCellH = th + D(28) + g_gridGap;
}

static int GridMaxScroll()
{
    if (g_view.empty() || g_gridCellH <= 0) return 0;
    int rows = ((int)g_view.size() + g_gridCols - 1) / g_gridCols;
    int totalH = rows * g_gridCellH - g_gridGap;
    int vh = g_rcGrid.bottom - g_rcGrid.top;
    int m = totalH - vh;
    return m > 0 ? m : 0;
}

static RECT GridCellRect(int i)
{
    int rw = i / g_gridCols, c = i % g_gridCols;
    int x = g_rcGrid.left + c * (g_gridCellW + g_gridGap);
    int y = g_rcGrid.top + rw * g_gridCellH - g_gridScrollY;
    int th = g_gridCellW * 9 / 16;
    RECT r = { x, y, x + g_gridCellW, y + th };
    return r;
}

static void EnsureGridVisible(int i)
{
    if (i < 0 || g_gridCellH <= 0) return;
    int rw = i / g_gridCols;
    int top = rw * g_gridCellH;
    int bot = top + g_gridCellH - g_gridGap;
    int vh = g_rcGrid.bottom - g_rcGrid.top;
    if (top - g_gridScrollY < 0) g_gridScrollY = top;
    else if (bot - g_gridScrollY > vh) g_gridScrollY = bot - vh;
    int m = GridMaxScroll();
    if (g_gridScrollY > m) g_gridScrollY = m;
    if (g_gridScrollY < 0) g_gridScrollY = 0;
}

static int GridHitIndex(POINT pt)
{
    if (!g_viewMode || g_view.empty() || g_gridCellW <= 0 || g_gridCellH <= 0) return -1;
    if (pt.x < g_rcGrid.left || pt.x >= g_rcGrid.right) return -1;
    if (pt.y < g_rcGrid.top || pt.y >= g_rcGrid.bottom) return -1;
    int c = (pt.x - g_rcGrid.left) / (g_gridCellW + g_gridGap);
    int rw = (pt.y - g_rcGrid.top + g_gridScrollY) / g_gridCellH;
    if (c < 0 || c >= g_gridCols || rw < 0) return -1;
    int i = rw * g_gridCols + c;
    if (i < 0 || i >= (int)g_view.size()) return -1;
    return i;
}

static void PaintGrid(HDC dc)
{
    if (g_view.empty())
    {
        int cy = (g_rcGrid.top + g_rcGrid.bottom) / 2;
        DrawTextEx2(dc, g_fHero, MixC(TH().ink, TH().bg, 35), g_rcGrid.left, cy - D(40),
                    g_rcGrid.right - g_rcGrid.left, D(38), L"壁纸库还是空的",
                    DT_CENTER | DT_SINGLELINE);
        DrawTextEx2(dc, g_fSmall, TH().dim, g_rcGrid.left, cy + D(4),
                    g_rcGrid.right - g_rcGrid.left, D(24),
                    L"把视频或图片直接拖进窗口，或者点右上角的 ＋ 添加", DT_CENTER | DT_SINGLELINE);
        return;
    }

    GridMetrics();
    int m = GridMaxScroll();
    if (g_gridScrollY > m) g_gridScrollY = m;
    if (g_gridScrollY < 0) g_gridScrollY = 0;

    int n = (int)g_view.size();
    int sel = StripSelRow();
    int rad = D(12);
    int vh = g_rcGrid.bottom - g_rcGrid.top;

    int sv = SaveDC(dc);
    IntersectClipRect(dc, g_rcGrid.left - D(8), g_rcGrid.top - D(4),
                      g_rcGrid.right + D(16), g_rcGrid.bottom + D(4));

    int firstRow = g_gridScrollY / g_gridCellH;
    int lastRow = (g_gridScrollY + vh) / g_gridCellH + 1;

    auto one = [&](int i, bool hovered) {
        LibItem& item = g_lib[g_view[i]];
        RECT r = GridCellRect(i);
        if (r.bottom < g_rcGrid.top - D(40) || r.top > g_rcGrid.bottom + D(40)) return;
        if (hovered) InflateRect(&r, D(3), D(3));
        bool isSel = (i == sel);
        bool isMulti = !g_multi.empty() && MultiHas(item.name);
        bool cur = !g_cfg.last.empty() && _wcsicmp(item.path.c_str(), g_cfg.last.c_str()) == 0;

        if (hovered)
        {
            RECT sh = r;
            OffsetRect(&sh, 0, D(6));
            RoundA(dc, sh, rad, RGB(0, 0, 0), LGT() ? 28 : 80);
        }

        HBITMAP bmp = nullptr;
        auto f = g_gridThumbs.find(LowerStr(item.path));
        if (f != g_gridThumbs.end()) bmp = f->second;
        if (bmp) DrawBmpRound(dc, bmp, r, rad);
        else
        {
            RoundA(dc, r, rad, SurfC(), SurfA(9));
            RequestGridThumb(item.path);
        }

        if (isSel)
        {
            HPEN pen = CreatePen(PS_SOLID, D(2) > 1 ? D(2) : 1, TH().accent);
            HGDIOBJ op = SelectObject(dc, pen);
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
            RoundRect(dc, r.left, r.top, r.right, r.bottom, rad * 2, rad * 2);
            SelectObject(dc, op);
            SelectObject(dc, ob);
            DeleteObject(pen);
        }

        // 多选中：选中的描边 + 右上角打钩，一眼看清选了哪几张
        if (!g_multi.empty() && isMulti)
        {
            HPEN pen = CreatePen(PS_SOLID, D(3) > 1 ? D(3) : 2, TH().accent);
            HGDIOBJ op = SelectObject(dc, pen);
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
            RoundRect(dc, r.left, r.top, r.right, r.bottom, rad * 2, rad * 2);
            SelectObject(dc, op);
            SelectObject(dc, ob);
            DeleteObject(pen);
            AAFillCircle(dc, r.right - D(14), r.top + D(14), D(9), TH().accent);
            DrawTextEx2(dc, g_fChip, RGB(255, 255, 255), r.right - D(23), r.top + D(6),
                        D(18), D(16), L"✓", DT_CENTER | DT_SINGLELINE);
        }

        if (cur) DotC(dc, r.right - D(9), r.top + D(9), D(4), TH().accent);
        if (item.star)
            DrawTextEx2(dc, g_fChip, TH().accent, r.left + D(6), r.bottom - D(17), D(14), D(12),
                        L"★", DT_LEFT | DT_SINGLELINE);

        std::wstring t = DispTitle(&item);
        DrawTextEx2(dc, g_fSmall, isSel ? TH().ink : MixC(TH().ink, TH().bg, 14),
                    r.left + D(2), r.bottom + D(7), r.right - r.left - D(4), D(18),
                    t.c_str(), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    };

    for (int r0 = firstRow; r0 <= lastRow; ++r0)
        for (int c0 = 0; c0 < g_gridCols; ++c0)
        {
            int i = r0 * g_gridCols + c0;
            if (i >= n) break;
            if (i != g_gridHot) one(i, false);
        }
    if (g_gridHot >= 0 && g_gridHot < n) one(g_gridHot, true);   // 悬停项最后画，浮起来压住邻居

    RestoreDC(dc, sv);

    // 右侧细滚动条：只有内容超出一屏才出现
    if (m > 0)
    {
        int x = g_rcGrid.right + D(11);
        RECT track = { x, g_rcGrid.top, x + D(6), g_rcGrid.bottom };
        RoundA(dc, track, D(3), SurfC(), SurfA(14));
        int totalH = vh + m;
        int tH = (int)((long long)vh * vh / totalH);
        if (tH < D(36)) tH = D(36);
        int tY = g_rcGrid.top + (vh - tH) * g_gridScrollY / m;
        RECT thumb = { track.left, tY, track.right, tY + tH };
        RoundA(dc, thumb, D(3), TH().accent, 140);
    }
}

// 控件
static bool HitEnabled(int id)
{
    bool sel = SelectedItem() != nullptr;
    switch (id)
    {
    case ID_BTN_APPLY:
    case ID_BTN_PV:
    case ID_BTN_STAR:
    case ID_BTN_UP:
    case ID_BTN_DN:
    case ID_BTN_DEL:  return sel;
    case ID_BTN_STOP: return !g_stopped || g_wp.AnyRunning();
    default:          return true;
    }
}

static void PaintCtl(HDC dc, const HitBox& hb)
{
    bool hot = (g_hotId == hb.id);
    bool en = HitEnabled(hb.id);
    RECT r = hb.r;
    int hgt = r.bottom - r.top;
    int rad = hgt / 2;
    COLORREF ink = en ? TH().ink : MixC(TH().ink, TH().bg, 65);

    switch (hb.id)
    {
    case ID_BTN_APPLY:
    {
        if (en) GradRound(dc, r, rad, TH().accent, TH().accent2);
        else RoundA(dc, r, rad, SurfC(), SurfA(10));
        if (hot && en) RoundA(dc, r, rad, SurfC(), SurfA(26));
        DrawTextEx2(dc, g_fBold, en ? RGB(255, 255, 255) : MixC(TH().ink, TH().bg, 45),
                    r.left, r.top, r.right - r.left, hgt, L"设为壁纸",
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ID_BTN_ADD:
    {
        RoundA(dc, r, rad, SurfC(), SurfA(hot ? 20 : 12));
        FrameRound(dc, r, rad, MixC(TH().bg, TH().ink, hot ? 34 : 24));
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2, a = D(6);
        HPEN pen = CreatePen(PS_SOLID, D(2) > 0 ? D(2) : 1, TH().ink);
        HGDIOBJ op = SelectObject(dc, pen);
        MoveToEx(dc, cx - a, cy, nullptr); LineTo(dc, cx + a + 1, cy);
        MoveToEx(dc, cx, cy - a, nullptr); LineTo(dc, cx, cy + a + 1);
        SelectObject(dc, op);
        DeleteObject(pen);
        break;
    }
    case ID_BTN_SET:
    {
        RoundA(dc, r, rad, SurfC(), SurfA(hot ? 18 : 10));
        FrameRound(dc, r, rad, MixC(TH().bg, TH().ink, hot ? 32 : 22));
        DrawTextEx2(dc, g_fChip, TH().ink, r.left, r.top, r.right - r.left, hgt, L"设置",
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ID_BTN_LIGHT:
    {
        // 深浅切换：图标自己画（半圆的月亮 / 带光条的太阳），比字符稳
        RoundA(dc, r, rad, SurfC(), SurfA(hot ? 18 : 10));
        FrameRound(dc, r, rad, MixC(TH().bg, TH().ink, hot ? 32 : 22));
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
        if (LGT())
        {
            // 当前浅色 → 画月亮，点一下回深色
            int rr = D(6);
            AAFillCircle(dc, cx, cy, rr, TH().ink);
            AAFillCircle(dc, cx + D(3), cy - D(2), rr, MixC(TH().bg, TH().ink, 10));
        }
        else
        {
            // 当前深色 → 画太阳
            int rr = D(3);
            AAFillCircle(dc, cx, cy, rr, TH().ink);
            double wpx = D(2) > 0 ? D(2) : 1;
            for (int k = 0; k < 8; ++k)
            {
                static const int dx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
                static const int dy[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                AAStrokeLine(dc, cx + dx[k] * D(5), cy + dy[k] * D(5),
                             cx + dx[k] * D(7), cy + dy[k] * D(7), wpx, TH().ink);
            }
        }
        break;
    }
    case ID_BTN_GRID:
    {
        // 视图切换：四宫格图标，网格模式时底色点亮
        bool on = g_viewMode != 0;
        if (on) RoundA(dc, r, rad, TH().accent, 210);
        else RoundA(dc, r, rad, SurfC(), SurfA(hot ? 18 : 10));
        FrameRound(dc, r, rad, on ? MixC(TH().accent, TH().ink, 10) : MixC(TH().bg, TH().ink, hot ? 32 : 22));
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
        int q = D(4), gp = D(2);
        COLORREF ic = on ? RGB(255, 255, 255) : TH().ink;
        for (int k = 0; k < 4; ++k)
        {
            int bx = cx + (k % 2 ? gp : -q - gp);
            int byy = cy + (k / 2 ? gp : -q - gp);
            RECT dr = { bx, byy, bx + q, byy + q };
            AAFillRound(dc, dr, D(1), ic);
        }
        break;
    }
    case ID_SEARCH:
    {
        // 搜索框底座：编辑框是它的子窗口，颜色和这里一致，看起来就是一个胶囊。
        // 不要描边——一道线立刻显成"输入框"，去掉之后才是 iOS 那种灰底药丸。
        RoundA(dc, r, rad, LGT() ? RGB(238, 240, 244) : RGB(32, 34, 42), 255);
        int cy = (r.top + r.bottom) / 2, cx = r.left + D(15);
        COLORREF ring = MixC(TH().dim, TH().bg, 15);
        int rr = D(4);
        AAFillCircle(dc, cx, cy - D(1), rr, ring);
        AAFillCircle(dc, cx, cy - D(1), rr - (D(1) > 0 ? D(1) : 1),
                     LGT() ? RGB(238, 240, 244) : RGB(32, 34, 42));
        AAStrokeLine(dc, cx + D(3), cy + D(1), cx + D(6), cy + D(4), D(2) > 0 ? D(2) : 1, ring);
        break;
    }
    case ID_SORT:
    {
        RoundA(dc, r, rad, SurfC(), SurfA(hot ? 16 : 9));
        FrameRound(dc, r, rad, MixC(TH().bg, TH().ink, hot ? 30 : 20));
        DrawTextEx2(dc, g_fChip, MixC(TH().ink, TH().bg, 10), r.left + D(13), r.top,
                    r.right - r.left - D(34), hgt, g_sortText.c_str(),
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        int cx = r.right - D(14), cy = (r.top + r.bottom) / 2;
        POINT pt[3] = { { cx - D(4), cy - D(2) }, { cx + D(4), cy - D(2) }, { cx, cy + D(3) } };
        HBRUSH br = CreateSolidBrush(TH().dim);
        HGDIOBJ ob = SelectObject(dc, br);
        HGDIOBJ op = SelectObject(dc, GetStockObject(NULL_PEN));
        Polygon(dc, pt, 3);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(br);
        break;
    }
    case ID_KIND:
    {
        RoundA(dc, r, rad, SurfC(), SurfA(9));
        int w3 = (r.right - r.left) / kKindCount;
        for (int i = 0; i < kKindCount; ++i)
        {
            int l0 = r.left + w3 * i;
            int l1 = (i == kKindCount - 1) ? r.right : r.left + w3 * (i + 1);
            bool sel = (i == g_kindIdx);
            if (sel)
            {
                RECT sr = { l0 + D(2), r.top + D(2), l1 - D(2), r.bottom - D(2) };
                RoundA(dc, sr, (hgt - D(4)) / 2, RGB(255, 255, 255), LGT() ? 242 : 22);
                FrameRound(dc, sr, (hgt - D(4)) / 2, MixC(TH().bg, TH().ink, LGT() ? 8 : 30));
            }
            DrawTextEx2(dc, sel ? g_fBold : g_fChip, sel ? TH().ink : TH().dim,
                        l0, r.top, l1 - l0, hgt, kKindShort[i],
                        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        break;
    }
    case ID_BTN_STAR:
    {
        if (hot) RoundA(dc, r, rad, SurfC(), SurfA(10));
        LibItem* it = SelectedItem();
        bool on = it && it->star;
        DrawTextEx2(dc, g_fBody, on ? TH().accent : ink, r.left, r.top, r.right - r.left, hgt,
                    L"★", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ID_BTN_UP:
    case ID_BTN_DN:
    {
        if (hot) RoundA(dc, r, rad, SurfC(), SurfA(10));
        DrawTextEx2(dc, g_fBody, ink, r.left, r.top, r.right - r.left, hgt,
                    hb.id == ID_BTN_UP ? L"↑" : L"↓",
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ID_BTN_DEL:
    {
        int n = (int)g_multi.size();
        if (hot || n > 0) RoundA(dc, r, rad, SurfC(), SurfA(n > 0 ? 16 : 10));
        std::wstring lb = n > 0 ? (L"删除 " + std::to_wstring(n)) : L"删除";
        DrawTextEx2(dc, g_fChip, (hot || n > 0) ? kRed : ink, r.left, r.top, r.right - r.left, hgt,
                    lb.c_str(), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ID_BTN_PV:
    case ID_BTN_STOP:
    {
        RoundA(dc, r, rad, SurfC(), SurfA(hot ? 18 : 10));
        FrameRound(dc, r, rad, MixC(TH().bg, TH().ink, hot ? 30 : 20));
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
        if (hb.id == ID_BTN_PV)
        {
            POINT pt[3] = { { cx - D(4), cy - D(6) }, { cx - D(4), cy + D(6) }, { cx + D(7), cy } };
            HBRUSH br = CreateSolidBrush(en ? TH().ink : MixC(TH().ink, TH().bg, 65));
            HGDIOBJ ob = SelectObject(dc, br);
            HGDIOBJ op = SelectObject(dc, GetStockObject(NULL_PEN));
            Polygon(dc, pt, 3);
            SelectObject(dc, ob);
            SelectObject(dc, op);
            DeleteObject(br);
        }
        else
        {
            RECT sr = { cx - D(5), cy - D(5), cx + D(5), cy + D(5) };
            FillA(dc, sr, en ? TH().ink : MixC(TH().ink, TH().bg, 65), 255);
        }
        break;
    }
    default: break;
    }
}

// 弹出菜单：现在按钮不是子窗口了，锚点直接给矩形
static void PopupChoice(int id, RECT anchor)
{
    HMENU m = CreatePopupMenu();
    int n = (id == ID_KIND) ? kKindCount : 4;
    int cur = (id == ID_KIND) ? g_kindIdx : g_cfg.sortMode;
    for (int i = 0; i < n; ++i)
        AppendMenuW(m, MF_STRING | (i == cur ? MF_CHECKED : 0), 9000 + i,
                    (id == ID_KIND) ? kKindNames[i] : kSortNames[i]);

    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                  anchor.left, anchor.bottom, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd < 9000) return;

    int i = cmd - 9000;
    if (id == ID_KIND) { g_kindIdx = i; g_kindText = kKindNames[i]; RebuildList(); }
    else
    {
        g_cfg.sortMode = i;
        g_sortText = kSortNames[i];
        SaveCfg();
        RebuildList();
    }
    InvalidateRect(g_main, nullptr, TRUE);
}

// 提示条
static void PaintToast(HDC dc)
{
    if (!g_toastWas || GetTickCount64() > g_toastUntil) return;
    RECT r = g_rcToast;
    COLORREF col = g_toastOk ? kGreen : kRed;
    RoundRectC(dc, r, D(10), MixC(TH().card, col, 6), MixC(TH().card, col, 40));
    // 左侧色条
    RECT bar = { r.left, r.top + D(6), r.left + D(4), r.bottom - D(6) };
    RoundRectC(dc, bar, D(2), col, 0);
    DrawTextEx2(dc, g_fBold, col, r.left + D(16), r.top, D(22), r.bottom - r.top,
                g_toastOk ? L"√" : L"!", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawTextEx2(dc, g_fSmall, TH().ink, r.left + D(42), r.top, r.right - r.left - D(56), r.bottom - r.top,
                g_toastText.c_str(), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

// 主绘制
static void PaintMain(HDC dc)
{
    RECT rc;
    GetClientRect(g_main, &rc);

    PaintBackdrop(dc, rc);
    PaintTopBar(dc);
    if (g_viewMode) PaintGrid(dc);
    else PaintHero(dc, rc);
    PaintBar(dc);
    for (auto& hb : g_hits) PaintCtl(dc, hb);
    PaintToast(dc);
}

// 布局
static void Layout()
{
    RECT rc;
    GetClientRect(g_main, &rc);
    int cw = rc.right, ch = rc.bottom;

    g_hits.clear();
    g_rcHeader = { 0, 0, cw, D(68) };

    // 顶栏：右侧一排，从右往左摆
    int cy = D(34);
    int right = cw - D(22);
    auto add = [&](int id, int w, int h) {
        RECT r = { right - w, cy - h / 2, right, cy + h / 2 };
        g_hits.push_back({ id, r });
        right = r.left - D(8);
        return r;
    };

    add(ID_BTN_SET, D(56), D(30));
    add(ID_BTN_LIGHT, D(34), D(30));
    add(ID_BTN_ADD, D(34), D(34));
    right -= D(2);
    RECT sr = add(ID_SEARCH, D(200), D(30));
    right -= D(2);
    add(ID_SORT, D(110), D(28));
    add(ID_KIND, D(228), D(28));
    add(ID_BTN_GRID, D(34), D(28));

    // 搜索编辑框内嵌在胶囊里
    if (g_search)
        MoveWindow(g_search, sr.left + D(28), sr.top + D(6),
                   (sr.right - sr.left) - D(38), (sr.bottom - sr.top) - D(12), TRUE);

    // 底部玻璃条
    int barH = D(96);
    g_rcBar = { D(20), ch - D(18) - barH, cw - D(20), ch - D(18) };
    int by = (g_rcBar.top + g_rcBar.bottom) / 2;

    // 条内右侧动作，从右往左摆
    int rx = g_rcBar.right - D(18);
    auto addBar = [&](int id, int w, int h) {
        RECT r = { rx - w, by - h / 2, rx, by + h / 2 };
        g_hits.push_back({ id, r });
        rx = r.left - D(8);
        return r;
    };
    addBar(ID_BTN_APPLY, D(112), D(40));
    rx -= D(4);
    addBar(ID_BTN_STOP, D(40), D(40));
    addBar(ID_BTN_PV, D(40), D(40));
    rx -= D(6);
    addBar(ID_BTN_DEL, g_multi.empty() ? D(48) : D(74), D(30));
    addBar(ID_BTN_DN, D(30), D(30));
    addBar(ID_BTN_UP, D(30), D(30));
    addBar(ID_BTN_STAR, D(30), D(30));

    // 胶片条可视区
    int th = D(g_thumbH);
    g_rcStrip = { g_rcBar.left + D(18), by - th / 2, rx - D(10), by + th / 2 };
    if (g_rcStrip.right < g_rcStrip.left + D(60)) g_rcStrip.right = g_rcStrip.left + D(60);

    // 主视觉：16:9 尽量大，下面给它留三行字
    int heroTop = D(76);
    int heroBot = g_rcBar.top - D(16) - D(88);
    int availW = cw - D(96);
    int availH = heroBot - heroTop;
    if (availH < D(120)) availH = D(120);
    int w = availW, hh = w * 9 / 16;
    if (hh > availH) { hh = availH; w = hh * 16 / 9; }
    if (w < D(200)) { w = availW; hh = availH; }
    int hx = (cw - w) / 2;
    int hy = heroTop + (availH - hh) / 2;
    g_rcHero = { hx, hy, hx + w, hy + hh };
    g_rcPane = g_rcHero;
    g_rcListCard = g_rcHero;
    g_rcFooter = { 0, ch, cw, ch };

    // 网格墙的内容区：顶栏底下到玻璃条上面，右边留出滚动条的位置
    g_rcGrid = { D(30), g_rcHeader.bottom + D(8), cw - D(34), g_rcBar.top - D(14) };
    if (g_rcGrid.bottom < g_rcGrid.top + D(100)) g_rcGrid.bottom = g_rcGrid.top + D(100);
    if (!g_viewModeInit)
    {
        g_viewMode = g_cfg.gridView ? 1 : 0;
        g_viewModeInit = true;
    }
    if (g_viewMode) GridMetrics();

    if (g_list) ShowWindow(g_list, SW_HIDE);

    // 提示条：右上角的空档，别压壁纸标题和参数
    int tw = D(500);
    if (tw > cw - D(80)) tw = cw - D(80);
    g_rcToast = { cw - D(22) - tw, g_rcHeader.bottom + D(8), cw - D(22), g_rcHeader.bottom + D(52) };

    EnsureStripVisible();
}

// 调度
static void Tick()
{
    g_wp.Reap();          // 交接收尾：新画面已上屏就把旧引擎停掉
    SyncMarkIfChanged();
    DiagFullscreen();     // VW_DIAG=1 时把全屏判定过程写进日志（自动化测试用）

    // 1) 暂停判定
    std::wstring why;
    bool shouldPause = ShouldPause(why);
    if (!g_paused)
    {
        if (shouldPause)
        {
            g_paused = 1;
            g_pauseWhy = why;
            g_wp.SetPaused(true);
            UpdateStatus();
            LogLine("pause begin: %s", PauseWhyAscii(why));
        }
    }
    else if (g_pauseWhy != L"手动暂停" && g_pauseWhy != L"正在预览")
    {
        if (!shouldPause)
        {
            g_paused = 0;
            g_pauseWhy.clear();
            g_wp.SetPaused(false);
            g_applyTick = GetTickCount64();
            UpdateStatus();
            LogLine("pause end");
        }
    }

    // 主题变了同步刷
    {
        static int lastSig = -1;
        int sig = ((g_cfg.theme & 7) << 1) | (g_cfg.light ? 1 : 0);
        if (lastSig != sig)
        {
            lastSig = sig;
            BuildTheme();
            ApplyCaptionTheme();
            if (g_list)
            {
                // 图墙底色用页面灰、缩略图自己带白底圆角，才有"卡片浮在面板上"的层次；
                // 两边都是纯白就是一片白，只能靠 1px 描边撑边界，看着很平。
                ListView_SetBkColor(g_list, TH().bg);
                ListView_SetTextBkColor(g_list, TH().bg);
                ListView_SetTextColor(g_list, TH().ink);
                InvalidateRect(g_list, nullptr, TRUE);
                ApplyGridSize(false);   // 缩略图四角填的是墙面色，换主题要重做一遍
            }
            if (g_main) InvalidateRect(g_main, nullptr, TRUE);
        }
    }

    // 状态区/进度刷新
    if (g_main && IsWindowVisible(g_main))
    {
        InvalidateRect(g_main, &g_rcHeader, FALSE);
        InvalidateRect(g_main, &g_rcPane, FALSE);
        if (g_toastWas && GetTickCount64() > g_toastUntil)
        {
            g_toastWas = false;
            InvalidateRect(g_main, &g_rcToast, FALSE);
        }
    }

    if (g_paused) return;

    // 4) 壁纸线程没在跑：先决定要不要重挂，然后直接收工去做别的（降帧、轮换对没画面的引擎没意义）
    if (!g_stopped && !g_cfg.last.empty() && !g_wp.AnyRunning())
    {
        if (g_retry < 3)
        {
            ++g_retry;
            LogLine("wallpaper retry %d %ls", g_retry, g_cfg.last.c_str());
            ApplyPath(g_cfg.last, true, false, false);
        }
        else if (!g_readyWarned && g_applyTick && GetTickCount64() - g_applyTick > 4000 && !g_wp.Ready())
        {
            // 重试 3 次都没画面：这个文件本机解不了，别再刷了，明确告诉用户
            g_readyWarned = true;
            LogLine("wallpaper never showed up, give up retry");
            Toast(L"这个壁纸放不出来，已停止重试", false);
            Balloon(L"VideoWall", L"这个壁纸在当前电脑上解不开（8K 或特殊编码的影片需要硬件解码）。"
                                   L"换一个 4K 及以下的视频试试，详情见程序目录下的 debug.log。");
        }
        return;
    }

    // 全屏时降速（不暂停的那种）
    {
        bool fs = g_cfg.autoPause && g_cfg.fullSlow && FullscreenAppForeground();
        g_wp.PushSpeed(fs ? (g_cfg.speed * 2 / 5) : g_cfg.speed);
    }

    // 2) 高负载自动降帧
    if (g_cfg.autoFps)
    {
        static ULONGLONG last = 0;
        if (GetTickCount64() - last > 2000)
        {
            last = GetTickCount64();
            int cpu = SampleCpuPercent();
            if (!g_throttled && cpu > 70) { g_throttled = 1; g_wp.PushFps(30); LogLine("throttle on cpu=%d", cpu); }
            else if (g_throttled && cpu < 40) { g_throttled = 0; g_wp.PushFps(g_cfg.fpsCap); LogLine("throttle off cpu=%d", cpu); }
        }
    }
    else if (g_throttled) { g_throttled = 0; g_wp.PushFps(g_cfg.fpsCap); }

    // 3) 轮换（图片单独按"图片停留"，否则 30 帧的图一贴上去就被当成播完换走了）
    //    前提是当前壁纸真的出过画面：否则一个解不开的片子会被判成"播完"，
    //    轮换到下一个、下一个也解不开，来回切个不停，日志和气泡都会刷爆
    if (g_wp.Ready())
    {
        LibItem* it = FindLib(g_cfg.last);
        bool isStill = it && it->image;
        if (isStill)
        {
            if (g_cfg.imgSec > 0 &&
                GetTickCount64() - g_applyTick >= (ULONGLONG)g_cfg.imgSec * 1000)
                RotateNext();
        }
        else if (g_cfg.durMode == 1)
        {
            if (GetTickCount64() - g_applyTick >= (ULONGLONG)g_cfg.durSec * 1000)
                RotateNext();
        }
        else if (g_cfg.durMode == 0)
        {
            WallpaperEngine* e = g_wp.First();
            if (e && e->Ended()) RotateNext();
        }
    }

    // 4) 壁纸线程意外收工就重挂（最多 3 次，绝不能清零计数，否则会无限重试）
    //    注意：上面的"没在跑就直接 return"分支已经把重试/提示做完了，这里只兜住"跑到一半断掉但有画面"的情况
    if (!g_stopped && !g_cfg.last.empty() && !g_wp.AnyRunning() && g_retry < 3)
    {
        ++g_retry;
        LogLine("wallpaper retry %d %ls", g_retry, g_cfg.last.c_str());
        ApplyPath(g_cfg.last, true, false, false);
    }

    // 5) 重试 3 次还不出来：说明这个文件本机解不了，停止重试并明确告诉用户
    if (!g_stopped && !g_readyWarned && g_applyTick && g_retry >= 3 &&
        GetTickCount64() - g_applyTick > 4000 &&
        !g_wp.Ready() && !g_wp.AnyRunning())
    {
        g_readyWarned = true;
        LogLine("wallpaper never showed up, give up retry");
        Toast(L"这个壁纸放不出来，已停止重试", false);
        Balloon(L"VideoWall", L"这个壁纸在当前电脑上解不开（8K 或特殊编码的影片需要硬件解码）。"
                               L"换一个 4K 及以下的视频试试，详情见程序目录下的 debug.log。");
    }
}

// 命中
static int StripHitRow(POINT pt)
{
    if (!PtInRect(&g_rcStrip, pt)) return -1;
    int adv = D(g_thumbW) + D(10);
    if (adv <= 0) return -1;
    int i = (pt.x - g_rcStrip.left - g_stripX) / adv;
    if (i < 0 || i >= (int)g_view.size()) return -1;
    return i;
}

static void SelectRow(int row)
{
    if (row < 0 || row >= (int)g_view.size()) return;
    ListView_SetItemState(g_list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_SetItemState(g_list, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

static void ClampStrip()
{
    int w = g_rcStrip.right - g_rcStrip.left;
    int adv = D(g_thumbW) + D(10);
    int total = (int)g_view.size() * adv - D(10);
    if (total <= w || w <= 0) { g_stripX = 0; return; }
    if (g_stripX > 0) g_stripX = 0;
    if (g_stripX < w - total) g_stripX = w - total;
}

static void HitAction(HWND h, const HitBox& hb, POINT pt)
{
    if (!HitEnabled(hb.id)) return;
    if (hb.id == ID_SEARCH) { if (g_search) SetFocus(g_search); return; }
    if (hb.id == ID_BTN_LIGHT)
    {
        g_cfg.light = g_cfg.light ? 0 : 1;
        SaveCfg();
        BuildTheme();
        ApplyCaptionTheme();
        if (g_list)
        {
            ListView_SetBkColor(g_list, TH().bg);
            ListView_SetTextBkColor(g_list, TH().bg);
            ListView_SetTextColor(g_list, TH().ink);
        }
        if (g_search) InvalidateRect(g_search, nullptr, TRUE);
        InvalidateRect(g_main, nullptr, TRUE);
        return;
    }
    if (hb.id == ID_BTN_GRID)
    {
        g_viewMode = g_viewMode ? 0 : 1;
        g_cfg.gridView = g_viewMode;
        SaveCfg();
        g_gridScrollY = 0;
        g_gridHot = -1;
        MultiClear();
        Layout();
        int i = StripSelRow();
        if (g_viewMode && i >= 0) EnsureGridVisible(i);
        InvalidateRect(h, nullptr, TRUE);
        return;
    }
    if (hb.id == ID_KIND)
    {
        int w3 = (hb.r.right - hb.r.left) / kKindCount;
        if (w3 <= 0) return;
        int i = (pt.x - hb.r.left) / w3;
        if (i < 0) i = 0;
        if (i > kKindCount - 1) i = kKindCount - 1;
        if (i != g_kindIdx)
        {
            g_kindIdx = i;
            g_kindText = kKindNames[i];
            MultiClear();
            RebuildList();
            Layout();
            InvalidateRect(g_main, nullptr, TRUE);
        }
        return;
    }
    if (hb.id == ID_SORT) { PopupChoice(ID_SORT, hb.r); return; }
    SendMessageW(h, WM_COMMAND, MAKEWPARAM(hb.id, 0), 0);
}

// 窗口过程
static LRESULT CALLBACK MainProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m)
    {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        HDC mem = CreateCompatibleDC(dc);
        RECT rc;
        GetClientRect(h, &rc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        PaintMain(mem);
        // 整块贴回
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }

    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) Layout();
        return 0;

    case WM_GETMINMAXINFO:
    {
        // 别让窗口缩到把详情面板挤爆
        if (g_fs) return 0;
        MINMAXINFO* mm = (MINMAXINFO*)lp;
        RECT r = { 0, 0, D(1080), D(700) };
        AdjustWindowRectEx(&r, (DWORD)GetWindowLongPtrW(h, GWL_STYLE), FALSE,
                           (DWORD)GetWindowLongPtrW(h, GWL_EXSTYLE));
        mm->ptMinTrackSize.x = r.right - r.left;
        mm->ptMinTrackSize.y = r.bottom - r.top;
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int hot = 0;
        for (auto& hb : g_hits)
            if (PtInRect(&hb.r, pt)) { hot = hb.id; break; }
        int srow = StripHitRow(pt);
        int grow = GridHitIndex(pt);
        if (hot != g_hotId || srow != g_stripHot || grow != g_gridHot)
        {
            g_hotId = hot;
            g_stripHot = srow;
            g_gridHot = grow;
            InvalidateRect(h, nullptr, FALSE);
        }
        if (!g_hotTracked)
        {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            if (TrackMouseEvent(&tme)) g_hotTracked = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_hotTracked = false;
        if (g_hotId || g_stripHot >= 0 || g_gridHot >= 0)
        {
            g_hotId = 0;
            g_stripHot = -1;
            g_gridHot = -1;
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int grow = GridHitIndex(pt);
        if (grow >= 0)
        {
            const std::wstring name = g_lib[g_view[grow]].name;
            bool ctrl = (wp & MK_CONTROL) != 0;
            bool shift = (wp & MK_SHIFT) != 0;
            SelectRow(grow);
            if (ctrl) { MultiToggle(name); g_multiAnchor = name; }
            else if (shift && !g_multiAnchor.empty()) MultiRange(g_multiAnchor, name);
            else MultiClear();
            if (!ctrl && !shift) g_multiAnchor = name;
            Layout();
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        int row = StripHitRow(pt);
        if (row >= 0) { SelectRow(row); return 0; }
        for (auto& hb : g_hits)
            if (PtInRect(&hb.r, pt)) { HitAction(h, hb, pt); return 0; }
        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int grow = GridHitIndex(pt);
        if (grow >= 0)
        {
            SelectRow(grow);
            SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_APPLY, 0), 0);
            return 0;
        }
        int row = StripHitRow(pt);
        if (row >= 0)
        {
            SelectRow(row);
            SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_APPLY, 0), 0);
            return 0;
        }
        for (auto& hb : g_hits)
            if (PtInRect(&hb.r, pt)) { HitAction(h, hb, pt); return 0; }
        return 0;
    }

    case WM_CTLCOLOREDIT:
    {
        HDC dc = (HDC)wp;
        COLORREF bgc = LGT() ? RGB(238, 240, 244) : RGB(32, 34, 42);
        SetTextColor(dc, TH().ink);
        SetBkColor(dc, bgc);
        SetBkMode(dc, OPAQUE);
        static HBRUSH sb = nullptr;
        static COLORREF sbCol = 0xFFFFFFFF;
        if (!sb || sbCol != bgc)
        {
            if (sb) DeleteObject(sb);
            sb = CreateSolidBrush(bgc);
            sbCol = bgc;
        }
        return (LRESULT)sb;
    }

    case WM_COMMAND:
    {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == ID_BTN_ADD)
        {
            std::vector<std::wstring> files;
            IFileOpenDialog* dlg = nullptr;
            if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_IFileOpenDialog, (void**)&dlg)))
            {
                COMDLG_FILTERSPEC specs[2] = {
                    { L"视频与图片", L"*.mp4;*.mkv;*.mov;*.avi;*.wmv;*.webm;*.m4v;*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.webp" },
                    { L"所有文件", L"*.*" },
                };
                dlg->SetFileTypes(2, specs);
                dlg->SetOptions(FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM);
                if (SUCCEEDED(dlg->Show(g_main)))
                {
                    IShellItemArray* arr = nullptr;
                    if (SUCCEEDED(dlg->GetResults(&arr)) && arr)
                    {
                        DWORD n = 0;
                        arr->GetCount(&n);
                        for (DWORD i = 0; i < n; ++i)
                        {
                            IShellItem* it = nullptr;
                            if (SUCCEEDED(arr->GetItemAt(i, &it)) && it)
                            {
                                wchar_t* p = nullptr;
                                if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p)
                                {
                                    files.push_back(p);
                                    CoTaskMemFree(p);
                                }
                                it->Release();
                            }
                        }
                        arr->Release();
                    }
                }
                dlg->Release();
            }
            int added = ImportFiles(files, true);
            RebuildList();
            if (added > 0)
            {
                wchar_t b[64];
                swprintf(b, 64, L"已添加 %d 个壁纸", added);
                Toast(b, true);
            }
            return 0;
        }
        if (id == ID_BTN_APPLY)
        {
            LibItem* it = SelectedItem();
            if (!it) { Toast(L"先在左侧选一个壁纸", false); return 0; }
            ApplyPath(it->path);
            RefreshCurrentMark();
            return 0;
        }
        if (id == ID_BTN_PREVIEW || id == ID_BTN_PV)
        {
            LibItem* it = PaneItem();
            if (!it) { Toast(L"先选一个壁纸再预览", false); return 0; }
            OpenPreview(it->path);
            return 0;
        }
        if (id == ID_BTN_DEL)
        {
            // 多选批量删：一次确认、一次重建，选多少删多少
            if (!g_multi.empty())
            {
                std::vector<std::wstring> names = g_multi;
                int n = (int)names.size();
                wchar_t q[256] = {};
                swprintf(q, 256, L"要把选中的 %d 个壁纸从壁纸库删除吗？\n文件会一并删掉。", n);
                if (MessageBoxW(h, q, L"VideoWall", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
                int done = 0;
                for (auto& nm : names)
                {
                    LibItem* it = FindLib(PathJoin(g_wallDir, nm));
                    if (!it) continue;
                    std::wstring path = it->path;
                    if (_wcsicmp(path.c_str(), g_cfg.last.c_str()) == 0) StopWallpaper();
                    if (DeleteFileW(path.c_str())) done++;
                    for (size_t k = 0; k < g_order.size(); ++k)
                        if (_wcsicmp(g_order[k].c_str(), nm.c_str()) == 0) { g_order.erase(g_order.begin() + k); break; }
                    for (size_t k = 0; k < g_stars.size(); ++k)
                        if (_wcsicmp(g_stars[k].c_str(), nm.c_str()) == 0) { g_stars.erase(g_stars.begin() + k); break; }
                }
                MultiClear();
                ScanLibrary();
                SaveCfg();
                RebuildList();
                Layout();
                wchar_t b[96] = {};
                swprintf(b, 96, L"已删除 %d 个壁纸", done);
                Toast(b, done > 0);
                InvalidateRect(g_main, nullptr, FALSE);
                return 0;
            }
            int i = SelectedLibIndex();
            if (i < 0) { Toast(L"先在左侧选一个壁纸", false); return 0; }
            std::wstring path = g_lib[i].path;
            if (MessageBoxW(h, (L"要把「" + g_lib[i].name + L"」从壁纸库删除吗？\n文件会一并删掉。").c_str(),
                            L"VideoWall", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
            if (_wcsicmp(path.c_str(), g_cfg.last.c_str()) == 0) StopWallpaper();
            DeleteFileW(path.c_str());
            for (size_t k = 0; k < g_order.size(); ++k)
                if (_wcsicmp(g_order[k].c_str(), BaseName(path).c_str()) == 0) { g_order.erase(g_order.begin() + k); break; }
            for (size_t k = 0; k < g_stars.size(); ++k)
                if (_wcsicmp(g_stars[k].c_str(), BaseName(path).c_str()) == 0) { g_stars.erase(g_stars.begin() + k); break; }
            ScanLibrary();
            SaveCfg();
            RebuildList();
            Layout();
            Toast(L"已删除 " + BaseName(path), true);
            return 0;
        }
        if (id == ID_BTN_STOP)
        {
            if (!g_wp.AnyRunning() && g_stopped) { Toast(L"当前没有在播放壁纸", false); return 0; }
            StopWallpaper();
            return 0;
        }
        if (id == ID_BTN_STAR)
        {
            int i = SelectedLibIndex();
            if (i < 0) { Toast(L"先在左侧选一个壁纸", false); return 0; }
            g_lib[i].star = !g_lib[i].star;
            if (g_lib[i].star) ListAddUnique(g_stars, g_lib[i].name);
            else
            {
                for (size_t k = 0; k < g_stars.size(); ++k)
                    if (_wcsicmp(g_stars[k].c_str(), g_lib[i].name.c_str()) == 0) { g_stars.erase(g_stars.begin() + k); break; }
            }
            SaveCfg();
            RebuildList();
            return 0;
        }
        if (id == ID_BTN_UP || id == ID_BTN_DN)
        {
            int i = SelectedLibIndex();
            if (i < 0) { Toast(L"先在左侧选一个壁纸", false); return 0; }
            std::wstring name = g_lib[i].name;
            EnsureOrderFull();
            // 排序参照"当前真正会播到的那些"：
            //  · 只播星标 → 只看星标
            //  · 正在看某个筛选页（视频/图片/星标）→ 就按眼前这一列排
            // 这样按一下↑，眼睛看到的那张确实往前挪了一格，不会"按了没反应"
            std::vector<std::wstring> pool;
            if (g_kindIdx != 0)
            {
                for (int idx : g_view) pool.push_back(g_lib[idx].name);
            }
            else
            {
                for (auto& p : BuildPool()) pool.push_back(BaseName(p));
            }
            int pk = -1;
            for (size_t k = 0; k < pool.size(); ++k)
                if (_wcsicmp(pool[k].c_str(), name.c_str()) == 0) { pk = (int)k; break; }
            std::wstring other;
            if (pk >= 0)
            {
                int nk = (id == ID_BTN_UP) ? pk - 1 : pk + 1;
                if (nk >= 0 && nk < (int)pool.size()) other = pool[nk];
            }
            if (other.empty()) { Toast(L"已经是最前/最后一位了", false); return 0; }
            size_t ka = (size_t)-1, kb = (size_t)-1;
            for (size_t k = 0; k < g_order.size(); ++k)
            {
                if (_wcsicmp(g_order[k].c_str(), name.c_str()) == 0) ka = k;
                if (_wcsicmp(g_order[k].c_str(), other.c_str()) == 0) kb = k;
            }
            if (ka == (size_t)-1 || kb == (size_t)-1) { Toast(L"排序表里找不到这一项", false); return 0; }
            std::swap(g_order[ka], g_order[kb]);
            // 列表切到"自定义顺序"，让移动结果直接看得见
            g_cfg.sortMode = 3;
            g_sortText = kSortNames[3];
            SaveCfg();
            RebuildList();
            SelectByName(name);
            std::wstring show = name;
            size_t dot = show.find_last_of(L'.');
            if (dot != std::wstring::npos) show.erase(dot);
            Toast((g_cfg.starOnly ? L"星标顺序：" : L"") +
                  (id == ID_BTN_UP ? (L"「" + show + L"」已上移") : (L"「" + show + L"」已下移")), true);
            return 0;
        }
        if (id == ID_BTN_SET) { OpenSettings(g_main); return 0; }
        if (id == ID_BTN_FULL) { ToggleFullscreen(g_main); return 0; }
        if (id == ID_SEARCH && code == EN_CHANGE) { RebuildList(); return 0; }
        if (id == ID_KIND || id == ID_SORT)
        {
            for (auto& hb : g_hits)
                if (hb.id == id) { PopupChoice(id, hb.r); break; }
            return 0;
        }
        if (id == ID_ZOOM_OUT) { ZoomGrid(-1); return 0; }
        if (id == ID_ZOOM_IN) { ZoomGrid(1); return 0; }
        break;
    }

    case WM_NOTIFY:
    {
        NMHDR* nh = (NMHDR*)lp;
        if (nh->idFrom == ID_LIST)
        {
            if (nh->code == NM_DBLCLK) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_APPLY, 0), 0); return 0; }
            if (nh->code == NM_CUSTOMDRAW)
            {
                NMLVCUSTOMDRAW* cd = (NMLVCUSTOMDRAW*)lp;
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
                {
                    int item = (int)cd->nmcd.dwItemSpec;
                    bool cur = false;
                    if (item >= 0 && item < (int)g_view.size())
                        cur = _wcsicmp(g_lib[g_view[item]].path.c_str(), g_cfg.last.c_str()) == 0;
                    bool sel = (ListView_GetItemState(g_list, item, LVIS_SELECTED) & LVIS_SELECTED) != 0;
                    cd->clrText = cur ? TH().accent : TH().ink;
                    cd->clrTextBk = sel ? MixC(TH().bg, TH().accent, 12) : TH().bg;
                    return CDRF_NEWFONT;
                }
                return CDRF_DODEFAULT;
            }
            if (nh->code == LVN_ITEMCHANGED)
            {
                NMLISTVIEW* nv = (NMLISTVIEW*)lp;
                if ((nv->uNewState & LVIS_SELECTED) && !(nv->uOldState & LVIS_SELECTED))
                {
                    int i = SelectedLibIndex();
                    if (i >= 0)
                    {
                        // 换片：老图留作淡入的底，新图解码到位后交叉化开
                        if (_wcsicmp(g_heroPath.c_str(), g_lib[i].path.c_str()) != 0)
                        {
                            if (!g_heroPath.empty()) g_heroFadeFrom = g_heroPath;
                            g_heroPath = g_lib[i].path;
                            g_heroFadeT0 = GetTickCount64();
                            if (g_main) SetTimer(g_main, TIMER_ANIM, 16, nullptr);
                        }
                        RequestPaneThumb(g_lib[i].path);
                        EnsureStripVisible();
                        InvalidateRect(g_main, nullptr, FALSE);
                    }
                }
                return 0;
            }
            if (nh->code == LVN_KEYDOWN)
            {
                NMLVKEYDOWN* k = (NMLVKEYDOWN*)lp;
                if (k->wVKey == VK_DELETE) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_DEL, 0), 0); return 0; }
                if (k->wVKey == VK_SPACE) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_STAR, 0), 0); return 0; }
                if (k->wVKey == VK_RETURN) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_APPLY, 0), 0); return 0; }
                if (k->wVKey == VK_F11) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_FULL, 0), 0); return 0; }
                if (k->wVKey == VK_ESCAPE && g_fs) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_FULL, 0), 0); return 0; }
            }
        }
        break;
    }

    case WM_APP_THUMB:
        AcceptThumb((ThumbRes*)lp);
        return 0;

    case WM_APP + 3:              // 开机延迟到点，开始播
    {
        std::wstring* p = (std::wstring*)lp;
        if (p) { ApplyPath(*p, true); delete p; }
        return 0;
    }

    case WM_TRAYICON:
    {
        // NOTIFYICON_VERSION_4 下 lParam 是事件码、wParam 是图标坐标；v3 才是 WM_LBUTTONUP/WM_RBUTTONUP
        POINT pt = { GET_X_LPARAM(wp), GET_Y_LPARAM(wp) };
        // v4 协议下 lParam = MAKELPARAM(事件码, 图标ID)，高 16 位是图标 ID，必须取低字再比较
        unsigned ev = (unsigned)(lp & 0xFFFF);
        LogLine("tray event ev=0x%X lp=0x%X x=%ld y=%ld", ev, (unsigned)lp, pt.x, pt.y);
        // wParam 里的坐标是 shell 的坐标系（高 DPI 下与程序不一致，菜单会被摆到屏幕外），
        // 一律改用 GetCursorPos —— 它和 TrackPopupMenu 处于同一坐标系，天然对齐。
        // 注意：只认 WM_CONTEXTMENU / NIN_KEYSELECT。v4 下 WM_RBUTTONDOWN/UP 也会送来，
        // 如果再对 WM_RBUTTONUP 弹菜单，一次右键会弹出两层菜单，第二层把第一层挤掉，看上去就是"一闪而过"。
        if (ev == WM_CONTEXTMENU || ev == NIN_KEYSELECT) TrayMenu(pt, false);
        else if (ev == NIN_SELECT || ev == WM_LBUTTONUP || ev == WM_LBUTTONDBLCLK) ShowMain();
        return 0;
    }

    case WM_HOTKEY:
        if (wp == HOTKEY_ID)
        {
            if (IsWindowVisible(g_main)) { ShowWindow(g_main, SW_HIDE); g_inTray = true; }
            else ShowMain();
        }
        return 0;

    case WM_WTSSESSION_CHANGE:
        if (wp == WTS_SESSION_LOCK) g_winLocked = true;
        else if (wp == WTS_SESSION_UNLOCK) g_winLocked = false;
        return 0;

    case WM_POWERBROADCAST:
        if (wp == PBT_POWERSETTINGCHANGE)
        {
            POWERBROADCAST_SETTING* ps = (POWERBROADCAST_SETTING*)lp;
            static const GUID kDisplayState =
                { 0x6FE69556, 0x704A, 0x47A0, { 0x8F, 0x24, 0xC2, 0x8D, 0x93, 0x6F, 0xDA, 0x47 } };
            if (ps && IsEqualGUID(ps->PowerSetting, kDisplayState) && ps->DataLength >= 4)
                g_displayOff = (*(DWORD*)ps->Data == 0);
        }
        return TRUE;

    case WM_TIMER:
        if (wp == TIMER_TICK) Tick();
        else if (wp == TIMER_ANIM)
        {
            if (g_heroFadeT0 && GetTickCount64() - g_heroFadeT0 > 300)
            {
                KillTimer(h, TIMER_ANIM);
                g_heroFadeT0 = 0;
                g_heroFadeFrom.clear();
            }
            // 背景的模糊底图取自"当前选中项"，换一张整窗底色都跟着变。
            // 以前只失效 g_rcHero 那一块，网格模式下就表现为"一大块糊图卡在原地"，
            // 最小化再还原才消失。这里按整窗失效。
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_F11) { ToggleFullscreen(h); return 0; }
        if (wp == VK_ESCAPE && g_fs) { ToggleFullscreen(h); return 0; }
        // 网格里 Ctrl+A 全选、Esc 取消多选
        if (wp == 'A' && (GetKeyState(VK_CONTROL) & 0x8000) && g_viewMode)
        {
            g_multi.clear();
            for (int idx : g_view) g_multi.push_back(g_lib[idx].name);
            if (!g_multi.empty()) g_multiAnchor = g_multi.front();
            Layout();
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (wp == VK_ESCAPE && !g_multi.empty())
        {
            MultiClear();
            Layout();
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        if (wp == VK_DELETE) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_DEL, 0), 0); return 0; }
        if (wp == VK_SPACE) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_STAR, 0), 0); return 0; }
        if (wp == VK_RETURN) { SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_BTN_APPLY, 0), 0); return 0; }
        if (wp == VK_LEFT || wp == VK_RIGHT || wp == VK_UP || wp == VK_DOWN)
        {
            int r = StripSelRow();
            if (r < 0) r = 0;
            else if (g_viewMode)
            {
                // 网格里按行列走，跟看一张表一样
                if (wp == VK_RIGHT) r += 1;
                else if (wp == VK_LEFT) r -= 1;
                else if (wp == VK_DOWN) r += g_gridCols;
                else r -= g_gridCols;
            }
            else r += (wp == VK_RIGHT) ? 1 : -1;
            if (r >= 0 && r < (int)g_view.size())
            {
                SelectRow(r);
                EnsureStripVisible();
                if (g_viewMode) EnsureGridVisible(r);
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        }
        break;

    case WM_MOUSEWHEEL:
    {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(h, &pt);
        if (g_viewMode && PtInRect(&g_rcGrid, pt))
        {
            int d = GET_WHEEL_DELTA_WPARAM(wp);
            if (d != 0)
            {
                g_gridScrollY -= (d / WHEEL_DELTA) * D(72);
                int m = GridMaxScroll();
                if (g_gridScrollY > m) g_gridScrollY = m;
                if (g_gridScrollY < 0) g_gridScrollY = 0;
                g_gridHot = GridHitIndex(pt);
                // 必须整窗失效：卡片标题画在格子下沿之外、滚动条画在 g_rcGrid 右侧，
                // 只失效 g_rcGrid 会在这些位置留下上一帧的字影
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        }
        if (PtInRect(&g_rcBar, pt))
        {
            int d = GET_WHEEL_DELTA_WPARAM(wp);
            int adv = D(g_thumbW) + D(10);
            if (d != 0)
            {
                g_stripX += (d > 0 ? adv : -adv);
                ClampStrip();
                // 同理：缩略图条的高光/阴影会溢到 g_rcBar 之外
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        }
        return 0;
    }

    case WM_DROPFILES:
    {
        HDROP drop = (HDROP)wp;
        UINT n = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        std::vector<std::wstring> files;
        for (UINT i = 0; i < n; ++i)
        {
            wchar_t p[MAX_PATH] = {};
            if (DragQueryFileW(drop, i, p, MAX_PATH))
            {
                if (DirExists(p))
                {
                    WIN32_FIND_DATAW fd = {};
                    HANDLE fh = FindFirstFileW(PathJoin(p, L"*.*").c_str(), &fd);
                    if (fh != INVALID_HANDLE_VALUE)
                    {
                        do
                        {
                            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                            std::wstring full = PathJoin(p, fd.cFileName);
                            if (IsMediaFile(full)) files.push_back(full);
                        } while (FindNextFileW(fh, &fd));
                        FindClose(fh);
                    }
                }
                else files.push_back(p);
            }
        }
        DragFinish(drop);
        int added = ImportFiles(files, true);
        RebuildList();
        if (added > 0)
        {
            wchar_t b[64];
            swprintf(b, 64, L"已添加 %d 个壁纸", added);
            Toast(b, true);
        }
        else Toast(L"没有可用的视频或图片", false);
        return 0;
    }

    case WM_CLOSE:
        if (!g_quitting)
        {
            if (g_cfg.minToTray) { ShowWindow(h, SW_HIDE); g_inTray = true; }
            else
            {
                g_quitting = true;
                SendMessageW(h, WM_CLOSE, 0, 0);
            }
            return 0;
        }
        ClosePreview();
        g_wp.Stop();
        RestoreDesktopWallpaper();
        TrayRemove();
        DestroyWindow(h);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    if (m == g_taskbarMsg && g_taskbarMsg)
    {
        g_trayAdded = false;
        TrayAdd();
        if (!g_cfg.last.empty()) ApplyPath(g_cfg.last, true);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

// 创建
static void CreateFonts()
{
    g_dpi = (int)GetDpiForSystem();
    if (g_dpi <= 0) g_dpi = 96;
    auto mk = [](int px, int weight) -> HFONT {
        LOGFONTW lf = {};
        lf.lfHeight = -MulDiv(px, g_dpi, 96);
        lf.lfWeight = weight;
        lf.lfCharSet = DEFAULT_CHARSET;
        lf.lfQuality = CLEARTYPE_QUALITY;
        lstrcpyW(lf.lfFaceName, L"Microsoft YaHei UI");
        return CreateFontIndirectW(&lf);
    };
    g_fTitle = mk(16, FW_SEMIBOLD);
    g_fBody = mk(14, FW_NORMAL);
    g_fBold = mk(13, FW_SEMIBOLD);
    g_fSmall = mk(13, FW_NORMAL);
    g_fLogo = mk(17, FW_BOLD);
    g_fChip = mk(12, FW_NORMAL);
    g_fPaneName = mk(15, FW_SEMIBOLD);
    g_fHero = mk(22, FW_SEMIBOLD);
}

static bool CreateMainWindow(HINSTANCE inst, bool silent)
{
    SyncGridDims();
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainProc;
    wc.hInstance = inst;
    wc.hIcon = g_icon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = MainClassName();
    if (!RegisterClassExW(&wc)) return false;

    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int w = D(1140), h = D(772);
    int maxW = wa.right - wa.left - D(40), maxH = wa.bottom - wa.top - D(40);
    if (w > maxW) w = maxW;
    if (h > maxH) h = maxH;
    int x = wa.left + (wa.right - wa.left - w) / 2;
    int y = wa.top + (wa.bottom - wa.top - h) / 2;

    g_main = CreateWindowExW(WS_EX_ACCEPTFILES, MainClassName(),
                             (std::wstring(APP_NAME) + L"  v" + APP_VERSION).c_str(),
                             (WS_OVERLAPPEDWINDOW) | WS_CLIPCHILDREN,
                             x, y, w, h, nullptr, nullptr, inst, nullptr);
    if (!g_main) return false;

    g_imgList = ImageList_Create(D(g_thumbW), D(g_thumbH), ILC_COLOR32, 8, 16);
    g_list = CreateWindowExW(0, WC_LISTVIEWW, L"",
                             WS_CHILD | LVS_ICON | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                             0, 0, 0, 0, g_main, (HMENU)ID_LIST, inst, nullptr);
    SendMessageW(g_list, LVM_SETIMAGELIST, LVSIL_NORMAL, (LPARAM)g_imgList);
    SendMessageW(g_list, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
    ListView_SetBkColor(g_list, TH().bg);
    ListView_SetTextBkColor(g_list, TH().bg);
    ListView_SetTextColor(g_list, TH().ink);

    g_search = CreateWindowExW(0, L"EDIT", L"",
                               WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                               0, 0, 0, 0, g_main, (HMENU)ID_SEARCH, inst, nullptr);
    SendMessageW(g_search, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
    SendMessageW(g_search, EM_SETCUEBANNER, TRUE, (LPARAM)L"搜索壁纸");
    SendMessageW(g_search, EM_SETMARGINS, EC_LEFTMARGIN, MAKELONG(D(28), 0));   // 给放大镜让位

    // 类型 / 排序改成自绘按钮，不用 COMBOBOX 了：外面那圈 3D 边在 Win11 上很扎眼
    g_kindIdx = 0;
    g_kindText = kKindNames[0];
    if (g_cfg.sortMode < 0 || g_cfg.sortMode > 3) g_cfg.sortMode = 0;
    g_sortText = kSortNames[g_cfg.sortMode];

    Layout();
    ApplyCaptionTheme();      // 系统标题栏染成界面色，别挂一条白条在上面
    TrayAdd();
    RegisterHotKey(g_main, HOTKEY_ID, MOD_CONTROL | MOD_ALT, 'W');
    WTSRegisterSessionNotification(g_main, NOTIFY_FOR_THIS_SESSION);
    {
        static const GUID kDisplayState =
            { 0x6FE69556, 0x704A, 0x47A0, { 0x8F, 0x24, 0xC2, 0x8D, 0x93, 0x6F, 0xDA, 0x47 } };
        RegisterPowerSettingNotification(g_main, &kDisplayState, DEVICE_NOTIFY_WINDOW_HANDLE);
    }
    CfgSetDword(L"autostart", AutoStartOn() ? 1 : 0);
    SetTimer(g_main, TIMER_TICK, 400, nullptr);

    if (!silent || DebugInstance()) { ShowWindow(g_main, SW_SHOWNORMAL); UpdateWindow(g_main); }
    else g_inTray = true;

    if (!DebugInstance() && CfgDword(L"stopped", 0) == 0 && !g_cfg.last.empty() && FileExists(g_cfg.last))
    {
        if (g_cfg.bootDelay > 0)
        {
            std::wstring p = g_cfg.last;
            int delay = g_cfg.bootDelay;
            std::thread([p, delay]() {
                for (int i = 0; i < delay; ++i) Sleep(1000);
                PostMessageW(g_main, WM_APP + 3, 0, (LPARAM)new std::wstring(p));
            }).detach();
        }
        else ApplyPath(g_cfg.last, true);
    }
    return true;
}
