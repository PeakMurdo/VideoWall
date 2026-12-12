# VideoWall Windows 端自动化冒烟测试
# 用法：
#   pwsh -NoProfile -File .\tests\smoke-test.ps1 [-AppDir <安装目录>] [-Report <报告路径>] [-WaitUnlockSec 600]
# 判定手段：注册表配置 + 重启进程 + 造窗口 + 读 debug.log + 桌面截图差分。
# 不依赖鼠标坐标点击，可反复跑；改动过的配置项在结束时还原。
# 注意：锁屏状态下壁纸会被"全屏应用"规则暂停，脚本会先等解锁，并且在运行期间阻止显示器休眠。

param(
    [string]$AppDir = (Join-Path $env:LOCALAPPDATA 'Programs\VideoWall'),
    [string]$Report = '',
    [int]$WaitUnlockSec = 300,
    [switch]$Skip8K
)

$ErrorActionPreference = 'Stop'
$exe   = Join-Path $AppDir 'VideoWall.exe'
$log   = Join-Path $AppDir 'debug.log'
$here  = Split-Path -Parent $MyInvocation.MyCommand.Path
$probe = Join-Path $here 'winprobe.ps1'
$key   = 'HKCU:\Software\VideoWallOfficial'

if (-not $Report) { $Report = Join-Path $here ('report-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.md') }

Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type -TypeDefinition @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public class VWTest {
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    // 阻止显示器休眠：ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED
    [DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint f);

    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);

    public static string ForegroundClass() {
        var h = GetForegroundWindow();
        var sb = new StringBuilder(256);
        GetClassNameW(h, sb, 256);
        return sb.ToString();
    }
    public static bool LockAppRunning() {
        bool found = false;
        EnumWindows((h, l) => {
            uint pid; GetWindowThreadProcessId(h, out pid);
            try {
                if (System.Diagnostics.Process.GetProcessById((int)pid).ProcessName.Equals("LockApp",
                        StringComparison.OrdinalIgnoreCase)) { found = true; return false; }
            } catch { }
            return true;
        }, IntPtr.Zero);
        return found;
    }
}

// 最小化所有顶层窗口 -> 拍桌面 -> 还原。比 Shell 的"显示桌面"可靠。
public class Desk {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);

    static System.Collections.Generic.List<IntPtr> hidden = new System.Collections.Generic.List<IntPtr>();

    public static int HideAll() {
        hidden.Clear();
        EnumWindows((h, l) => {
            if (!IsWindowVisible(h) || IsIconic(h)) return true;
            var sb = new StringBuilder(128);
            GetClassNameW(h, sb, 128);
            string c = sb.ToString();
            if (c == "Progman" || c == "WorkerW" || c == "Shell_TrayWnd" || c == "Shell_SecondaryTrayWnd") return true;
            uint pid; GetWindowThreadProcessId(h, out pid);
            string pn = "";
            try { pn = System.Diagnostics.Process.GetProcessById((int)pid).ProcessName; } catch { }
            if (pn.Equals("VideoWall", StringComparison.OrdinalIgnoreCase)) return true;
            if (ShowWindow(h, 6)) hidden.Add(h);          // 6 = SW_MINIMIZE
            return true;
        }, IntPtr.Zero);
        return hidden.Count;
    }
    public static void RestoreAll() {
        foreach (var h in hidden) if (IsWindow(h)) ShowWindow(h, 9);   // 9 = SW_RESTORE
        hidden.Clear();
    }
}
'@
[VWTest]::SetProcessDPIAware() | Out-Null

$results = New-Object System.Collections.ArrayList
function Add-Result([string]$name, [string]$status, [string]$detail) {
    $null = $results.Add([pscustomobject]@{ Name = $name; Status = $status; Detail = $detail })
    $tag = switch ($status) { 'PASS' { '[PASS]' } 'FAIL' { '[FAIL]' } 'WARN' { '[WARN]' } default { '[SKIP]' } }
    Write-Host ("{0} {1} - {2}" -f $tag, $name, $detail)
}

# ---------- 进程 / 日志 ----------
function Stop-App {
    Get-Process VideoWall -ErrorAction SilentlyContinue | Stop-Process -Force
    Start-Sleep -Milliseconds 1200
}
function Start-App {
    Stop-App
    $env:VW_LOG = '1'
    Start-Process -FilePath $exe -ArgumentList '-silent' -WorkingDirectory $AppDir | Out-Null
    Start-Sleep -Seconds 6
}
# 先取日志位置再启动，避免把启动阶段的行漏在标记之前
function Start-AppMarked {
    $m = Get-LogMark
    Start-App
    return $m
}
function Get-LogMark { if (Test-Path $log) { (Get-Content $log).Count } else { 0 } }
function Get-NewLines([int]$mark) {
    if (-not (Test-Path $log)) { return @() }
    Get-Content $log | Select-Object -Skip $mark
}
function Wait-Log([int]$mark, [string]$pattern, [int]$timeoutSec = 20) {
    $deadline = (Get-Date).AddSeconds($timeoutSec)
    while ((Get-Date) -lt $deadline) {
        $hit = Get-NewLines $mark | Select-String -Pattern $pattern | Select-Object -First 1
        if ($hit) { return $hit.Line }
        Start-Sleep -Milliseconds 400
    }
    return $null
}

# ---------- 屏幕 ----------
function Get-Shot([string]$path) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.X, $b.Y, 0, 0, $bmp.Size)
    $g.Dispose()
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}
function Measure-ScreenMotion([int]$gapMs = 700) {
    # 不依赖 Shell 的"显示桌面"（子进程里不一定生效），直接把所有顶层窗口最小化，拍完再还原
    $null = [Desk]::HideAll()
    Start-Sleep -Milliseconds 1200
    $f1 = Join-Path $env:TEMP ('vw_t1_' + [guid]::NewGuid().ToString('N') + '.png')
    $f2 = Join-Path $env:TEMP ('vw_t2_' + [guid]::NewGuid().ToString('N') + '.png')
    Get-Shot $f1; Start-Sleep -Milliseconds $gapMs; Get-Shot $f2
    $a = [System.Drawing.Bitmap]::FromFile($f1)
    $c = [System.Drawing.Bitmap]::FromFile($f2)
    $diff = 0; $tot = 0
    for ($y = 0; $y -lt $a.Height; $y += 4) {
        for ($x = 0; $x -lt $a.Width; $x += 4) {
            $tot++
            if ($a.GetPixel($x, $y).ToArgb() -ne $c.GetPixel($x, $y).ToArgb()) { $diff++ }
        }
    }
    $a.Dispose(); $c.Dispose()
    Remove-Item $f1, $f2 -Force -ErrorAction SilentlyContinue
    $null = [Desk]::RestoreAll()
    Start-Sleep -Milliseconds 600
    if ($tot -eq 0) { return 0 }
    return [math]::Round($diff / $tot, 4)
}
function Invoke-Probe([string]$mode, [int]$seconds) {
    Start-Process pwsh -ArgumentList '-NoProfile', '-STA', '-File', $probe, '-Mode', $mode, '-Seconds', $seconds -PassThru
}
function Test-Locked {
    if (Get-Process LockApp -ErrorAction SilentlyContinue) { return $true }
    if ([VWTest]::LockAppRunning()) { return $true }
    $cls = [VWTest]::ForegroundClass()
    return ($cls -eq 'Windows.UI.Core.CoreWindow')
}

# ---------- 运行 ----------
[VWTest]::SetThreadExecutionState([uint32]2147483651) | Out-Null   # 测试期间别让屏幕睡过去

$orig = Get-ItemProperty $key
$snap = @{ last = $orig.last; durmode = $orig.durmode; dursec = $orig.dursec }
$shortVideo = Join-Path $AppDir 'wallpapers\gugugaga-x-doro-4k-live.mp4'

try {
    # 锁屏会让壁纸停在"全屏应用暂停"，视觉类用例没法测，先等解锁
    if (Test-Locked) {
        Write-Host "屏幕锁着，等待解锁（最多 $WaitUnlockSec 秒）..."
        $deadline = (Get-Date).AddSeconds($WaitUnlockSec)
        while ((Get-Date) -lt $deadline -and (Test-Locked)) { Start-Sleep -Seconds 3 }
    }
    $locked = Test-Locked
    if ($locked) {
        Add-Result '前置条件：桌面已解锁' 'SKIP' '屏幕仍处于锁屏，视觉类用例全部跳过'
        throw 'locked'
    }
    Add-Result '前置条件：桌面已解锁' 'PASS' '可以观察桌面画面'

    # ===== 1. 安装完整性 =====
    $ver = (Get-Item $exe).VersionInfo.FileVersion
    Add-Result '安装完整性' ($(if ($ver) { 'PASS' } else { 'FAIL' })) "主程序存在，FileVersion=$ver"

    $unins = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*', 'HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*' -ErrorAction SilentlyContinue |
        Where-Object { $_.DisplayName -like 'VideoWall*' } | Select-Object -First 1
    Add-Result '卸载注册项' ($(if ($unins) { 'PASS' } else { 'FAIL' })) $(if ($unins) { "$($unins.DisplayName) $($unins.DisplayVersion)" } else { '注册表里没找到卸载项' })

    $run = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -ErrorAction SilentlyContinue).VideoWall
    Add-Result '开机自启项' ($(if ($run) { 'PASS' } else { 'FAIL' })) $(if ($run) { $run } else { 'Run 键缺失' })

    $wp = Get-ChildItem (Join-Path $AppDir 'wallpapers') -File -ErrorAction SilentlyContinue
    Add-Result '壁纸素材目录' ($(if ($wp.Count -ge 5) { 'PASS' } else { 'WARN' })) "$($wp.Count) 个文件"

    # ===== 2. 单实例 =====
    $m0 = Start-AppMarked
    $first = Get-Process VideoWall -ErrorAction SilentlyContinue
    Add-Result '进程启动' ($(if ($first) { 'PASS' } else { 'FAIL' })) $(if ($first) { "PID $($first.Id -join ',')" } else { '进程没起来' })

    $second = Start-Process -FilePath $exe -ArgumentList '-silent' -WorkingDirectory $AppDir -PassThru
    $exited = $second.WaitForExit(6000)
    $stillOne = @(Get-Process VideoWall -ErrorAction SilentlyContinue).Count
    Add-Result '单实例互斥' ($(if ($exited -and $stillOne -eq 1) { 'PASS' } else { 'FAIL' })) "第二个实例 6 秒内退出=$exited，剩余进程数=$stillOne"

    # ===== 3. 启动链路 =====
    $m1 = Start-AppMarked
    $chain = @{}
    foreach ($k in @('=== start', 'engine start', 'wallpaper layer', 'd3d11 ready', 'mf open ok', 'fade in done')) {
        $chain[$k] = Wait-Log $m1 ([regex]::Escape($k)) 25
    }
    $missing = @($chain.Keys | Where-Object { -not $chain[$_] })
    Add-Result '启动链路日志' ($(if ($missing.Count -eq 0) { 'PASS' } else { 'FAIL' })) $(if ($missing.Count -eq 0) { 'start / engine / layer / d3d11 / mf open / fade 全部到位' } else { "缺少: $($missing -join ', ')" })

    # ===== 4. 短片循环播放不冻结（2.3.8.3 修复点） =====
    Set-ItemProperty $key -Name last -Value $shortVideo
    $m2 = Start-AppMarked
    $null = Wait-Log $m2 'fade in done' 20
    Start-Sleep -Seconds 40                                     # 片子只有 15 秒，跑过两轮
    $ended = @(Get-NewLines $m2 | Select-String 'engine ended|engine stop|never showed up')
    $motion = Measure-ScreenMotion 700
    Add-Result '短片 45 秒不冻结' ($(if ($ended.Count -eq 0 -and $motion -gt 0.03) { 'PASS' } else { 'FAIL' })) ("engine ended/stop 记录={0}；桌面画面变化={1:P1}" -f $ended.Count, $motion)

    # ===== 5. 普通最大化窗口不误判 =====
    $m3 = Get-LogMark
    $pw = Invoke-Probe 'maximized' 9
    Start-Sleep -Seconds 5; $pw.WaitForExit(); Start-Sleep -Seconds 2
    $p1 = @(Get-NewLines $m3 | Select-String 'pause begin')
    Add-Result '最大化窗口不暂停' ($(if ($p1.Count -eq 0) { 'PASS' } else { 'FAIL' })) $(if ($p1.Count -eq 0) { '带标题栏的最大化窗口没有触发暂停' } else { $p1[0].Line })

    # ===== 6. 无边框全屏：暂停 + 恢复 + 画面继续动 =====
    $m4 = Get-LogMark
    $pw2 = Invoke-Probe 'fullscreen' 9
    $begin = Wait-Log $m4 'pause begin' 12
    $pw2.WaitForExit()
    $end = Wait-Log $m4 'pause end' 15
    Add-Result '全屏自动暂停' ($(if ($begin) { 'PASS' } else { 'FAIL' })) $(if ($begin) { $begin } else { '全屏窗口在前台却没有 pause begin' })
    Add-Result '退出全屏自动恢复' ($(if ($end) { 'PASS' } else { 'FAIL' })) $(if ($end) { $end } else { '没有 pause end' })
    Start-Sleep -Seconds 3
    $motion2 = Measure-ScreenMotion 700
    Add-Result '恢复后画面继续播放' ($(if ($motion2 -gt 0.03) { 'PASS' } else { 'FAIL' })) ("桌面画面变化={0:P1}" -f $motion2)

    # ===== 7. 定时换片 =====
    Set-ItemProperty $key -Name durmode -Value 1
    Set-ItemProperty $key -Name dursec  -Value 10
    $m5 = Start-AppMarked
    $deadline = (Get-Date).AddSeconds(35)
    $paths = @()
    while ((Get-Date) -lt $deadline -and $paths.Count -lt 2) {
        $paths = @(Get-NewLines $m5 | Select-String 'engine start' |
                    ForEach-Object { (($_.Line -split 'engine start ')[1] -split ' fill=')[0] } |
                    Where-Object { $_ } | Select-Object -Unique)
        if ($paths.Count -lt 2) { Start-Sleep -Milliseconds 700 }
    }
    Add-Result '定时换片（10 秒）' ($(if ($paths.Count -ge 2) { 'PASS' } else { 'FAIL' })) $(if ($paths.Count -ge 2) { "35 秒内换了 $($paths.Count) 条不同壁纸" } else { "只看到 $($paths.Count) 条" })

    # ===== 8. 图片壁纸 =====
    $img = Join-Path $AppDir 'wallpapers\tower in sunset.jpg'
    if (Test-Path $img) {
        Set-ItemProperty $key -Name last -Value $img
        $m6 = Start-AppMarked
        $open = Wait-Log $m6 'image open ok' 20
        $motionImg = Measure-ScreenMotion 600
        Add-Result '图片壁纸' ($(if ($open) { 'PASS' } else { 'FAIL' })) $(if ($open) { "$open；静止画面变化=$('{0:P1}' -f $motionImg)" } else { '没有 image open ok' })
    } else {
        Add-Result '图片壁纸' 'SKIP' '素材目录里没有图片'
    }

    # ===== 9. 8K 素材 =====
    if (-not $Skip8K) {
        $v8 = Join-Path $AppDir 'wallpapers\test-8K.mp4'
        if (Test-Path $v8) {
            Set-ItemProperty $key -Name last -Value $v8
            $m7 = Start-AppMarked
            $ok8 = Wait-Log $m7 'mf open ok .*test-8K' 30
            Start-Sleep -Seconds 5
            $lines8 = @(Get-NewLines $m7 | Select-String 'mf open ok|never showed up|wallpaper retry|fade in done' | ForEach-Object { $_.Line })
            Add-Result '8K 素材可播' ($(if ($ok8 -and -not ($lines8 -match 'never showed up')) { 'PASS' } else { 'WARN' })) $(if ($ok8) { "已打开：$ok8" } else { '没有成功打开 8K' })
            Add-Result '8K 日志摘录' 'INFO' ($lines8 -join ' | ')
        } else {
            Add-Result '8K 素材可播' 'SKIP' '没有 test-8K.mp4'
        }
    }
}
catch {
    if ("$($_.Exception.Message)" -ne 'locked') { Add-Result '脚本异常' 'FAIL' "$($_.Exception.Message)" }
}
finally {
    Set-ItemProperty $key -Name last    -Value $snap.last
    Set-ItemProperty $key -Name durmode -Value $snap.durmode
    Set-ItemProperty $key -Name dursec  -Value $snap.dursec
    Start-App | Out-Null
    Start-Sleep -Seconds 4
    [VWTest]::SetThreadExecutionState([uint32]2147483648) | Out-Null   # 交还电源策略
}

# ---------- 报告 ----------
$pass = @($results | Where-Object Status -eq 'PASS').Count
$fail = @($results | Where-Object Status -eq 'FAIL').Count
$warn = @($results | Where-Object Status -eq 'WARN').Count
$skip = @($results | Where-Object Status -eq 'SKIP').Count

$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine('# VideoWall Windows 自动化冒烟测试报告')
[void]$sb.AppendLine()
[void]$sb.AppendLine("- 时间：$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
[void]$sb.AppendLine("- 程序：$exe")
[void]$sb.AppendLine("- 版本：$((Get-Item $exe).VersionInfo.FileVersion)")
[void]$sb.AppendLine("- 汇总：PASS $pass / FAIL $fail / WARN $warn / SKIP $skip")
[void]$sb.AppendLine()
[void]$sb.AppendLine('| 用例 | 结果 | 说明 |')
[void]$sb.AppendLine('| --- | --- | --- |')
foreach ($r in $results) {
    $d = ($r.Detail -replace '\|', '\|')
    [void]$sb.AppendLine("| $($r.Name) | $($r.Status) | $d |")
}
[void]$sb.AppendLine()
[void]$sb.AppendLine('## 未自动覆盖，需人工')
[void]$sb.AppendLine()
[void]$sb.AppendLine('- 锁屏暂停：需要真锁屏并输入密码，会打断使用')
[void]$sb.AppendLine('- 显示器休眠暂停：需要真的关显示器')
[void]$sb.AppendLine('- 夜间时段暂停（23:00-07:00）、电池供电暂停：需要改系统时间或拔电源')
[void]$sb.AppendLine('- 多显示器：本机只有一块屏')
[void]$sb.AppendLine('- 托盘菜单 / 设置窗 / 右键菜单：涉及坐标点击，未纳入')
[void]$sb.AppendLine('- 安装与卸载流程：卸载会清配置，未纳入')
$sb.ToString() | Set-Content -Path $Report -Encoding UTF8

Write-Host ''
Write-Host "报告: $Report"
Write-Host "PASS $pass / FAIL $fail / WARN $warn / SKIP $skip"
if ($fail -gt 0) { exit 1 } else { exit 0 }