---
name: build-release-winmerge
description: >-
  Build a formal x64 WinMerge installer (WinMerge-<ver>-<sha>-x64-Setup.exe)
  for long-term installed use, stamped with a clean git commit SHA via Inno
  Setup 6 without modifying tracked upstream files. Use whenever the user asks
  to build an installer, Setup.exe, or formal release package for WinMerge (as
  opposed to portable test builds handled by build-portable-winmerge).
---

# Build Formal WinMerge x64 Release (`Setup.exe`)

Build a clean, SHA-stamped x64 `WinMergeU.exe` and compile the formal x64 Inno
Setup 6 installer (`WinMerge-<ver>-<sha>-x64-Setup.exe`) into `Build\Releases\`
for long-term installed use. (Use `build-portable-winmerge` for local testing
and portable builds.)

## Prerequisites

- Clean git working tree (commit all edits before building a formal release so
  no `-dirty` suffix enters release binaries).
- Visual Studio 2022 Build Tools (`v143`, static ATL/MFC, Windows 10/11 SDK).
- Inno Setup 6 (`ISCC.exe`) installed under `%LOCALAPPDATA%\Programs\Inno Setup 6`,
  `%ProgramFiles(x86)%\Inno Setup 6`, or `%ProgramFiles%\Inno Setup 6`.
- Prebuilt release dependencies under `Build\` and `Plugins\`.

## Step 1: Verify Clean Git Tree and Stop Running `WinMergeU.exe`

Confirm there are no uncommitted changes to tracked files and no running
`WinMergeU.exe` locking `Build\x64\Release\WinMergeU.exe`:

```powershell
git diff --quiet; $dirty = ($LASTEXITCODE -ne 0)
if (-not $dirty) { git diff --cached --quiet; $dirty = ($LASTEXITCODE -ne 0) }
if ($dirty) { throw 'Working tree has uncommitted changes. Commit or stash before a formal release build.' }

$procs = Get-Process WinMergeU -ErrorAction SilentlyContinue
if ($procs) { $procs | Stop-Process -Force }
```

## Step 2: Verify Installer Dependencies

Check that all non-`Merge` files referenced by `WinMergeX64.is6.iss` exist
before compiling:

```powershell
$req = @(
  'Build\Translations\WinMerge\ChineseTraditional.po',
  'Build\Manual\htmlhelp\WinMerge.chm',
  'Build\ShellExtension\ShellExtensionU.dll',
  'Build\ShellExtension\ShellExtensionX64.dll',
  'Build\ShellExtension\x64\WinMergeContextMenu.dll',
  'Build\ShellExtension\WinMergeContextMenuPackage.msix',
  'Build\x64\Release\Merge7z\Merge7z.dll',
  'Build\x64\Release\darkmodelib\darkmode.dll',
  'Build\x64\Release\Resources\splash.png',
  'Plugins\WinMerge32BitPluginProxy\Release\WinMerge32BitPluginProxy.exe'
)
$missing = $req | Where-Object { -not (Test-Path $_) }
if ($missing) {
  Write-Warning ("Missing installer dependencies:`n" + ($missing -join "`n"))
}
```

- If `Build\Translations\` is missing or `.po` files changed, regenerate them:
  ```powershell
  cmd /c BuildTranslations.cmd
  ```
- If `Build\x64\Release\Resources\splash.png` is missing, copy it from
  `Src\res\splash.png`:
  ```powershell
  New-Item -ItemType Directory -Force -Path 'Build\x64\Release\Resources' | Out-Null
  Copy-Item 'Src\res\splash.png' 'Build\x64\Release\Resources\splash.png' -Force
  ```
- If `Build\x64\Release\Merge7z\` or `darkmodelib\` is missing, run
  `cmd /c DownloadDeps.cmd`.

## Step 3: Stamp Clean Git SHA and Build `x64 Release`

Stamp `Version.h` with the exact short commit SHA (never `-dirty`), build
`Merge` (`Release|x64`), and immediately restore `Version.h` so the git tree
stays clean:

```powershell
$sha = (git rev-parse --short HEAD).Trim()
(Get-Content Version.h) -replace '^#define STRPRIVATEBUILD\s+.*$', "#define STRPRIVATEBUILD `"$sha`"" |
  Set-Content Version.h -Encoding ASCII

$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" `
  -version '[17.0,18.0)' -products * `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
  -property installationPath
if (-not $vs) { throw 'VS 2022 Build Tools with VC x86/x64 not found' }

try {
  cmd /c "`"$vs\Common7\Tools\vsdevcmd.bat`" && msbuild WinMerge.sln /t:Merge /p:Configuration=Release /p:Platform=x64 /m"
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
  git checkout -- Version.h
}

Get-Item Build\x64\Release\WinMergeU.exe |
  Select-Object FullName, Length, LastWriteTime,
    @{N='ProductVersion';E={$_.VersionInfo.ProductVersion}},
    @{N='PrivateBuild';E={$_.VersionInfo.PrivateBuild}}
```

- Confirm `PrivateBuild` equals `<sha>` (no `-dirty`) before continuing.

## Step 4: Compile Formal x64 Installer (`Inno Setup 6`)

`BuildInstaller.cmd` targets Inno Setup 5 for x64 and skips per-user
`%LOCALAPPDATA%` installs. Additionally, Inno Setup 6.7+ rejects the mutually
exclusive flag pair `ignoreversion replacesameversion` present on 10 lines of
upstream `Installer\InnoSetup\WinMergeX64.is6.iss`.

To keep upstream `WinMergeX64.is6.iss` unmodified (fork hygiene), compile a
short-lived temporary copy in `Installer\InnoSetup\` (preserving relative
`SourcePath` resolution) that collapses `ignoreversion replacesameversion` to
the equivalent `ignoreversion`, then remove the temp file in `finally`:

```powershell
$sha = (git rev-parse --short HEAD).Trim()
$ver = (Get-Item Build\x64\Release\WinMergeU.exe).VersionInfo.ProductVersion.Trim()

$iscc = @(
  "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
  "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
  "$env:ProgramFiles\Inno Setup 6\ISCC.exe"
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 (ISCC.exe) not found' }

$srcIss = 'Installer\InnoSetup\WinMergeX64.is6.iss'
$tmpIss = 'Installer\InnoSetup\_WinMergeX64.is6.release.tmp.iss'
$baseName = "WinMerge-$ver-$sha-x64-Setup"

try {
  $content = Get-Content -Raw -Path $srcIss -Encoding UTF8
  $patched = $content -replace 'ignoreversion replacesameversion', 'ignoreversion'
  [System.IO.File]::WriteAllText(
    (Join-Path (Get-Location).Path $tmpIss),
    $patched,
    [System.Text.UTF8Encoding]::new($false)
  )

  & $iscc "/DTranslationsDir=..\..\Build\Translations" "/F$baseName" $tmpIss
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
  Remove-Item $tmpIss -Force -ErrorAction SilentlyContinue
}

New-Item -ItemType Directory -Force -Path 'Build\Releases' | Out-Null
Copy-Item "Build\$baseName.exe" "Build\Releases\$baseName.exe" -Force
```

## Step 5: Verify Installer Artifact and Clean Git Tree

Verify `Build\Releases\WinMerge-<ver>-<sha>-x64-Setup.exe` exists, report its
size and SHA-256 hash, and confirm no tracked or stray temporary files remain:

```powershell
$sha = (git rev-parse --short HEAD).Trim()
$ver = (Get-Item Build\x64\Release\WinMergeU.exe).VersionInfo.ProductVersion.Trim()
$setup = Get-Item "Build\Releases\WinMerge-$ver-$sha-x64-Setup.exe"
[PSCustomObject]@{
  FullName       = $setup.FullName
  SizeMB         = [Math]::Round($setup.Length / 1MB, 2)
  ProductVersion = $setup.VersionInfo.ProductVersion
  SHA256         = (Get-FileHash $setup.FullName -Algorithm SHA256).Hash
} | Format-List

git status -s
```

- Formal release builds only produce `Setup.exe`. Do **not** run `BuildArc.cmd`
  (ZIP/PDB/source archives) and do **not** auto-launch `WinMergeU.exe` unless
  explicitly requested by the user.
