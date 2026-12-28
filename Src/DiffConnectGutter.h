/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  DiffConnectGutter.h
 *
 * @brief Rendering and composite virtual-timeline scroll helpers for
 *        connected-diff center Bezier gutter and pane diff borders.
 */
#pragma once

#include <vector>
#include "DiffConnectMap.h"

class CDC;
class CRect;
class CSplitterWndEx;
class CMergeDoc;
class CMergeEditView;

namespace DiffConnectGutter
{

/**
 * @brief Return DPI-scaled width in pixels for the center connector splitter strip.
 */
int GetConnectorGapWidth(HWND hWnd);

/**
 * @brief Return DPI-scaled width in pixels reserved in the left margin for +/-/~ semantic symbols.
 */
int GetSemanticSymbolColumnWidth(HWND hWnd);

/**
 * @brief Return true if the given RGB color has dark perceived luminance (< 128).
 */
bool IsColorDark(COLORREF clr);

/**
 * @brief Resolve the semantic accent color for a diff kind from options with theme-adaptive fallback.
 */
COLORREF GetSemanticAccentColor(DiffConnectMap::DiffSemanticKind kind, bool isDarkBg);

/**
 * @brief Resolve the active diff hunk focus ring color from options with theme-adaptive fallback.
 */
COLORREF GetFocusRingColor(bool isDarkBg);

/**
 * @brief Build composite multi-pane virtual scroll timeline anchors for a view group.
 */
std::vector<DiffConnectMap::VirtualAnchor> BuildGroupVirtualAnchors(
	CMergeDoc& doc,
	int nGroup);

/**
 * @brief Compute the composite virtual subline coordinate corresponding to an apparent buffer line.
 */
int ApparentLineToVirtualSub(
	CMergeDoc& doc,
	int nGroup,
	int apparentLine,
	const std::vector<DiffConnectMap::VirtualAnchor>& anchors);

/**
 * @brief Paint the center splitter strip with anti-aliased single-line S-curves.
 */
void DrawConnectorStrip(CDC* pDC, CSplitterWndEx& splitter, const CRect& rect);

/**
 * @brief Paint top/bottom 1px diff block borders and 2px zero-line insertion seams
 *        onto a CMergeEditView's offscreen cache DC before BitBlt.
 */
void DrawPaneDiffBorders(CDC* pCacheDC, CMergeEditView& view, const CRect& rcClient);

} // namespace DiffConnectGutter
