/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  DiffConnectGutter.cpp
 *
 * @brief Implementation of connected-diff center Bezier gutter
 *        and pane diff block borders / zero-line insertion seams.
 */

#include "StdAfx.h"
#include "DiffConnectGutter.h"
#include <algorithm>
#include <gdiplus.h>
#include "DarkModeLib.h"
#include "DiffList.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "MergeLineFlags.h"
#include "SplitterWndEx.h"
#include "SyntaxColors.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{

int GetWindowDpiX(HWND hWnd)
{
	HDC hdc = ::GetDC(hWnd);
	const int dpiX = (hdc != nullptr) ? ::GetDeviceCaps(hdc, LOGPIXELSX) : 96;
	if (hdc != nullptr)
		::ReleaseDC(hWnd, hdc);
	return (dpiX > 0) ? dpiX : 96;
}

int GetWindowDpiY(HWND hWnd)
{
	HDC hdc = ::GetDC(hWnd);
	const int dpiY = (hdc != nullptr) ? ::GetDeviceCaps(hdc, LOGPIXELSY) : 96;
	if (hdc != nullptr)
		::ReleaseDC(hWnd, hdc);
	return (dpiY > 0) ? dpiY : 96;
}

bool IsColorDark(COLORREF clr)
{
	const int luma = (GetRValue(clr) * 299 + GetGValue(clr) * 587 + GetBValue(clr) * 114) / 1000;
	return luma < 128;
}

COLORREF DeriveBlockBorderColor(COLORREF fillClr, bool isDarkBg, bool isSelected)
{
	int r = GetRValue(fillClr);
	int g = GetGValue(fillClr);
	int b = GetBValue(fillClr);

	if (isDarkBg)
	{
		const int boost = isSelected ? 135 : 96;
		r = r + ((255 - r) * boost) / 255;
		g = g + ((255 - g) * boost) / 255;
		b = b + ((255 - b) * boost) / 255;
	}
	else
	{
		const int scale = isSelected ? 156 : 182;
		r = (r * scale) / 255;
		g = (g * scale) / 255;
		b = (b * scale) / 255;
	}

	return RGB(
		std::clamp(r, 0, 255),
		std::clamp(g, 0, 255),
		std::clamp(b, 0, 255));
}

COLORREF GetDiffBaseFillColor(const CMergeEditView& view, const DIFFRANGE& diff, bool isSelected)
{
	const COLORSETTINGS& colors = view.GetCachedColors();
	const int nLineCount = view.GetLineCount();
	const lineflags_t flags = (diff.dbegin >= 0 && diff.dbegin < nLineCount)
		? view.GetLineFlags(diff.dbegin)
		: 0;

	if (flags & LF_SNP)
		return isSelected ? static_cast<COLORREF>(colors.clrSelSNP) : static_cast<COLORREF>(colors.clrSNP);
	if (flags & LF_MOVED)
		return isSelected ? static_cast<COLORREF>(colors.clrSelMoved) : static_cast<COLORREF>(colors.clrMoved);
	return isSelected ? static_cast<COLORREF>(colors.clrSelDiff) : static_cast<COLORREF>(colors.clrDiff);
}

DiffConnectMap::BlockSubLineSpan ComputeViewBlockSpan(CMergeEditView& view, const DIFFRANGE& diff)
{
	const int pane = view.m_nThisPane;
	const int blankLine = (pane >= 0 && pane < 3) ? diff.blank[pane] : -1;
	const int lineCount = view.GetLineCount();
	return DiffConnectMap::ComputeBlockSpan(
		diff.dbegin,
		diff.dend,
		blankLine,
		lineCount,
		[&view](int line) { return view.GetSubLineIndex(line); },
		[&view](int line) { return view.GetSubLines(line); });
}

void DrawRowPairConnectors(
	Gdiplus::Graphics& graphics,
	CMergeEditView& leftView,
	CMergeEditView& rightView,
	const CSplitterWndEx& splitter,
	const CRect& stripRect,
	int dpiX,
	bool isDark)
{
	CMergeDoc* pDoc = leftView.GetDocument();
	if (pDoc == nullptr)
		return;

	CPoint ptLeftOrigin(0, 0);
	leftView.ClientToScreen(&ptLeftOrigin);
	splitter.ScreenToClient(&ptLeftOrigin);

	CPoint ptRightOrigin(0, 0);
	rightView.ClientToScreen(&ptRightOrigin);
	splitter.ScreenToClient(&ptRightOrigin);

	const int leftOriginY = ptLeftOrigin.y - stripRect.top;
	const int rightOriginY = ptRightOrigin.y - stripRect.top;

	const int leftTopMargin = leftView.GetTopMarginHeight();
	const int rightTopMargin = rightView.GetTopMarginHeight();
	const int leftLineH = (std::max)(1, leftView.GetLineHeight());
	const int rightLineH = (std::max)(1, rightView.GetLineHeight());
	const int leftTopSub = leftView.GetTopSubLine();
	const int rightTopSub = rightView.GetTopSubLine();

	const int clipTop = (std::max)(0, (std::max)(leftOriginY + leftTopMargin, rightOriginY + rightTopMargin));
	CRect rcLeftClient;
	leftView.GetClientRect(&rcLeftClient);
	CRect rcRightClient;
	rightView.GetClientRect(&rcRightClient);
	const int clipBottom = (std::min)(
		stripRect.Height(),
		(std::min)(leftOriginY + rcLeftClient.Height(), rightOriginY + rcRightClient.Height()));
	if (clipBottom <= clipTop)
		return;

	const Gdiplus::GraphicsState savedState = graphics.Save();
	graphics.SetClip(Gdiplus::Rect(0, clipTop, stripRect.Width(), clipBottom - clipTop));

	const int dpiY = GetWindowDpiY(splitter.GetSafeHwnd());
	const int borderPx = (std::max)(1, ::MulDiv(1, dpiY, 96));
	const int seamPx = (std::max)(2, ::MulDiv(2, dpiY, 96));
	const int leftLineOffset = (leftLineH >= 4 * borderPx) ? borderPx : 0;
	const int rightLineOffset = (rightLineH >= 4 * borderPx) ? borderPx : 0;

	const float normalWidth = (std::max)(1.0f, (1.25f * static_cast<float>(dpiX)) / 96.0f);
	const float activeWidth = (std::max)(1.5f, (1.85f * static_cast<float>(dpiX)) / 96.0f);

	const Gdiplus::Color normalClr = isDark
		? Gdiplus::Color(220, 142, 148, 158)
		: Gdiplus::Color(225, 124, 130, 140);

	const COLORREF selBorderClr = DeriveBlockBorderColor(
		static_cast<COLORREF>(leftView.GetCachedColors().clrSelDiff), isDark, true);
	const Gdiplus::Color activeClr(
		255, GetRValue(selBorderClr), GetGValue(selBorderClr), GetBValue(selBorderClr));

	Gdiplus::Pen normalPen(normalClr, normalWidth);
	Gdiplus::Pen activePen(activeClr, activeWidth);

	const int currentDiff = pDoc->GetCurrentDiff();
	const float stripW = static_cast<float>(stripRect.Width());

	auto computeMidAndBounds = [borderPx, seamPx](
		const DiffConnectMap::BlockSubLineSpan& span,
		int originY,
		int topMargin,
		int topSub,
		int lineH,
		int lineOffset,
		int& outTopY,
		int& outBottomY,
		float& outMidY)
	{
		const int minY = originY + topMargin;
		const int rawTopY = minY + (span.topSubLine - topSub) * lineH;
		const int rawBottomY = minY + (span.bottomSubLine - topSub) * lineH;
		if (span.isZeroRealLines)
		{
			const int seamTop = (rawTopY > minY) ? (rawTopY + lineOffset) : minY;
			outTopY = seamTop;
			outBottomY = seamTop + seamPx;
			outMidY = static_cast<float>(seamTop) + static_cast<float>(seamPx) * 0.5f;
		}
		else
		{
			outTopY = rawTopY + lineOffset;
			outBottomY = rawBottomY + lineOffset + borderPx;
			outMidY = (static_cast<float>(outTopY) + static_cast<float>(outBottomY)) * 0.5f;
		}
	};

	auto drawOneDiff = [&](int nDiff, Gdiplus::Pen& pen)
	{
		DIFFRANGE diff;
		if (!pDoc->m_diffList.GetDiff(nDiff, diff))
			return;
		if (diff.op == OP_TRIVIAL)
			return;
		if (!DiffConnectMap::ShouldConnectAdjacentPanes(
				pDoc->m_nBuffers,
				diff.op == OP_1STONLY,
				diff.op == OP_3RDONLY,
				leftView.m_nThisPane,
				rightView.m_nThisPane))
		{
			return;
		}

		const auto spanL = ComputeViewBlockSpan(leftView, diff);
		const auto spanR = ComputeViewBlockSpan(rightView, diff);
		if (spanL.isHiddenByFilter || spanR.isHiddenByFilter)
			return;

		int topYL = 0, bottomYL = 0, topYR = 0, bottomYR = 0;
		float midYL = 0.0f, midYR = 0.0f;
		computeMidAndBounds(spanL, leftOriginY, leftTopMargin, leftTopSub, leftLineH, leftLineOffset, topYL, bottomYL, midYL);
		computeMidAndBounds(spanR, rightOriginY, rightTopMargin, rightTopSub, rightLineH, rightLineOffset, topYR, bottomYR, midYR);

		if ((std::max)(bottomYL, bottomYR) < clipTop - leftLineH)
			return;
		if ((std::min)(topYL, topYR) > clipBottom + leftLineH)
			return;

		const auto bz = DiffConnectMap::ComputeClassicBezier(0.0f, stripW, midYL, midYR);
		graphics.DrawBezier(
			&pen,
			Gdiplus::PointF(bz.x0, bz.y0),
			Gdiplus::PointF(bz.x1, bz.y1),
			Gdiplus::PointF(bz.x2, bz.y2),
			Gdiplus::PointF(bz.x3, bz.y3));
	};

	for (int nDiff = pDoc->m_diffList.FirstSignificantDiff();
		nDiff != -1;
		nDiff = pDoc->m_diffList.NextSignificantDiff(nDiff))
	{
		if (nDiff == currentDiff)
			continue;
		drawOneDiff(nDiff, normalPen);
	}

	if (currentDiff >= 0 && currentDiff < pDoc->m_diffList.GetSize() &&
		pDoc->m_diffList.IsDiffSignificant(currentDiff))
	{
		drawOneDiff(currentDiff, activePen);
	}

	graphics.Restore(savedState);
}

} // anonymous namespace

namespace DiffConnectGutter
{

int GetConnectorGapWidth(HWND hWnd)
{
	const int dpiX = GetWindowDpiX(hWnd);
	return (std::max)(18, ::MulDiv(32, dpiX, 96));
}

std::vector<DiffConnectMap::AnchorPair> BuildViewScrollAnchors(
	CMergeEditView& viewA,
	CMergeEditView& viewB)
{
	std::vector<DiffConnectMap::AnchorPair> anchors;
	CMergeDoc* pDoc = viewA.GetDocument();
	if (pDoc == nullptr)
		return anchors;

	const int diffCount = pDoc->m_diffList.GetSize();
	anchors.reserve(static_cast<size_t>(diffCount) * 2 + 2);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 0, 0);

	const int lineCountA = viewA.GetLineCount();
	const int lineCountB = viewB.GetLineCount();
	const int totalSubA = viewA.GetSubLineCount();
	const int totalSubB = viewB.GetSubLineCount();

	auto subAtOrEnd = [](CMergeEditView& v, int line, int lineCount, int totalSub) -> int
	{
		if (line <= 0 || lineCount <= 0)
			return 0;
		if (line >= lineCount)
			return totalSub;
		return v.GetSubLineIndex(line);
	};

	for (int i = 0; i < diffCount; ++i)
	{
		const DIFFRANGE* pDiff = pDoc->m_diffList.DiffRangeAt(i);
		if (pDiff == nullptr)
			continue;

		const int startSubA = subAtOrEnd(viewA, pDiff->dbegin, lineCountA, totalSubA);
		const int startSubB = subAtOrEnd(viewB, pDiff->dbegin, lineCountB, totalSubB);
		DiffConnectMap::AppendMonotonicAnchor(anchors, startSubA, startSubB);

		const int afterLine = pDiff->dend + 1;
		const int endSubA = subAtOrEnd(viewA, afterLine, lineCountA, totalSubA);
		const int endSubB = subAtOrEnd(viewB, afterLine, lineCountB, totalSubB);
		DiffConnectMap::AppendMonotonicAnchor(anchors, endSubA, endSubB);
	}

	DiffConnectMap::AppendMonotonicAnchor(anchors, totalSubA, totalSubB);
	return anchors;
}

std::vector<DiffConnectMap::VirtualAnchor> BuildGroupVirtualAnchors(
	CMergeDoc& doc,
	int nGroup)
{
	std::vector<DiffConnectMap::VirtualAnchor> anchors;
	const int nPanes = std::clamp(doc.m_nBuffers, 1, 3);

	CMergeEditView* views[3] = { nullptr, nullptr, nullptr };
	int lineCounts[3] = { 0, 0, 0 };
	int totalSubs[3] = { 0, 0, 0 };
	for (int p = 0; p < nPanes; ++p)
	{
		views[p] = doc.GetView(nGroup, p);
		if (views[p] == nullptr)
			return anchors;
		lineCounts[p] = views[p]->GetLineCount();
		totalSubs[p] = views[p]->GetSubLineCount();
	}

	auto sampleSubsAtLine = [&](int line) -> std::array<int, 3>
	{
		std::array<int, 3> subs = { 0, 0, 0 };
		for (int p = 0; p < nPanes; ++p)
		{
			if (line <= 0 || lineCounts[p] <= 0)
				subs[p] = 0;
			else if (line >= lineCounts[p])
				subs[p] = totalSubs[p];
			else
				subs[p] = views[p]->GetSubLineIndex(line);
		}
		return subs;
	};

	const int diffCount = doc.m_diffList.GetSize();
	anchors.reserve(static_cast<size_t>(diffCount) * 2 + 2);
	DiffConnectMap::AppendVirtualAnchor(anchors, nPanes, { 0, 0, 0 });

	for (int i = 0; i < diffCount; ++i)
	{
		const DIFFRANGE* pDiff = doc.m_diffList.DiffRangeAt(i);
		if (pDiff == nullptr)
			continue;
		DiffConnectMap::AppendVirtualAnchor(anchors, nPanes, sampleSubsAtLine(pDiff->dbegin));
		DiffConnectMap::AppendVirtualAnchor(anchors, nPanes, sampleSubsAtLine(pDiff->dend + 1));
	}

	DiffConnectMap::AppendVirtualAnchor(anchors, nPanes, { totalSubs[0], totalSubs[1], totalSubs[2] });
	return anchors;
}

int ApparentLineToVirtualSub(
	CMergeDoc& doc,
	int nGroup,
	int apparentLine,
	const std::vector<DiffConnectMap::VirtualAnchor>& anchors)
{
	if (anchors.empty() || apparentLine <= 0)
		return 0;

	const int nPanes = std::clamp(doc.m_nBuffers, 1, 3);
	int bestV = 0;
	for (int p = 0; p < nPanes; ++p)
	{
		CMergeEditView* pView = doc.GetView(nGroup, p);
		if (pView == nullptr)
			continue;
		const int lc = pView->GetLineCount();
		const int uPane = (apparentLine >= lc)
			? pView->GetSubLineCount()
			: pView->GetSubLineIndex(apparentLine);
		bestV = (std::max)(bestV, DiffConnectMap::PaneSubToVirtualSub(p, uPane, anchors));
	}
	return bestV;
}

void DrawConnectorStrip(CDC* pDC, CSplitterWndEx& splitter, const CRect& rect)
{
	if (pDC == nullptr || rect.Width() <= 0 || rect.Height() <= 0)
		return;

	const int nCols = splitter.GetColumnCount();
	const int nRows = splitter.GetRowCount();
	if (nCols < 2 || nRows < 1)
		return;

	// Identify which adjacent column pair flanks this vertical splitter strip.
	int leftCol = -1;
	for (int col = 0; col < nCols - 1; ++col)
	{
		CWnd* pLeftPane = splitter.GetPane(0, col);
		CWnd* pRightPane = splitter.GetPane(0, col + 1);
		if (pLeftPane == nullptr || pRightPane == nullptr ||
			!::IsWindow(pLeftPane->GetSafeHwnd()) || !::IsWindow(pRightPane->GetSafeHwnd()))
		{
			continue;
		}
		CRect rcLeft, rcRight;
		pLeftPane->GetWindowRect(&rcLeft);
		pRightPane->GetWindowRect(&rcRight);
		splitter.ScreenToClient(&rcLeft);
		splitter.ScreenToClient(&rcRight);
		if (rect.left >= rcLeft.right - 4 && rect.right <= rcRight.left + 4)
		{
			leftCol = col;
			break;
		}
	}

	const int w = rect.Width();
	const int h = rect.Height();

	CDC memDC;
	if (!memDC.CreateCompatibleDC(pDC))
		return;
	CBitmap bmp;
	if (!bmp.CreateCompatibleBitmap(pDC, w, h))
		return;
	CBitmap* pOldBmp = memDC.SelectObject(&bmp);

	bool isDark = DarkMode::isEnabled();
	if (leftCol >= 0)
	{
		auto* pSampleView = dynamic_cast<CMergeEditView*>(splitter.GetPane(0, leftCol));
		if (pSampleView != nullptr)
			isDark = IsColorDark(static_cast<COLORREF>(pSampleView->GetColor(COLORINDEX_WHITESPACE)));
	}

	const COLORREF clrChannelBg = isDark ? RGB(37, 37, 39) : RGB(236, 236, 239);
	const COLORREF clrEdgeLine = isDark ? RGB(62, 62, 66) : RGB(208, 208, 214);

	memDC.FillSolidRect(0, 0, w, h, clrChannelBg);
	memDC.FillSolidRect(0, 0, 1, h, clrEdgeLine);
	if (w > 1)
		memDC.FillSolidRect(w - 1, 0, 1, h, clrEdgeLine);

	if (leftCol >= 0)
	{
		const int dpiX = GetWindowDpiX(splitter.GetSafeHwnd());
		Gdiplus::Graphics graphics(memDC.GetSafeHdc());
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

		for (int row = 0; row < nRows; ++row)
		{
			auto* pLeftView = dynamic_cast<CMergeEditView*>(splitter.GetPane(row, leftCol));
			auto* pRightView = dynamic_cast<CMergeEditView*>(splitter.GetPane(row, leftCol + 1));
			if (pLeftView != nullptr && pRightView != nullptr)
			{
				DrawRowPairConnectors(graphics, *pLeftView, *pRightView, splitter, rect, dpiX, isDark);
			}
		}
	}

	pDC->BitBlt(rect.left, rect.top, w, h, &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}

void DrawPaneDiffBorders(CDC* pCacheDC, CMergeEditView& view, const CRect& rcClient)
{
	if (pCacheDC == nullptr || rcClient.Width() <= 0 || rcClient.Height() <= 0)
		return;

	CMergeDoc* pDoc = view.GetDocument();
	if (pDoc == nullptr)
		return;

	const int topMargin = view.GetTopMarginHeight();
	const int lineH = (std::max)(1, view.GetLineHeight());
	const int topSub = view.GetTopSubLine();
	const int paneW = rcClient.Width();
	const int paneH = rcClient.Height();
	if (paneH <= topMargin)
		return;

	const bool isDark = IsColorDark(static_cast<COLORREF>(view.GetColor(COLORINDEX_WHITESPACE)));
	const int dpiX = GetWindowDpiX(view.GetSafeHwnd());
	const int dpiY = GetWindowDpiY(view.GetSafeHwnd());
	const int borderPx = (std::max)(1, ::MulDiv(1, dpiY, 96));
	const int focusPx = (std::max)(borderPx, ::MulDiv(2, dpiY, 96));
	const int seamPx = (std::max)(2, ::MulDiv(2, dpiY, 96));
	// Shift horizontal diff borders into the top leading band of each line so
	// underscores ('_') and descenders on the bottom row of a line stay unobstructed.
	const int lineOffset = (lineH >= 4 * borderPx) ? borderPx : 0;
	const int accentBarPx = (std::max)(2, ::MulDiv(3, dpiX, 96));

	const int currentDiff = pDoc->GetCurrentDiff();
	const int paneIndex = view.m_nThisPane;
	const int paneCount = pDoc->m_nBuffers;

	const int savedDC = pCacheDC->SaveDC();
	pCacheDC->IntersectClipRect(0, topMargin, paneW, paneH);

	auto drawDiffFrame = [&](int nDiff, bool isSelected)
	{
		DIFFRANGE diff;
		if (!pDoc->m_diffList.GetDiff(nDiff, diff))
			return;
		if (diff.op == OP_TRIVIAL)
			return;
		if (!DiffConnectMap::ShouldShowDiffBlockOnPane(
				paneCount,
				diff.op == OP_1STONLY,
				diff.op == OP_3RDONLY,
				paneIndex))
		{
			return;
		}

		const auto span = ComputeViewBlockSpan(view, diff);
		if (span.isHiddenByFilter)
			return;

		const int yTop = topMargin + (span.topSubLine - topSub) * lineH;
		const int yBottom = topMargin + (span.bottomSubLine - topSub) * lineH;
		if (yBottom + lineOffset + borderPx < topMargin - seamPx || yTop > paneH + seamPx)
			return;

		const COLORREF baseFill = GetDiffBaseFillColor(view, diff, isSelected);
		const COLORREF borderClr = DeriveBlockBorderColor(baseFill, isDark, isSelected);

		if (span.isZeroRealLines)
		{
			const int seamH = isSelected ? focusPx : seamPx;
			const int seamTop = (yTop > topMargin) ? (yTop + lineOffset) : topMargin;
			pCacheDC->FillSolidRect(0, seamTop, paneW, seamH, borderClr);
		}
		else
		{
			const int frameTop = yTop + lineOffset;
			const int frameBottomLineY = yBottom + lineOffset;
			const int frameH = (std::max)(borderPx, (frameBottomLineY + borderPx) - frameTop);
			pCacheDC->FillSolidRect(0, frameTop, paneW, borderPx, borderClr);
			pCacheDC->FillSolidRect(0, frameBottomLineY, paneW, borderPx, borderClr);

			if (paneIndex == 0)
			{
				pCacheDC->FillSolidRect(0, frameTop, accentBarPx, frameH, borderClr);
			}
			else if (paneIndex == paneCount - 1)
			{
				pCacheDC->FillSolidRect(
					(std::max)(0, paneW - accentBarPx), frameTop, accentBarPx, frameH, borderClr);
			}
		}
	};

	for (int nDiff = pDoc->m_diffList.FirstSignificantDiff();
		nDiff != -1;
		nDiff = pDoc->m_diffList.NextSignificantDiff(nDiff))
	{
		if (nDiff == currentDiff)
			continue;
		drawDiffFrame(nDiff, false);
	}

	if (currentDiff >= 0 && currentDiff < pDoc->m_diffList.GetSize() &&
		pDoc->m_diffList.IsDiffSignificant(currentDiff))
	{
		drawDiffFrame(currentDiff, true);
	}

	pCacheDC->RestoreDC(savedDC);
}

} // namespace DiffConnectGutter
