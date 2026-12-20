param(
    [string]$OutDir = "Build\Screenshots",
    [int]$Tabs = 1,
    [int]$WaitSeconds = 5,
    [string]$ExePathMatch = ""
)

$ErrorActionPreference = "Stop"

if (-not $ExePathMatch) {
    $repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..\..")).Path
    $ExePathMatch = Join-Path $repoRoot "Build\"
}

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

Add-Type @"
using System;
using System.Runtime.InteropServices;

public static class Win32Capture
{
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll")]
    public static extern bool SetProcessDpiAwarenessContext(IntPtr dpiContext);

    [DllImport("user32.dll")]
    public static extern bool SetProcessDPIAware();

    [DllImport("user32.dll")]
    public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);

    [DllImport("user32.dll")]
    public static extern bool IsIconic(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool PrintWindow(IntPtr hwnd, IntPtr hdcBlt, uint nFlags);
}
"@

# Enable Per-Monitor DPI Awareness v2 (fallback to system DPI aware)
try {
    if (-not [Win32Capture]::SetProcessDpiAwarenessContext([IntPtr](-4))) {
        [Win32Capture]::SetProcessDPIAware() | Out-Null
    }
} catch {
    [Win32Capture]::SetProcessDPIAware() | Out-Null
}

$deadline = (Get-Date).AddSeconds($WaitSeconds)
$proc = $null
while ((Get-Date) -lt $deadline) {
    $candidates = Get-Process WinMergeU -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne [IntPtr]::Zero }
    $proc = $candidates | Where-Object { $_.Path -and $_.Path -like "*$ExePathMatch*" } | Select-Object -First 1
    if (-not $proc) {
        $proc = $candidates | Select-Object -First 1
    }
    if ($proc) { break }
    Start-Sleep -Milliseconds 300
}

if (-not $proc) {
    throw "No running WinMergeU window found."
}

$hwnd = $proc.MainWindowHandle
if ([Win32Capture]::IsIconic($hwnd)) {
    [Win32Capture]::ShowWindow($hwnd, 9) | Out-Null # SW_RESTORE
    Start-Sleep -Milliseconds 300
}

if ($Tabs -gt 1) {
    [Win32Capture]::SetForegroundWindow($hwnd) | Out-Null
    Start-Sleep -Milliseconds 300
}

New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"

for ($i = 1; $i -le $Tabs; $i++) {
    $rect = New-Object Win32Capture+RECT
    if (-not [Win32Capture]::GetWindowRect($hwnd, [ref]$rect)) {
        throw "GetWindowRect failed for WinMergeU."
    }
    $w = $rect.Right - $rect.Left
    $h = $rect.Bottom - $rect.Top
    if ($w -le 0 -or $h -le 0) {
        throw "Invalid window dimensions: ${w}x${h}"
    }

    $bmp = New-Object System.Drawing.Bitmap($w, $h)
    $gfx = [System.Drawing.Graphics]::FromImage($bmp)
    $hdc = $gfx.GetHdc()
    try {
        # PW_RENDERFULLCONTENT = 2
        $ok = [Win32Capture]::PrintWindow($hwnd, $hdc, 2)
        if (-not $ok) {
            [Win32Capture]::PrintWindow($hwnd, $hdc, 0) | Out-Null
        }
    } finally {
        $gfx.ReleaseHdc($hdc)
        $gfx.Dispose()
    }

    $outPath = Join-Path (Resolve-Path $OutDir) "winmerge-$stamp-tab$i.png"
    $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    Write-Output $outPath

    if ($i -lt $Tabs) {
        [Win32Capture]::SetForegroundWindow($hwnd) | Out-Null
        [System.Windows.Forms.SendKeys]::SendWait("^{TAB}")
        Start-Sleep -Milliseconds 500
    }
}
