---
name: capture-winmerge-ui
description: >-
  Capture High-DPI screenshots of the running local WinMergeU.exe window (and
  optionally cycle through its comparison tabs) to visually verify UI, theme,
  and connected-diff rendering changes using read_file. Use after building and
  launching WinMergeU.exe when verifying visual changes.
---

# Capture WinMerge UI Screenshots

Capture crisp, DPI-aware PNG screenshots of the repo's running `WinMergeU.exe`
window into `Build\Screenshots\` (gitignored) and inspect them with `read_file`.

## Usage

### Capture the Active Window

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .agents\skills\capture-winmerge-ui\scripts\capture-winmerge.ps1
```

### Capture Multiple Tabs (e.g., `.bin` + `.c` in `test-samples.WinMerge`)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .agents\skills\capture-winmerge-ui\scripts\capture-winmerge.ps1 -Tabs 2
```

- `-Tabs N`: Brings the `WinMergeU.exe` window to the foreground, captures the
  current tab, then sends `Ctrl+Tab` (`N - 1` times) to capture each subsequent
  tab (`tab1.png`, `tab2.png`, ...).
- `-OutDir <path>`: Optional output folder (default: `Build\Screenshots`).
- `-WaitSeconds <n>`: Wait up to `n` seconds for `WinMergeU.exe` window to
  appear (default: `5`).

## Visual Inspection Workflow

1. Ensure `WinMergeU.exe` is running (usually launched by `build-portable-winmerge`).
2. Run [capture-winmerge.ps1](./scripts/capture-winmerge.ps1) with `-Tabs 2`
   (or `-Tabs 1` for just the current view).
3. Read each printed PNG path using `read_file` to inspect alignment, colors,
   connectors, diff highlights, text legibility, and Light/Dark mode rendering.
4. Report any visual defects directly and iterate.
