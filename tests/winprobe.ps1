param(
    [ValidateSet('fullscreen', 'maximized')][string]$Mode = 'fullscreen',
    [int]$Seconds = 8
)
# 测试辅助：造一个用来"骗"全屏判定的窗口
#   fullscreen = 无边框、正好铺满整块屏（应被判为全屏应用 -> 暂停壁纸）
#   maximized  = 普通最大化（带标题栏、多出隐形边框，不应被判为全屏）
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public class Fg {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
}
'@

$f = New-Object System.Windows.Forms.Form
$f.Text = 'VideoWall Test Window'
$f.BackColor = [System.Drawing.Color]::FromArgb(60, 60, 60)
$f.StartPosition = 'Manual'

if ($Mode -eq 'fullscreen') {
    $f.FormBorderStyle = 'None'
    $f.WindowState = 'Maximized'
    $f.ShowInTaskbar = $false
    $f.TopMost = $true
} else {
    $f.WindowState = 'Maximized'
    $f.ShowInTaskbar = $true
}

$label = New-Object System.Windows.Forms.Label
$label.Text = "VideoWall 自动化测试 · $Mode · 请勿手动操作"
$label.ForeColor = [System.Drawing.Color]::White
$label.Font = New-Object System.Drawing.Font('Microsoft YaHei UI', 22)
$label.AutoSize = $true
$label.Location = New-Object System.Drawing.Point(80, 80)
$f.Controls.Add($label)

$f.Add_Shown({
    [Fg]::SetForegroundWindow($f.Handle) | Out-Null
    $f.Activate()
})

$timer = New-Object System.Windows.Forms.Timer
$timer.Interval = [Math]::Max(1, $Seconds) * 1000
$timer.Add_Tick({ $timer.Stop(); $f.Close() })
$timer.Start()

[System.Windows.Forms.Application]::Run($f)