// 应用状态：配置项、壁纸库、多屏管理、暂停时机判断
#pragma once

// 配置
struct AppCfg
{
    std::wstring last;             // 当前壁纸（绝对路径）
    int  fill = 0;                 // 0 铺满 1 适应 2 拉伸
    int  speed = 100;              // 25..300 %
    int  fpsCap = 0;               // 0 不限 / 24 / 30 / 45 / 60
    int  look[4] = { 0, 0, 0, 0 }; // 亮度 对比度 饱和度 伽马（-50..50）

    // 轮换
    int  durMode = 0;              // 0 播完就换 / 1 播 N 秒就换 / 2 一直循环这条
    int  durSec = 30;
    int  imgSec = 60;              // 图片壁纸停留秒数，0 = 一直显示不换
    int  orderMode = 0;            // 0 顺序 / 1 随机
    bool starOnly = false;

    // 声音
    bool mute = true;
    int  volume = 100;

    // 场景
    bool autoPause = true;         // 全屏应用 / 游戏时暂停
    bool fullSlow = false;         // 全屏时降速而不是暂停
    bool powerSave = false;        // 电池供电时暂停
    bool nightPause = false;       // 23:00-07:00 暂停
    bool lockPause = false;
    bool sleepPause = false;
    bool autoFps = false;          // 高负载自动降到 30 帧

    // 系统
    int  bootDelay = 0;            // 开机自启后延迟 N 秒
    bool minToTray = true;
    bool hideIcons = false;
    int  theme = 0;
    int  light = 0;                // 0 深色玻璃 / 1 浅色玻璃

    // 多屏
    int  dirIndex = -1;            // -1 = 每块屏各放一份；>=0 = 只放这块屏

    // 界面
    int  gridIdx = 2;              // 图墙缩略图档位 0..4（小 → 超大）
    int  sortMode = 0;             // 图墙排序 0 名称 1 大小 2 最近添加 3 自定义顺序
    int  gridView = 0;             // 0 大图预览 / 1 网格墙（壁纸多的时候好找）
};

static AppCfg g_cfg;
static bool   g_envLight = false;   // 深浅由环境变量强制，别把测试值写回配置

// 主题色板
// 整个窗口是一块玻璃：选中的壁纸糊满背景，大图当主角，控制条悬浮。
// 底色有深/浅两套，主色四选一。设置窗口也用同一套，所以放在这层。
struct Theme
{
    COLORREF bg, card, ink, dim, accent, accent2, border;
};
static const Theme kThemes[4] = {
    { RGB(11,12,16), RGB(24,26,33), RGB(240,242,248), RGB(140,146,162), RGB(123, 92,255), RGB( 47,168,255), RGB(44,47,58) },  // 星云
    { RGB(11,12,16), RGB(24,26,33), RGB(240,242,248), RGB(140,146,162), RGB(  0,190,170), RGB(126,224, 74), RGB(44,47,58) },  // 极光
    { RGB(11,12,16), RGB(24,26,33), RGB(240,242,248), RGB(140,146,162), RGB(255, 77,141), RGB(255,154, 61), RGB(44,47,58) },  // 熔岩
    { RGB(11,12,16), RGB(24,26,33), RGB(240,242,248), RGB(140,146,162), RGB( 56,208,255), RGB( 95,123,255), RGB(44,47,58) },  // 冰川
};
// 浅色下同一条渐变要压深一档，白底上才不发飘
static const COLORREF kAccentLight[4][2] = {
    { RGB( 98, 68,232), RGB( 30,127,224) },
    { RGB(  0,160,136), RGB( 56,164, 54) },
    { RGB(226, 62,118), RGB(226,114, 36) },
    { RGB( 26,152,216), RGB( 62, 92,216) },
};

static Theme g_themeCur = kThemes[0];
static int   g_themeSig = -1;

static void BuildTheme()
{
    int i = (g_cfg.theme >= 0 && g_cfg.theme < 4) ? g_cfg.theme : 0;
    g_themeSig = (i << 1) | (g_cfg.light ? 1 : 0);
    if (g_cfg.light)
    {
        Theme t;
        t.bg      = RGB(246, 247, 250);
        t.card    = RGB(255, 255, 255);
        t.ink     = RGB( 20,  22,  28);
        t.dim     = RGB(112, 118, 132);
        t.accent  = kAccentLight[i][0];
        t.accent2 = kAccentLight[i][1];
        t.border  = RGB(210, 214, 222);
        g_themeCur = t;
    }
    else g_themeCur = kThemes[i];
}

// 深浅是运行时可切的，所以 TH() 每次顺手核对一遍签名，谁先用到都能自愈
static const Theme& TH()
{
    int i = (g_cfg.theme >= 0 && g_cfg.theme < 4) ? g_cfg.theme : 0;
    int sig = (i << 1) | (g_cfg.light ? 1 : 0);
    if (sig != g_themeSig) BuildTheme();
    return g_themeCur;
}
static bool LGT() { return g_cfg.light != 0; }
// 半透明"表面"：深色界面用白提亮，浅色界面用黑压暗；同一数值在浅色下淡一点
static COLORREF SurfC() { return LGT() ? RGB(0, 0, 0) : RGB(255, 255, 255); }
static int      SurfA(int a) { return LGT() ? (a * 3 / 5 + 2) : a; }

static const COLORREF kGreen = RGB(52, 199, 123);
static const COLORREF kAmber = RGB(240, 173, 78);
static const COLORREF kRed   = RGB(255, 96, 92);

static void LoadCfg()
{
    std::wstring s;
    if (CfgGetStr(L"last", s)) g_cfg.last = s;
    g_cfg.fill    = (int)CfgDword(L"fillmode", 0);
    g_cfg.speed   = (int)CfgDword(L"speed", 100);
    g_cfg.fpsCap  = (int)CfgDword(L"fpscap", 0);
    g_cfg.look[0] = (int)CfgDword(L"bright", 0);
    g_cfg.look[1] = (int)CfgDword(L"contrast", 0);
    g_cfg.look[2] = (int)CfgDword(L"sat", 0);
    g_cfg.look[3] = (int)CfgDword(L"gamma", 0);

    g_cfg.durMode   = (int)CfgDword(L"durmode", 0);
    g_cfg.durSec    = (int)CfgDword(L"dursec", 30);
    g_cfg.imgSec    = (int)CfgDword(L"imgsec", 60);
    g_cfg.orderMode = (int)CfgDword(L"ordermode", 0);
    g_cfg.starOnly  = CfgDword(L"staronly", 0) != 0;

    g_cfg.mute    = CfgDword(L"mute", 1) != 0;
    g_cfg.volume  = (int)CfgDword(L"volume", 100);

    g_cfg.autoPause  = CfgDword(L"autopause", 1) != 0;
    g_cfg.fullSlow   = CfgDword(L"fullslow", 0) != 0;
    g_cfg.powerSave  = CfgDword(L"powersave", 0) != 0;
    g_cfg.nightPause = CfgDword(L"nightpause", 0) != 0;
    g_cfg.lockPause  = CfgDword(L"lockpause", 0) != 0;
    g_cfg.sleepPause = CfgDword(L"sleeppause", 0) != 0;
    g_cfg.autoFps    = CfgDword(L"autofps", 0) != 0;

    g_cfg.bootDelay  = (int)CfgDword(L"bootdelay", 0);
    g_cfg.minToTray  = CfgDword(L"mintotray", 1) != 0;
    g_cfg.hideIcons  = CfgDword(L"hideicons", 0) != 0;
    g_cfg.theme      = (int)CfgDword(L"theme", 0);
    g_cfg.light      = (int)CfgDword(L"light", 0);
    g_cfg.gridView   = (int)CfgDword(L"gridview", 0);
    // 1.0.2.6 起主外观换成"画廊"（纸色 + 装裱）。只迁移一次：写过 galleryver 标记后
    // 用户在设置里选的主题就不再被覆盖。调试实例不迁移，免得污染真实配置。
    {
        wchar_t dbg[8] = {};
        bool isDbg = GetEnvironmentVariableW(L"VW_DEBUG_INSTANCE", dbg, 8) > 0;
        if (!isDbg && CfgDword(L"galleryver", 0) == 0)
        {
            g_cfg.theme = 0;
            CfgSetDword(L"galleryver", 1);
        }
    }
    // 调试：VW_THEME=0..3 强制指定主题，只影响当前进程，不写配置
    {
        wchar_t tb[8] = {};
        if (GetEnvironmentVariableW(L"VW_THEME", tb, 8) > 0) g_cfg.theme = _wtoi(tb);
    }
    // 调试：VW_LIGHT=0/1 强制深浅，不写回配置（免得测试值污染真实设置）
    {
        wchar_t lb[8] = {};
        if (GetEnvironmentVariableW(L"VW_LIGHT", lb, 8) > 0) { g_cfg.light = _wtoi(lb) ? 1 : 0; g_envLight = true; }
    }

    DWORD dir = CfgDword(L"dirindex", 0xFFFFFFFFu);
    g_cfg.dirIndex = (dir == 0xFFFFFFFFu) ? -1 : (int)dir;

    int gi = (int)CfgDword(L"grididx", 2);
    g_cfg.gridIdx = (gi < 0 || gi > 4) ? 2 : gi;
    int sm = (int)CfgDword(L"sortmode", 0);
    g_cfg.sortMode = (sm < 0 || sm > 3) ? 0 : sm;
}

// 壁纸库
struct LibItem
{
    std::wstring path;
    std::wstring name;
    ULONGLONG    size = 0;
    bool         image = false;
    bool         star = false;
};

static std::vector<LibItem> g_lib;
static std::vector<std::wstring> g_order;    // 播放顺序（文件名）
static std::vector<std::wstring> g_stars;    // 星标（文件名）
static std::vector<std::pair<int, std::wstring>> g_monPath;  // 每屏单独指定

static bool InList(const std::vector<std::wstring>& v, const std::wstring& name)
{
    for (auto& s : v) if (_wcsicmp(s.c_str(), name.c_str()) == 0) return true;
    return false;
}

static void ListAddUnique(std::vector<std::wstring>& v, const std::wstring& name, size_t cap = 0)
{
    if (InList(v, name)) return;
    v.push_back(name);
    if (cap && v.size() > cap) v.erase(v.begin());
}

static std::wstring JoinNames(const std::vector<std::wstring>& v)
{
    std::wstring s;
    for (auto& n : v) { s += n; s += L"\n"; }
    return s;
}

static std::vector<std::wstring> SplitNames(const std::wstring& s)
{
    std::vector<std::wstring> v;
    std::wstring cur;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == L'\n') { if (!cur.empty()) v.push_back(cur); cur.clear(); }
        else cur += s[i];
    }
    if (!cur.empty()) v.push_back(cur);
    return v;
}

static std::wstring MonVideoSave()
{
    std::wstring s;
    for (auto& p : g_monPath)
    {
        wchar_t buf[32];
        swprintf(buf, 32, L"%d=", p.first);
        s += buf;
        s += BaseName(p.second);
        s += L"\n";
    }
    return s;
}

static void MonVideoLoad(const std::wstring& s)
{
    g_monPath.clear();
    for (auto& line : SplitNames(s))
    {
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        int idx = _wtoi(line.substr(0, eq).c_str());
        std::wstring name = line.substr(eq + 1);
        g_monPath.push_back({ idx, name });
    }
}

static std::wstring MonPathOf(int monIndex)
{
    for (auto& p : g_monPath)
        if (p.first == monIndex) return PathJoin(g_wallDir, p.second);
    return L"";
}

static void SaveCfg()
{
    CfgSetStr(L"last", g_cfg.last);
    CfgSetDword(L"fillmode", (DWORD)g_cfg.fill);
    CfgSetDword(L"speed", (DWORD)g_cfg.speed);
    CfgSetDword(L"fpscap", (DWORD)g_cfg.fpsCap);
    CfgSetDword(L"bright", (DWORD)(int)g_cfg.look[0]);
    CfgSetDword(L"contrast", (DWORD)(int)g_cfg.look[1]);
    CfgSetDword(L"sat", (DWORD)(int)g_cfg.look[2]);
    CfgSetDword(L"gamma", (DWORD)(int)g_cfg.look[3]);
    CfgSetDword(L"durmode", (DWORD)g_cfg.durMode);
    CfgSetDword(L"dursec", (DWORD)g_cfg.durSec);
    CfgSetDword(L"imgsec", (DWORD)g_cfg.imgSec);
    CfgSetDword(L"ordermode", (DWORD)g_cfg.orderMode);
    CfgSetDword(L"staronly", g_cfg.starOnly ? 1 : 0);
    CfgSetDword(L"mute", g_cfg.mute ? 1 : 0);
    CfgSetDword(L"volume", (DWORD)g_cfg.volume);
    CfgSetDword(L"autopause", g_cfg.autoPause ? 1 : 0);
    CfgSetDword(L"fullslow", g_cfg.fullSlow ? 1 : 0);
    CfgSetDword(L"powersave", g_cfg.powerSave ? 1 : 0);
    CfgSetDword(L"nightpause", g_cfg.nightPause ? 1 : 0);
    CfgSetDword(L"lockpause", g_cfg.lockPause ? 1 : 0);
    CfgSetDword(L"sleeppause", g_cfg.sleepPause ? 1 : 0);
    CfgSetDword(L"autofps", g_cfg.autoFps ? 1 : 0);
    CfgSetDword(L"bootdelay", (DWORD)g_cfg.bootDelay);
    CfgSetDword(L"mintotray", g_cfg.minToTray ? 1 : 0);
    CfgSetDword(L"hideicons", g_cfg.hideIcons ? 1 : 0);
    CfgSetDword(L"theme", (DWORD)g_cfg.theme);
    if (!g_envLight) CfgSetDword(L"light", (DWORD)g_cfg.light);
    CfgSetDword(L"dirindex", g_cfg.dirIndex < 0 ? 0xFFFFFFFFu : (DWORD)g_cfg.dirIndex);
    CfgSetDword(L"grididx", (DWORD)g_cfg.gridIdx);
    CfgSetDword(L"sortmode", (DWORD)g_cfg.sortMode);
    CfgSetDword(L"gridview", (DWORD)g_cfg.gridView);
    CfgSetStr(L"monvideo", MonVideoSave());
    CfgSetStr(L"order", JoinNames(g_order));
    CfgSetStr(L"stars", JoinNames(g_stars));
}

static void ScanLibrary()
{
    g_lib.clear();
    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(PathJoin(g_wallDir, L"*.*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring ext = LowerExt(fd.cFileName);
            if (!IsVideoExt(ext) && !IsImageExt(ext)) continue;
            LibItem it;
            it.path = PathJoin(g_wallDir, fd.cFileName);
            it.name = fd.cFileName;
            it.size = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            it.image = IsImageExt(ext);
            it.star = InList(g_stars, it.name);
            g_lib.push_back(it);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::sort(g_lib.begin(), g_lib.end(), [](const LibItem& a, const LibItem& b) {
        return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
    });
}

static LibItem* FindLib(const std::wstring& path)
{
    for (auto& it : g_lib)
        if (_wcsicmp(it.path.c_str(), path.c_str()) == 0) return &it;
    return nullptr;
}

// 多屏
static std::vector<RECT> g_mons;
static std::vector<std::wstring> g_monName;

static BOOL CALLBACK MonProc(HMONITOR, HDC, LPRECT r, LPARAM)
{
    g_mons.push_back(*r);
    return TRUE;
}

static void RebuildMonNames()
{
    g_monName.clear();
    for (size_t i = 0; i < g_mons.size(); ++i)
    {
        wchar_t b[64];
        swprintf(b, 64, L"显示器 %d (%dx%d)", (int)i + 1,
                 g_mons[i].right - g_mons[i].left, g_mons[i].bottom - g_mons[i].top);
        g_monName.push_back(b);
    }
}

// 用「活动显示路径」当判据，把仍占着桌面区域、但已经没有输出的屏剔掉。
// 只在能和枚举结果一一对上时才动手，对不上就原样保留，宁可多列也不乱删。
static void RemoveOfflineMonitors()
{
    UINT32 pc = 0, mc = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pc, &mc) != ERROR_SUCCESS) return;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(pc);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(mc);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pc, paths.data(), &mc, modes.data(), nullptr) != ERROR_SUCCESS) return;
    if (pc == 0 || pc >= g_mons.size()) return;

    std::vector<RECT> act;
    for (UINT32 i = 0; i < pc; ++i)
    {
        UINT32 mi = paths[i].sourceInfo.modeInfoIdx;
        if (mi >= mc) continue;
        if (modes[mi].infoType != DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE) continue;
        LONG x = (LONG)modes[mi].sourceMode.position.x;
        LONG y = (LONG)modes[mi].sourceMode.position.y;
        RECT r = { x, y, x + (LONG)modes[mi].sourceMode.width, y + (LONG)modes[mi].sourceMode.height };
        bool dup = false;
        for (auto& a : act)
            if (a.left == r.left && a.top == r.top && a.right == r.right && a.bottom == r.bottom) { dup = true; break; }
        if (!dup) act.push_back(r);
    }
    if (act.empty() || act.size() >= g_mons.size()) return;

    std::vector<RECT> keep;
    for (auto& m : g_mons)
    {
        for (auto& a : act)
            if (a.left == m.left && a.top == m.top &&
                a.right - a.left == m.right - m.left && a.bottom - a.top == m.bottom - m.top)
            { keep.push_back(m); break; }
    }
    if (keep.size() != act.size()) return;      // 对不齐，不动
    if (keep.size() != g_mons.size())
    {
        LogLine("offline monitors dropped: %d -> %d", (int)g_mons.size(), (int)keep.size());
        g_mons = keep;
        RebuildMonNames();
    }
}

static void EnumerateMons()
{
    g_mons.clear();
    EnumDisplayMonitors(nullptr, nullptr, MonProc, 0);
    std::sort(g_mons.begin(), g_mons.end(), [](const RECT& a, const RECT& b) {
        return a.left < b.left || (a.left == b.left && a.top < b.top);
    });
    RebuildMonNames();
    RemoveOfflineMonitors();      // 已拔掉/断开的屏不列进列表，也不给它铺壁纸
    RebuildMonNames();
}

// 多屏壁纸管理
static std::atomic<int> g_bgDestroy{ 0 };     // 后台还在拆的旧引擎数，退出前要等它归零

class WallpaperManager
{
public:
    ~WallpaperManager() { Stop(); }

    bool AnyRunning() const
    {
        for (auto& e : engines_) if (e && e->Running()) return true;
        return false;
    }
    bool AnyEnded() const
    {
        for (auto& e : engines_) if (e && e->Ended()) return true;
        return false;
    }
    bool Ready() const
    {
        for (auto& e : engines_) if (e && e->Ready()) return true;
        return false;
    }

    // 应用一条壁纸：按 dirIndex / 每屏指定决定铺哪几块屏
    bool Apply(const std::wstring& path, const AppCfg& cfg, bool preview = false)
    {
        if (preview)
        {
            Stop();
            engines_.clear();
            engines_.emplace_back(new WallpaperEngine());
            EngineCfg ec;
            ec.path = path;
            ec.fill = cfg.fill;
            ec.speed = cfg.speed;
            ec.fpsCap = cfg.fpsCap;
            memcpy(ec.look, cfg.look, sizeof(ec.look));
            ec.loop = true;
            ec.preview = true;
            ec.audio = false;
            ec.mon = g_mons.empty() ? RECT{ 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) } : g_mons[0];
            return engines_.back()->Apply(ec);
        }

        // 旧引擎先「退休」不销毁：新引擎在上面贴着，等新画面出来再收旧窗口，
        // 中间这段桌面一直有画面，不会黑。上一轮还没收完的丢后台销毁，不占 UI 线程。
        if (!retiring_.empty()) ReleaseAsync(std::move(retiring_));
        retiring_.swap(engines_);
        g_lwHandover = true;                 // 交接期间不许做 z 序维护
        readyAt_ = 0;
        retireAt_ = GetTickCount64();

        EnumerateMons();
        bool any = false;
        engines_.resize(g_mons.size());
        for (size_t i = 0; i < g_mons.size(); ++i)
        {
            if (cfg.dirIndex >= 0 && cfg.dirIndex != (int)i)
            {
                engines_[i].reset();
                continue;
            }
            std::wstring p = MonPathOf((int)i);
            if (p.empty() || !FileExists(p)) p = path;

            EngineCfg ec;
            ec.path = p;
            ec.fill = cfg.fill;
            ec.speed = cfg.speed;
            ec.fpsCap = cfg.fpsCap;
            memcpy(ec.look, cfg.look, sizeof(ec.look));
            // 0 播完就换下一条 -> 不循环；1 播 N 秒就换 / 2 一直循环 -> 必须循环，
            // 否则短片（比如 15 秒的）播一遍就停成一张静态图，看起来像"自动暂停"
            ec.loop = (cfg.durMode != 0);
            ec.audio = !cfg.mute;
            ec.volume = cfg.volume;
            ec.mon = g_mons[i];
            engines_[i].reset(new WallpaperEngine());
            if (engines_[i]->Apply(ec)) { any = true; }
            else engines_[i].reset();
        }
        return any;
    }

    void Stop()
    {
        g_lwHandover = false;
        for (auto& e : engines_)
            if (e) { e->Stop(); e.reset(); }
        engines_.clear();
        for (auto& e : retiring_)
            if (e) { e->Stop(); e.reset(); }
        retiring_.clear();
        WaitBgDestroy(3000);      // 后台销毁还在拆窗口的话，退出前等它收干净
    }

    void PushFill(int fill)
    {
        for (auto& e : engines_) if (e) e->SetFill(fill);
    }
    void PushSpeed(int speed)
    {
        for (auto& e : engines_) if (e) e->SetSpeed(speed);
    }
    void PushFps(int cap)
    {
        for (auto& e : engines_) if (e) e->SetFpsCap(cap);
    }
    void PushLook(int b, int c, int s, int g)
    {
        for (auto& e : engines_) if (e) e->SetLook(b, c, s, g);
    }
    void PushLoop(bool loop)
    {
        for (auto& e : engines_) if (e) e->SetLoop(loop);
    }
    void PushAudio(bool on, int vol)
    {
        for (auto& e : engines_) if (e) e->SetAudio(on, vol);
    }
    void SetPaused(bool p)
    {
        for (auto& e : engines_) if (e) e->SetPaused(p);
    }
    int  Count() const { return (int)engines_.size(); }
    WallpaperEngine* First() const { return engines_.empty() ? nullptr : engines_[0].get(); }

    // 交接收尾：新引擎出画面后把旧引擎收掉。切换壁纸时旧画面一直留在屏幕上，
    // 新画面贴上来之前不会露出桌面，也就不会黑一下。
    // 注意：这里绝对不能在旧引擎出画面后把它按暂停 —— 暂停 = 画面冻在最后一帧，
    // 用户看到的就是「切换前那张壁纸突然掉帧/卡住」。旧引擎要一直播到自己被销毁，
    // 它不掉帧靠的是新引擎线程降了一档优先级（见 WallpaperEngine::Run）。
    void Reap()
    {
        if (retiring_.empty()) return;
        bool ready = true;
        for (auto& e : engines_) if (e && !e->Ready()) { ready = false; break; }

        if (!ready)
        {
            // 新引擎还没出画面：旧画面继续播。等太久就当新引擎起不来，硬收
            if (GetTickCount64() >= retireAt_ + 8000)
            {
                ReleaseAsync(std::move(retiring_));
                g_lwHandover = false;
            }
            return;
        }

        // 新画面已经在淡入：等淡入走完再多留 1.2 秒才拆旧窗口，
        // 否则淡到一半下面那层突然消失，会露出静态桌面闪一下
        if (readyAt_ == 0) readyAt_ = GetTickCount64();
        if (GetTickCount64() >= readyAt_ + 1500)
        {
            ReleaseAsync(std::move(retiring_));
            g_lwHandover = false;
        }
    }

private:
    // 旧引擎销毁放到后台线程，UI 线程只管把所有权交出去
    static void ReleaseAsync(std::vector<std::unique_ptr<WallpaperEngine>> v)
    {
        if (v.empty()) return;
        ++g_bgDestroy;
        std::thread([list = std::move(v)]() mutable {
            for (auto& e : list) if (e) e->Stop();
            list.clear();
            --g_bgDestroy;
        }).detach();
    }

    static void WaitBgDestroy(int ms)
    {
        for (int waited = 0; g_bgDestroy.load() > 0 && waited < ms; waited += 10) Sleep(10);
    }

    std::vector<std::unique_ptr<WallpaperEngine>> engines_;
    std::vector<std::unique_ptr<WallpaperEngine>> retiring_;   // 正在交接、还没销毁的旧引擎
    ULONGLONG retireAt_ = 0;      // 本次交接的起点（超时兜底用）
    ULONGLONG readyAt_ = 0;       // 新画面出现的时刻，之后 1.5s 才拆旧窗口
};

static WallpaperManager g_wp;

// 播放池（顺序 / 随机 / 只播星标）
static std::vector<std::wstring> BuildPool()
{
    std::vector<std::wstring> pool;
    // 先按播放顺序表挑；表里没有的补在后面（新加进来的也能被轮到）
    for (auto& name : g_order)
    {
        std::wstring p = PathJoin(g_wallDir, name);
        if (!FileExists(p)) continue;
        if (g_cfg.starOnly)
        {
            LibItem* it = FindLib(p);
            if (!it || !it->star) continue;
        }
        pool.push_back(p);
    }
    for (auto& it : g_lib)
    {
        if (InList(g_order, it.name)) continue;
        if (g_cfg.starOnly && !it.star) continue;
        pool.push_back(it.path);
    }
    return pool;
}

static std::wstring NextWallpaper(const std::wstring& cur)
{
    auto pool = BuildPool();
    if (pool.empty()) return L"";
    if (pool.size() == 1) return pool[0];

    if (g_cfg.orderMode == 1)          // 随机：避开当前这条
    {
        for (int i = 0; i < 8; ++i)
        {
            int k = rand() % (int)pool.size();
            if (_wcsicmp(pool[k].c_str(), cur.c_str()) != 0) return pool[k];
        }
        return pool[0];
    }
    size_t idx = 0;
    for (size_t i = 0; i < pool.size(); ++i)
        if (_wcsicmp(pool[i].c_str(), cur.c_str()) == 0) { idx = i; break; }
    return pool[(idx + 1) % pool.size()];
}

// 暂停原因
static bool  g_winLocked = false;
static bool  g_displayOff = false;
static std::wstring g_pauseWhy;

static bool NightNow()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    return st.wHour >= 23 || st.wHour < 7;
}

static int g_fsWhy = 0;   // 全屏判定的退出点，只给 VW_DIAG 诊断日志用
static bool FullscreenAppForeground()
{
    // 前台窗口铺满它所在的那块屏，且不是桌面/任务栏，就当全屏应用。
    // 两个坑必须同时躲掉，否则「最大化」的窗口会被当成全屏，壁纸就会莫名其妙自动暂停：
    //   1) 普通最大化窗口带标题栏（WS_CAPTION），那是普通窗口，不是全屏；
    //   2) DWM 隐形边框让最大化窗口的 GetWindowRect 比屏幕每边多出 8~9px，只按「盖住屏幕」判断一定误判。
    HWND fg = GetForegroundWindow();
    if (!fg || IsIconic(fg)) { g_fsWhy = 1; return false; }
    wchar_t cls[64] = {};
    GetClassNameW(fg, cls, 64);
    if (lstrcmpW(cls, L"Progman") == 0 || lstrcmpW(cls, L"WorkerW") == 0 ||
        lstrcmpW(cls, L"Shell_TrayWnd") == 0 || lstrcmpW(cls, L"VideoWallMain") == 0)
    { g_fsWhy = 2; return false; }
    if (IsZoomed(fg) && (GetWindowLongW(fg, GWL_STYLE) & WS_CAPTION))
    { g_fsWhy = 3; return false; }                       // 带标题栏的最大化窗口
    RECT r = {};
    if (!GetWindowRect(fg, &r)) { g_fsWhy = 4; return false; }
    if (r.right - r.left < 240 || r.bottom - r.top < 160) { g_fsWhy = 5; return false; }
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);      // 不填 cbSize 的话 GetMonitorInfoW 直接返回失败，全屏判定永远为假
    HMONITOR mon = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
    if (!GetMonitorInfoW(mon, &mi)) { g_fsWhy = 6; return false; }
    // 必须盖住整块屏
    if (r.left > mi.rcMonitor.left || r.top > mi.rcMonitor.top ||
        r.right < mi.rcMonitor.right || r.bottom < mi.rcMonitor.bottom)
    { g_fsWhy = 7; return false; }
    // 溢出超过 6px 只是窗口边框，不是真全屏（真全屏 / 无边框全屏基本严丝合缝）
    const int kSlop = 6;
    if (mi.rcMonitor.left - r.left > kSlop || mi.rcMonitor.top - r.top > kSlop ||
        r.right - mi.rcMonitor.right > kSlop || r.bottom - mi.rcMonitor.bottom > kSlop)
    { g_fsWhy = 8; return false; }
    g_fsWhy = 100;
    return true;
}

// 返回是否需要暂停，并给出原因
static bool ShouldPause(std::wstring& why)
{
    if (g_cfg.lockPause && g_winLocked) { why = L"锁屏暂停"; return true; }
    if (g_cfg.sleepPause && g_displayOff) { why = L"显示器休眠暂停"; return true; }
    if (g_cfg.nightPause && NightNow()) { why = L"夜间时段暂停"; return true; }
    if (g_cfg.powerSave)
    {
        SYSTEM_POWER_STATUS ps = {};
        if (GetSystemPowerStatus(&ps) && ps.ACLineStatus == 0)
        {
            why = L"电池供电暂停";
            return true;
        }
    }
    if (g_cfg.autoPause && !g_cfg.fullSlow && FullscreenAppForeground())
    {
        why = L"全屏应用暂停";
        return true;
    }
    return false;
}

// 暂停原因的 ASCII 代号：LogLine 是窄字符 printf，中文在 C locale 下转换失败会把整行截断，
// 所以日志里写代号，界面上仍然显示中文
static const char* PauseWhyAscii(const std::wstring& w)
{
    if (w == L"锁屏暂停") return "lock";
    if (w == L"显示器休眠暂停") return "display-off";
    if (w == L"夜间时段暂停") return "night";
    if (w == L"电池供电暂停") return "battery";
    if (w == L"全屏应用暂停") return "fullscreen";
    if (w == L"手动暂停") return "manual";
    if (w == L"正在预览") return "preview";
    return "unknown";
}
// 诊断：仅当环境变量 VW_DIAG=1 时，每 2 秒把全屏判定的每一步打进 debug.log。
// 用途是自动化测试时回答"前台明明是全屏窗口，为什么没触发暂停"。
static void DiagFullscreen()
{
    wchar_t on[8] = {};
    if (GetEnvironmentVariableW(L"VW_DIAG", on, 8) == 0) return;
    static ULONGLONG last = 0;
    ULONGLONG now = GetTickCount64();
    if (now - last < 2000) return;
    last = now;

    HWND fg = GetForegroundWindow();
    wchar_t cls[64] = {};
    RECT r = {};
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);      // 不填 cbSize 的话 GetMonitorInfoW 直接返回失败，全屏判定永远为假
    mi.cbSize = sizeof(mi);
    int st = 0;
    if (fg)
    {
        GetClassNameW(fg, cls, 64);
        GetWindowRect(fg, &r);
        GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi);
        st = (int)GetWindowLongW(fg, GWL_STYLE);
    }
    LogLine("diag fg=%p cls=%ls rect=%d,%d,%d,%d mon=%d,%d,%d,%d zoom=%d cap=%d ap=%d fslow=%d fs=%d why=%d",
            (void*)fg, cls, (int)r.left, (int)r.top, (int)r.right, (int)r.bottom,
            (int)mi.rcMonitor.left, (int)mi.rcMonitor.top, (int)mi.rcMonitor.right, (int)mi.rcMonitor.bottom,
            fg ? (int)IsZoomed(fg) : 0, (st & WS_CAPTION) ? 1 : 0,
            g_cfg.autoPause ? 1 : 0, g_cfg.fullSlow ? 1 : 0,
            FullscreenAppForeground() ? 1 : 0, g_fsWhy);
}

// 简易 CPU 占用采样（0-100）
static int SampleCpuPercent()
{
    static ULONGLONG lastIdle = 0, lastKernel = 0, lastUser = 0;
    FILETIME idle, kern, user;
    if (!GetSystemTimes(&idle, &kern, &user)) return 0;
    ULONGLONG i = ((ULONGLONG)idle.dwHighDateTime << 32) | idle.dwLowDateTime;
    ULONGLONG k = ((ULONGLONG)kern.dwHighDateTime << 32) | kern.dwLowDateTime;
    ULONGLONG u = ((ULONGLONG)user.dwHighDateTime << 32) | user.dwLowDateTime;
    ULONGLONG di = i - lastIdle, dk = k - lastKernel, du = u - lastUser;
    lastIdle = i; lastKernel = k; lastUser = u;
    ULONGLONG total = dk + du;
    if (total == 0) return 0;
    int pct = (int)(100 - (di * 100 / total));
    return pct < 0 ? 0 : (pct > 100 ? 100 : pct);
}
