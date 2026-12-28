---
name: build-portable-winmerge
description: >-
  Build, incrementally rebuild, stamp with the current git SHA version, verify,
  and auto-launch portable x64 WinMerge (WinMergeU.exe) comparing the default
  test samples in this repository using Visual Studio 2022 Build Tools without
  touching system Registry settings. Use whenever the user asks to build,
  rebuild, compile, or test WinMerge locally after code edits, or package a
  portable x64 archive.
---

# Build Portable WinMerge (x64)

Build and test standalone x64 `WinMergeU.exe` directly from `Build\x64\Release\`
with portable INI isolation. Git submodules are not required for `WinMerge.sln`.

## Prerequisites

- Visual Studio 2022 Build Tools (`v143`, static ATL/MFC, Windows 10/11 SDK)
- `7z.exe`, `tar.exe`, `cscript.exe`
- Always target `x64` (`Win32`/`x86` requires `v141_xp`)

## Step 1: Ensure Dependencies (One-Time)

Check whether key build/runtime dependencies already exist before running
`DownloadDeps.cmd` (~3.5 min):

```powershell
$req = @(
  'Build\msys2\usr\bin\re2c.exe',
  'Build\msys2\usr\bin\lemon.exe',
  'Build\msys2\usr\share\lemon\lempar.c',
  'Build\x64\Release\darkmodelib\darkmode.dll',
  'Build\x64\Release\Merge7z\Merge7z.dll'
)
$missing = $req | Where-Object { -not (Test-Path $_) }
```

- Only run `cmd /c DownloadDeps.cmd` if `$missing` is non-empty (fresh clone or
  after deleting `Build\`).
- `re2c.exe` and `lemon.exe` are required by `Src\FilterEngine\FilterEngine.vcxitems`
  CustomBuild to generate `FilterLexer.cpp` and `FilterParser.c`.
- Caveat: If MSYS2 downloads fail on `mirror.msys2.org`, upstream switched to
  `repo.msys2.org` (see commit `9928a22ec` in `refs/tags/v2.16.60.2`).

## Step 2: Check for Running `WinMergeU.exe`

Before linking, confirm the target `Build\x64\Release\WinMergeU.exe` is not
locked by a running process (which causes linker `LNK1104`):

```powershell
Get-Process WinMergeU -ErrorAction SilentlyContinue | Select-Object Id, Path
```

If an instance from this repo is running, stop it (or ask the user to close it)
before building.

## Step 3: Stamp Version with Git SHA (`Version.h`)

Before compiling, inject the current short git SHA into `Version.h` via
`STRPRIVATEBUILD` (appending `-dirty` when tracked files have uncommitted edits):

```powershell
$sha = (git rev-parse --short HEAD).Trim()
git diff --quiet; $dirty = ($LASTEXITCODE -ne 0)
if (-not $dirty) { git diff --cached --quiet; $dirty = ($LASTEXITCODE -ne 0) }
$verTag = if ($dirty) { "$sha-dirty" } else { $sha }

(Get-Content Version.h) -replace '^#define STRPRIVATEBUILD\s+.*$', "#define STRPRIVATEBUILD `"$verTag`"" |
  Set-Content Version.h -Encoding ASCII
```

- `FILEVER` / `PRODUCTVER` remain numeric (`2,16,60,0`) as required by `rc.exe`.
- WinMerge's About dialog (`Src\MergeApp.cpp`) displays `Version 2.16.60.0+<verTag>`
  and `WinMergeU.exe`'s Windows `VersionInfo.PrivateBuild` records `<verTag>`.
- Note: Do **not** run `BuildBin.vs2022.cmd` after stamping `Version.h` (it
  regenerates `Version.h` from `SetVersion.cmd` with `STRPRIVATEBUILD=""`).
  If doing a full rebuild, pass `/t:Rebuild` directly to `msbuild` after stamping
  `Version.h`.

## Step 4: Build `x64 Release`

### Fast Incremental Build (Default after Code Edits)

Use this when `Build\x64\Release\` was already built once and only `Src\` or
shared code changed:

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" `
  -version '[17.0,18.0)' -products * `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
  -property installationPath
if (-not $vs) { throw 'VS 2022 Build Tools with VC x86/x64 not found' }
cmd /c "`"$vs\Common7\Tools\vsdevcmd.bat`" && msbuild WinMerge.sln /t:Merge /p:Configuration=Release /p:Platform=x64 /m"
```

- To also rebuild unit tests incrementally, use `/t:Merge;UnitTests`.
- If `Debug` symbols/asserts are needed, change `/p:Configuration=Debug`
  (outputs to `Build\x64\Debug\WinMergeU.exe`).

### Full Clean Rebuild (First Build or `Version.in` / Solution Changes)

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" `
  -version '[17.0,18.0)' -products * `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
  -property installationPath
if (-not $vs) { throw 'VS 2022 Build Tools with VC x86/x64 not found' }
cmd /c "`"$vs\Common7\Tools\vsdevcmd.bat`" && msbuild WinMerge.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64 /m"
```

- Runs `/t:Rebuild` on `WinMerge.sln` (`Merge`, `MergeLang`, `UnitTests`, `GUITests`; ~6 min) while preserving the stamped `Version.h`.
- If `Version.in` or `SetVersion.cmd` changed, regenerate `Version.h` first via `SetVersion.cmd` + `ExpandEnvironmenStrings.js`, then re-run Step 3 before building.

### Optional: Package Portable ZIP

Only when the user asks for a distributable archive:

```powershell
cmd /c BuildTranslations.cmd
cmd /c BuildArc.cmd x64
```

- Output: `Build\Releases\winmerge-<ver>-x64-exe.zip` and
  `Build\Releases\x64-zip-version\WinMerge\`.
- Missing `Setup.exe` / `WinMerge32BitPluginProxy.exe` copy notices are
  non-fatal when only building the x64 portable zip.

## Step 5: Sync ColorSchemes and Ensure Portable Config (`winmerge.ini`)

Sync repository `ColorSchemes\*.ini` into `Build\x64\Release\ColorSchemes\` so
first-run automatic color scheme import always finds the latest `.ini` files,
and create `winmerge.ini` next to `WinMergeU.exe` **only if it does not already
exist** (do not overwrite existing test settings):

```powershell
New-Item -ItemType Directory -Force -Path Build\x64\Release\ColorSchemes | Out-Null
Copy-Item ColorSchemes\*.ini Build\x64\Release\ColorSchemes\ -Force
if (-not (Test-Path Build\x64\Release\winmerge.ini)) {
  New-Item -ItemType File -Path Build\x64\Release\winmerge.ini | Out-Null
}
```

Per `Src\Merge.cpp` (`CreateOptionManager`), when `winmerge.ini` exists beside
`WinMergeU.exe`, WinMerge uses `CIniOptionsMgr` instead of
`HKCU\Software\Thingamahoochie\WinMerge\`.

## Step 6: Verify Build and Keep Git Tree Clean

1. **Verify binary and embedded git SHA**:
   ```powershell
   Get-Item Build\x64\Release\WinMergeU.exe |
     Select-Object FullName, Length, LastWriteTime,
       @{N='ProductVersion';E={$_.VersionInfo.ProductVersion}},
       @{N='PrivateBuild';E={$_.VersionInfo.PrivateBuild}}
   ```
2. **Run unit tests (when logic changed)**:
   ```powershell
   Push-Location Testing\GoogleTest\UnitTests
   .\UnitTests.exe --gtest_brief=1
   Pop-Location
   ```
   - Known Windows locale caveat: on Traditional Chinese Windows (ANSI CP `950`),
     `CodepageDetectTest.GuessCodepageEncoding1` fails (`950` vs expected `65001`).
     Verify all other tests pass and no new failures were introduced.
3. **Clean build-touched tracked files**:
   Always restore `Version.h` (stamped with git SHA for the build), and restore
   any build-generated tracked files that have no real content changes:
   - `Version.h` (temporary git SHA stamp)
   - `Src/FilterEngine/FilterParser.h` (LF/CRLF only)
   - `Src/FilterEngine/FilterParser.out` (LF/CRLF only)
   - `Src/MergeAppLib.h` (MIDL header timestamp comment timezone diff)

   Inspect `git status --short` and `git diff` on those files; if no functional
   changes were made to `FilterParser.y` or `MergeAppLib.idl`, restore them:
   ```powershell
   git checkout -- Version.h Src/FilterEngine/FilterParser.h Src/FilterEngine/FilterParser.out Src/MergeAppLib.h
   ```

## Step 7: Auto-Launch Comparison Test Samples

After a successful build (and confirming `Build\x64\Release\winmerge.ini` exists),
automatically launch the built `WinMergeU.exe` to open the multi-tab `.WinMerge`
project (`D:\projects\winmerge-araxis-style_test_sample\test-samples.WinMerge`),
which compares both the binary sample (`BootISP2269_AB.bin`) and the C source
sample (`FWPret_Flash.c`) in one WinMerge window.

**Important (Windows Job Object lifetime)**: Always invoke `Start-Process` with
`-Wait` inside a `run_command` call configured with `IsDaemon: true` and
`WaitMsBeforeAsync: 2000`. Without `-Wait` + `IsDaemon: true`, PowerShell exits
immediately for GUI-subsystem executables and the command runner's Job Object
terminates `WinMergeU.exe` as soon as the command finishes.

```powershell
$exe = 'D:\projects\winmerge-araxis-style\Build\x64\Release\WinMergeU.exe'
$proj = 'D:\projects\winmerge-araxis-style_test_sample\test-samples.WinMerge'
Start-Process -FilePath $exe -ArgumentList @($proj) -Wait
```

Then verify in a separate quick command that `WinMergeU.exe` remains running:

```powershell
Get-Process WinMergeU -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, MainWindowTitle, Path
```

- Only skip auto-launch if the user explicitly asks not to open the UI or asks
  to compare different paths.
- To add more default verification tabs later (e.g., folder compare or 3-way
  compare), add another `<paths>` block to `D:\projects\winmerge-araxis-style_test_sample\test-samples.WinMerge`.
- Because the window stays open as a background daemon task after a build,
  Step 2 (checking/stopping the running `WinMergeU.exe` from this repo, or
  killing its daemon task) is especially important before the next rebuild.
