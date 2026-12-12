//  公共层：头文件、路径、配置、日志、小工具
#pragma once

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <windowsx.h>
#include <wingdi.h>          // QueryDisplayConfig / DISPLAYCONFIG_*（WIN32_LEAN_AND_MEAN 会把它排掉）
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <wtsapi32.h>

#include <mfapi.h>
#include <mfobjects.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <ksmedia.h>

#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <dcomp.h>
#include <dwmapi.h>
#include <wincodec.h>

#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstdarg>
#include <cwchar>
#include <cstring>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif

// 版本
// 版本号 vA.B.C.D：
//   A = 架构变更（内核/渲染管线换代）
//   B = 新增功能
//   C = 线上 bug 修复
//   D = 打包序号（每出一次安装包 +1）
#define APP_VERSION       L"2.3.8.5"
#define APP_VERSION_FILE  2,3,8,5
#define APP_NAME          L"VideoWall 动态壁纸"

// 路径
static std::wstring g_exeDir;      // exe 所在目录
static std::wstring g_wallDir;     // 壁纸库目录（exe 同级 wallpapers）

static std::wstring PathJoin(const std::wstring& a, const std::wstring& b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    std::wstring r = a;
    if (r.back() != L'\\' && r.back() != L'/') r += L'\\';
    r += b;
    return r;
}

static bool FileExists(const std::wstring& p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool DirExists(const std::wstring& p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring BaseName(const std::wstring& p)
{
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? p : p.substr(s + 1);
}

static std::wstring StripExt(const std::wstring& n)
{
    size_t d = n.find_last_of(L'.');
    return d == std::wstring::npos ? n : n.substr(0, d);
}

static std::wstring LowerExt(const std::wstring& p)
{
    std::wstring n = BaseName(p);
    size_t d = n.find_last_of(L'.');
    if (d == std::wstring::npos) return L"";
    std::wstring e = n.substr(d + 1);
    for (auto& c : e) c = (wchar_t)towlower(c);
    return e;
}

static bool IsImageExt(const std::wstring& e)
{
    return e == L"jpg" || e == L"jpeg" || e == L"png" || e == L"bmp" ||
           e == L"gif" || e == L"webp" || e == L"tif" || e == L"tiff";
}

static bool IsVideoExt(const std::wstring& e)
{
    return e == L"mp4" || e == L"mkv" || e == L"mov" || e == L"avi" ||
           e == L"wmv" || e == L"webm" || e == L"m4v";
}

static bool IsMediaFile(const std::wstring& p)
{
    std::wstring e = LowerExt(p);
    return IsImageExt(e) || IsVideoExt(e);
}

static std::wstring LowerStr(const std::wstring& s)
{
    std::wstring o = s;
    for (auto& c : o) c = (wchar_t)towlower(c);
    return o;
}

static void InitPaths()
{
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    g_exeDir = buf;
    size_t s = g_exeDir.find_last_of(L'\\');
    if (s != std::wstring::npos) g_exeDir = g_exeDir.substr(0, s);
    g_wallDir = PathJoin(g_exeDir, L"wallpapers");
    CreateDirectoryW(g_wallDir.c_str(), nullptr);
    CreateDirectoryW(PathJoin(g_exeDir, L"thumbs").c_str(), nullptr);
}

// 日志：默认关，set VW_LOG=1 才写盘
static void LogLine(const char* fmt, ...)
{
    static int enabled = -1;
    if (enabled < 0) enabled = GetEnvironmentVariableW(L"VW_LOG", nullptr, 0) > 0 ? 1 : 0;
    if (!enabled) return;

    static CRITICAL_SECTION cs;
    static bool inited = false;
    if (!inited) { InitializeCriticalSection(&cs); inited = true; }
    EnterCriticalSection(&cs);

    std::wstring p = PathJoin(g_exeDir, L"debug.log");
    WIN32_FILE_ATTRIBUTE_DATA fa = {};
    if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &fa) &&
        fa.nFileSizeHigh == 0 && fa.nFileSizeLow > 1024 * 1024)
        DeleteFileW(p.c_str());

    FILE* f = _wfopen(p.c_str(), L"a");
    if (f)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(f, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        char body[1024] = {};
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(body, sizeof(body) - 1, fmt, ap);
        va_end(ap);
        fputs(body, f);
        fputc('\n', f);
        fclose(f);
    }
    LeaveCriticalSection(&cs);
}

// 选显卡：本机第一块适配器可能是虚拟显示器（显存 0、没有解码硬件），
// 直接用默认适配器会让硬件解码静默退回软解，CPU 直接翻几倍。优先挑显存最大的那块。
static IDXGIAdapter1* PickAdapter()
{
    IDXGIFactory1* fac = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&fac)) || !fac) return nullptr;

    IDXGIAdapter1* best = nullptr;
    size_t bestMem = 0;
    IDXGIAdapter1* cur = nullptr;
    for (UINT i = 0; fac->EnumAdapters1(i, &cur) != DXGI_ERROR_NOT_FOUND; ++i)
    {
        DXGI_ADAPTER_DESC1 d = {};
        if (SUCCEEDED(cur->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        {
            size_t mem = (size_t)d.DedicatedVideoMemory;
            if (!best || mem > bestMem)
            {
                if (best) best->Release();
                best = cur;
                bestMem = mem;
                cur->AddRef();
            }
        }
        cur->Release();
        cur = nullptr;
    }
    fac->Release();
    if (best)
    {
        DXGI_ADAPTER_DESC1 d = {};
        if (SUCCEEDED(best->GetDesc1(&d)))
            LogLine("gpu pick: %ls vram=%u MB", d.Description, (UINT)(d.DedicatedVideoMemory / (1024 * 1024)));
    }
    return best;
}

// 配置（注册表 HKCU\Software\VideoWallOfficial）
static const wchar_t* kCfgRoot = L"Software\\VideoWallOfficial";

static bool CfgGetStr(const wchar_t* name, std::wstring& out)
{
    wchar_t buf[2048] = {};
    DWORD cb = sizeof(buf), type = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, kCfgRoot, name, RRF_RT_REG_SZ, &type, buf, &cb) != ERROR_SUCCESS)
        return false;
    out = buf;
    return true;
}

static std::wstring CfgStr(const wchar_t* name, const std::wstring& def = L"")
{
    std::wstring v;
    return CfgGetStr(name, v) ? v : def;
}

static DWORD CfgDword(const wchar_t* name, DWORD def)
{
    DWORD v = def, cb = sizeof(v), type = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, kCfgRoot, name, RRF_RT_REG_DWORD, &type, &v, &cb) != ERROR_SUCCESS)
        return def;
    return v;
}

static void CfgSetDword(const wchar_t* name, DWORD v)
{
    HKEY k = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kCfgRoot, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) == ERROR_SUCCESS)
    {
        RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
        RegCloseKey(k);
    }
}

static void CfgSetStr(const wchar_t* name, const std::wstring& v)
{
    HKEY k = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kCfgRoot, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) == ERROR_SUCCESS)
    {
        RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(k);
    }
}

// 文本绘制小工具
static void DrawTextEx2(HDC dc, HFONT font, COLORREF color, int x, int y, int w, int h,
                        const wchar_t* s, UINT fmt)
{
    if (!s) return;
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    RECT rc = { x, y, x + w, y + h };
    DrawTextW(dc, s, -1, &rc, fmt);
}

static std::wstring SizeText(ULONGLONG bytes)
{
    wchar_t b[64];
    double mb = (double)bytes / (1024.0 * 1024.0);
    if (mb >= 1024.0) swprintf(b, 64, L"%.2f GB", mb / 1024.0);
    else swprintf(b, 64, L"%.1f MB", mb);
    return b;
}

static void InitComCtl()
{
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);
}

static bool HasArg(const wchar_t* name)
{
    int n = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!args) return false;
    bool hit = false;
    for (int i = 0; i < n; ++i)
        if (_wcsicmp(args[i], name) == 0) { hit = true; break; }
    LocalFree(args);
    return hit;
}

// ---------- 抗锯齿圆角 / 圆 ----------// GDI 的 RoundRect/Ellipse 不做抗锯齿，圆角和圆边全是台阶（毛刺）。
// 这里按有符号距离场算每像素覆盖率，画进 32 位预乘画布，再 AlphaBlend 贴回去，
// 边缘平滑、半透明也准，不依赖 GDI+。
static double VWAARoundDist(double x, double y, double w, double h, double rad)
{
    double hx = w * 0.5, hy = h * 0.5;
    double dx = fabs(x - hx) - (hx - rad);
    double dy = fabs(y - hy) - (hy - rad);
    double qx = dx > 0 ? dx : 0.0;
    double qy = dy > 0 ? dy : 0.0;
    return sqrt(qx * qx + qy * qy) - rad;
}

template <class Fn>
static void VWAARaster(HDC dc, int w, int h, Fn fn, int ox, int oy)
{
    if (w <= 0 || h <= 0) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) { if (bmp) DeleteObject(bmp); return; }
    DWORD* px = (DWORD*)bits;
    HDC m = CreateCompatibleDC(dc);
    HGDIOBJ om = SelectObject(m, bmp);
    // 先把这块底色原样取回来，在内存里自己做 SrcOver 混合，再整块贴回。
    // 不用 AlphaBlend：往内存 DDB 上做半透明合成时它会把底色重采样糊掉（不透明层走快速路径看不出来）。
    BitBlt(m, 0, 0, w, h, dc, ox, oy, SRCCOPY);
    for (int y = 0; y < h; ++y)
    {
        DWORD* row = px + (size_t)y * w;
        for (int x = 0; x < w; ++x)
        {
            double cov = 0; COLORREF c = 0;
            if (!fn(x, y, cov, c) || cov <= 0) { row[x] |= 0xFF000000; continue; }
            if (cov > 1) cov = 1;
            int a = (int)(cov * 255.0 + 0.5);
            if (a <= 0) { row[x] |= 0xFF000000; continue; }
            DWORD d = row[x];
            int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
            int r = (GetRValue(c) * a + dr * (255 - a) + 127) / 255;
            int g = (GetGValue(c) * a + dg * (255 - a) + 127) / 255;
            int b = (GetBValue(c) * a + db * (255 - a) + 127) / 255;
            // alpha 必须写 255：这块内存后面还要被 SRCCOPY 搬上窗口，
            // 留 0 就等于把窗口戳成透明洞（合成时透出桌面，看着像一层灰雾）。
            row[x] = 0xFF000000 | ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
        }
    }
    int svd = SaveDC(dc);
    SetStretchBltMode(dc, COLORONCOLOR);
    BitBlt(dc, ox, oy, w, h, m, 0, 0, SRCCOPY);
    RestoreDC(dc, svd);
    SelectObject(m, om);
    DeleteDC(m);
    DeleteObject(bmp);
}

// 纯色圆角矩形（alpha 0..255）
static void AAFillRound(HDC dc, RECT r, int rad, COLORREF c, int alpha = 255)
{
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0 || alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    if (rad <= 0)
    {
        if (alpha >= 255) { HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b); return; }
    }
    double a0 = alpha / 255.0;
    VWAARaster(dc, w, h, [&](int x, int y, double& cov, COLORREF& col) -> bool {
        col = c;
        bool inX = (x >= rad && x <= w - rad);
        bool inY = (y >= rad && y <= h - rad);
        if (inX || inY) cov = 1.0;
        else cov = 0.5 - VWAARoundDist(x + 0.5, y + 0.5, w, h, rad);
        cov *= a0;
        return cov > 0;
    }, r.left, r.top);
}

// 横向渐变圆角矩形
static void AAFillRoundGradH(HDC dc, RECT r, int rad, COLORREF c1, COLORREF c2, int alpha = 255)
{
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0 || alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    int r1 = GetRValue(c1), g1 = GetGValue(c1), b1 = GetBValue(c1);
    int r2 = GetRValue(c2), g2 = GetGValue(c2), b2 = GetBValue(c2);
    double a0 = alpha / 255.0;
    int span = w > 1 ? w - 1 : 1;
    VWAARaster(dc, w, h, [&](int x, int y, double& cov, COLORREF& col) -> bool {
        int t = x * 255 / span;
        col = RGB(r1 + (r2 - r1) * t / 255, g1 + (g2 - g1) * t / 255, b1 + (b2 - b1) * t / 255);
        bool inX = (x >= rad && x <= w - rad);
        bool inY = (y >= rad && y <= h - rad);
        if (inX || inY) cov = 1.0;
        else cov = 0.5 - VWAARoundDist(x + 0.5, y + 0.5, w, h, rad);
        cov *= a0;
        return cov > 0;
    }, r.left, r.top);
}

// 贴着内边的 1px 描边（width 可调）
static void AAStrokeRound(HDC dc, RECT r, int rad, COLORREF c, int alpha = 255, int width = 1)
{
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0 || alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    if (width < 1) width = 1;
    double a0 = alpha / 255.0;
    VWAARaster(dc, w, h, [&](int x, int y, double& cov, COLORREF& col) -> bool {
        col = c;
        double din;
        bool inX = (x >= rad && x <= w - rad);
        bool inY = (y >= rad && y <= h - rad);
        if (inX) din = (y < h - y ? y : h - y);
        else if (inY) din = (x < w - x ? x : w - x);
        else din = -VWAARoundDist(x + 0.5, y + 0.5, w, h, rad);
        double lo = din + 0.5;
        double hi = din + 0.5 - width;
        if (lo < 0) lo = 0;
        if (lo > 1) lo = 1;
        if (hi < 0) hi = 0;
        if (hi > 1) hi = 1;
        cov = (lo - hi) * a0;
        return cov > 0;
    }, r.left, r.top);
}

// 圆（图标圆点、开关手柄、圆形按钮）
static void AAFillCircle(HDC dc, double cx, double cy, double rad, COLORREF c, int alpha = 255)
{
    if (rad <= 0 || alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    int x0 = (int)floor(cx - rad - 1), y0 = (int)floor(cy - rad - 1);
    int x1 = (int)ceil(cx + rad + 1), y1 = (int)ceil(cy + rad + 1);
    int w = x1 - x0, h = y1 - y0;
    double a0 = alpha / 255.0;
    VWAARaster(dc, w, h, [&](int x, int y, double& cov, COLORREF& col) -> bool {
        col = c;
        double dx = x + 0.5 + x0 - cx, dy = y + 0.5 + y0 - cy;
        cov = 0.5 + rad - sqrt(dx * dx + dy * dy);
        cov *= a0;
        return cov > 0;
    }, x0, y0);
}

// 抗锯齿直线（端点圆头的胶囊），图标里的小笔画用
static void AAStrokeLine(HDC dc, double x0, double y0, double x1, double y1, double width, COLORREF c, int alpha = 255)
{
    if (alpha <= 0 || width <= 0) return;
    if (alpha > 255) alpha = 255;
    double half = width * 0.5;
    int bx0 = (int)floor((x0 < x1 ? x0 : x1) - half - 1);
    int by0 = (int)floor((y0 < y1 ? y0 : y1) - half - 1);
    int bx1 = (int)ceil((x0 > x1 ? x0 : x1) + half + 1);
    int by1 = (int)ceil((y0 > y1 ? y0 : y1) + half + 1);
    int w = bx1 - bx0, h = by1 - by0;
    double vx = x1 - x0, vy = y1 - y0;
    double len2 = vx * vx + vy * vy;
    if (len2 <= 0.0001) { vx = 1; vy = 0; len2 = 1; }
    double a0 = alpha / 255.0;
    VWAARaster(dc, w, h, [&](int x, int y, double& cov, COLORREF& col) -> bool {
        col = c;
        double px = x + 0.5 + bx0, py = y + 0.5 + by0;
        double t = ((px - x0) * vx + (py - y0) * vy) / len2;
        if (t < 0) t = 0; else if (t > 1) t = 1;
        double dx = px - (x0 + vx * t), dy = py - (y0 + vy * t);
        cov = (0.5 + half - sqrt(dx * dx + dy * dy)) * a0;
        return cov > 0;
    }, bx0, by0);
}

