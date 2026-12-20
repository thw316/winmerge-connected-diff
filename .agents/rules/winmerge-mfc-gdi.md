---
description: WinMerge C++17, MFC, Win32/GDI, Dark Mode, coding style, and upstream-friendly fork rules.
---

# WinMerge MFC / Win32 / GDI Development Rules

Apply these rules whenever editing C++, header, resource, or project files in this repository (`Src/`, `Externals/crystaledit/`, `ColorSchemes/`).

## 1. Coding Style (Per `#how-to-contribute` & `runastyle.bat`)

- **`Src/`, `Src/Common/`, `Src/CompareEngines/`**: Allman brace style with **Tab indentation** (`astyle --style=ansi --indent=force-tab --pad-oper --unpad-paren --keep-one-line-blocks`).
- **`Externals/crystaledit/editlib/`**: GNU brace style with **2-space indentation** (`astyle --style=gnu --pad-oper --unpad-paren`).
- Match surrounding file style strictly; do not reformat untouched lines.
- Include `// SPDX-License-Identifier: GPL-2.0-or-later` on newly created source/header files.

## 2. Build Target, PCH & Project Files

- Target compiler/settings: MSVC `v143`, `/std:c++17`, `/W4`, `/sdl`, `UNICODE`, `_AFX_NO_MFC_CONTROLS_IN_DIALOGS`, `WINVER=0x0601` (Windows 7+).
  - Never call Windows 10/11-only Win32 APIs directly without runtime `GetProcAddress` loading and a safe fallback.
- **Precompiled headers**:
  - MFC files under `Src/` must start with `#include "StdAfx.h"`.
  - Shared/non-MFC modules compiled by `UnitTests` (e.g., `Src/FilterEngine/`, `Src/CompareEngines/`, non-MFC `Src/Common/`) use `#include "pch.h"`.
- When adding a new `.cpp`/`.h` file to `Src/`, register it in both `Src/Merge.vcxproj` and `Src/Merge.vcxproj.filters` (and `Testing/GoogleTest/UnitTests/UnitTests.vcxproj` if unit-tested).
- Keep `/W4` clean on new/modified code; do not introduce new warnings.

## 3. MFC, Win32 & Unicode Conventions

- **Strings**: Use `String` (`std::wstring`), `CString`, `tchar_t`, and `_T("...")` for literals. Wrap user-facing UI strings in `_("...")` for gettext localization; do not use raw `char`/`std::string` for Win32/UI APIs.
- **MFC lifecycle**: Respect framework-owned `CWnd`/`CView`/`CDocument` ownership; do not wrap framework-managed MFC window/document objects in `std::unique_ptr`.
- **Message maps & DDX**: Keep `BEGIN_MESSAGE_MAP` / `END_MESSAGE_MAP` handler signatures exact (`afx_msg void ...`, `afx_msg LRESULT ...(WPARAM, LPARAM)`), and keep `DoDataExchange` synchronized with control IDs.
- **Resources (`Src/Merge.rc`, `Src/resource.h`)**: Verify new resource/control IDs do not collide with existing IDs or `_APS_NEXT_*` ranges, and avoid unnecessary edits to unrelated dialogs/strings.

## 4. GDI, High-DPI & Dark Mode Safety

- **Zero GDI leaks**: Always restore the previous GDI object returned by `SelectObject()` before a `CPen`/`CBrush`/`CFont`/`CBitmap` is destroyed or DC goes out of scope. Prefer stack-allocated MFC wrappers (`CPen`, `CBrush`) or RAII guards over raw `HPEN`/`HBRUSH`/`HBITMAP`.
- **High-DPI**: Never hardcode layout pixel constants without DPI scaling. Follow existing WinMerge patterns (`MulDiv(val, dc.GetDeviceCaps(LOGPIXELSY), 72)` or DPI-scaled metrics).
- **Light & Dark Mode**: Account for both standard themes and `darkmodelib` (`DarkMode::isEnabled()`, `DarkMode::getDlgBackgroundColor()`, `WinMergeDarkMode::*`, and `ColorSchemes/*.ini`) when changing colors, backgrounds, borders, or custom painting.
- **Flicker-free painting**: Use offscreen/memory DC double buffering where custom drawing overlays panes or divider strips.

## 5. Fork Hygiene (Upstream-Sync Friendly)

- This repo is a fork of `WinMerge/winmerge`. Keep custom connected-diff features and custom painting logic modular in dedicated `.h`/`.cpp` files wherever practical, leaving only minimal, well-scoped hooks in high-churn upstream files (`MergeEditView.cpp`, `LocationView.cpp`, `Merge.rc`, `MainFrm.cpp`).
- Avoid unrelated refactoring in upstream files so future upstream merges/cherry-picks stay low-conflict.
