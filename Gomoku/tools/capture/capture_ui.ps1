param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][int]$W,
    [Parameter(Mandatory=$true)][int]$H,
    [Parameter(Mandatory=$true)][string]$Out
)
# Gomoku UI screenshot (Windows exe / SFML).
# Uses CopyFromScreen on the exact CLIENT-area screen rectangle (system-level
# capture, equivalent to the OS screenshot tool):
#   - captures what is actually on screen -> no GPU compositing artifacts
#   - client area is opaque -> never includes other windows (no backdrop needed)
#   - window placed at (0,0) and clamped to the work area -> no bottom cut-off
#   - no mouse interaction, no ShowWindow -> no maximize/glitch
# NOTE: PowerShell vars are case-insensitive. Do NOT name the window handle $h --
#       it would clobber the -H (height) parameter. Always use $hwnd.
# Usage: powershell -ExecutionPolicy Bypass -File capture_ui.ps1 -Exe <exe> -W 930 -H 638 -Out <png>
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class UiCap {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int left, top, right, bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int x, y; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool repaint);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr c);
}
"@
[void][UiCap]::SetProcessDpiAwarenessContext([IntPtr](-4))

$proc = Start-Process -FilePath $Exe -PassThru
Start-Sleep -Milliseconds 2500
$proc.Refresh()
$hwnd = $proc.MainWindowHandle
if ($hwnd -eq [IntPtr]::Zero) { $proc.Kill(); throw "no window" }

# baseline physical client size at default window -> derive dpi scale + border.
$r0 = New-Object UiCap+RECT; [void][UiCap]::GetClientRect($hwnd, [ref]$r0)
$wr0 = New-Object UiCap+RECT; [void][UiCap]::GetWindowRect($hwnd, [ref]$wr0)
$baseW = [int]$r0.right
$baseH = [int]$r0.bottom
$dpi = $baseW / 930.0
$bx = ($wr0.right - $wr0.left) - $baseW
$by = ($wr0.bottom - $wr0.top) - $baseH

# requested logical size -> physical; clamp to work area so nothing falls off-screen.
$pw = [int][Math]::Round($W * $dpi)
$ph = [int][Math]::Round($H * $dpi)
$workH = [int][System.Windows.Forms.SystemInformation]::WorkingArea.Height
$workW = [int][System.Windows.Forms.SystemInformation]::WorkingArea.Width
$clamped = $false
if (($ph + $by) -gt $workH) { $ph = $workH - $by - 8; $clamped = $true }
if (($pw + $bx) -gt $workW) { $pw = $workW - $bx - 8; $clamped = $true }
[void][UiCap]::MoveWindow($hwnd, 0, 0, $pw + $bx, $ph + $by, $true)
[void][UiCap]::SetForegroundWindow($hwnd)
Start-Sleep -Milliseconds 1500

# exact client-area rectangle in screen coords
$org = New-Object UiCap+POINT; $org.x = 0; $org.y = 0
[void][UiCap]::ClientToScreen($hwnd, [ref]$org)
$cr = New-Object UiCap+RECT; [void][UiCap]::GetClientRect($hwnd, [ref]$cr)
$cw = [int]$cr.right; $ch = [int]$cr.bottom
$bmp = New-Object System.Drawing.Bitmap $cw, $ch
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($org.x, $org.y, 0, 0, (New-Object System.Drawing.Size $cw,$ch))
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output ("captured {0}x{1} (logical {2}x{3}, dpi {4:N3}, border {5},{6}, work {7}x{8}, clamped={9})" -f $cw,$ch,$W,$H,$dpi,$bx,$by,$workW,$workH,$clamped)
if (-not $proc.HasExited) { $proc.Kill() }
$proc.WaitForExit()
