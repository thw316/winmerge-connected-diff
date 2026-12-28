/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  HexLocationView.cpp
 *
 * @brief Implementation of CHexLocationView for binary file comparison.
 */

#include "StdAfx.h"
#include "HexLocationView.h"
#include "HexMergeDoc.h"
#include "HexMergeFrm.h"
#include "HexMergeView.h"
#include "Merge.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "SyntaxColors.h"
#include "Bitmap.h"
#include "memdc.h"
#include "BCMenu.h"
#include "cecolor.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static bool TryGetOptionalColor(const COptionsMgr* pOptionsMgr, const String& optKey, COLORREF& outColor)
{
	if (pOptionsMgr != nullptr)
	{
		const auto& val = pOptionsMgr->Get(optKey);
		if (val.GetType() == varprop::VT_INT)
		{
			const uint32_t clr = static_cast<uint32_t>(val.GetInt());
			if (clr != 0xffffffffu)
			{
				outColor = static_cast<COLORREF>(clr);
				return true;
			}
		}
	}
	return false;
}

static COLORREF ResolveOptionalColor(const COptionsMgr* pOptionsMgr, const String& optKey, COLORREF fallback)
{
	COLORREF configured = fallback;
	return TryGetOptionalColor(pOptionsMgr, optKey, configured) ? configured : fallback;
}

/** @brief Base size of empty frame above and below bars (at 96 DPI). */
static constexpr int BASE_Y_OFFSET = 5;
/** @brief Max pixels in view per hex row in file. */
static constexpr double MAX_LINEPIX = 4.0;
/** @brief Base half-height of selected difference marker (at 96 DPI). */
static constexpr int BASE_DIFFMARKER_HALF = 3;
/** @brief Base width of selected difference marker (at 96 DPI). */
static constexpr int BASE_DIFFMARKER_WIDTH = 6;
/** @brief Base minimum height of the visible area indicator (at 96 DPI). */
static constexpr int BASE_INDICATOR_MIN_HEIGHT = 2;

static constexpr UINT ID_HEXLOC_GOTO_OFFSET = 1;

static bool IsColorDark(COLORREF clrBackground)
{
	return !(GetRValue(clrBackground) >= 0x80 || GetGValue(clrBackground) >= 0x80 || GetBValue(clrBackground) >= 0x80);
}

/////////////////////////////////////////////////////////////////////////////
// CHexLocationView

IMPLEMENT_DYNCREATE(CHexLocationView, CView)

CHexLocationView::CHexLocationView()
	: m_hwndFrame(nullptr)
	, m_currentSize(0, 0)
	, m_visibleTop(-1)
	, m_visibleBottom(-1)
	, m_bDrawn(false)
	, m_bRecalculateBlocks(true)
	, m_bContentDirty(false)
	, m_cachedLengths{ 0, 0, 0 }
	, m_cachedBytesPerLine(0)
	, m_cachedSelected(false)
	, m_cachedSelStart(0)
	, m_cachedSelEnd(0)
{
}

CHexLocationView::~CHexLocationView()
{
}

BEGIN_MESSAGE_MAP(CHexLocationView, CView)
	//{{AFX_MSG_MAP(CHexLocationView)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEACTIVATE()
	ON_WM_MOUSEWHEEL()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_CONTEXTMENU()
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

CHexMergeDoc* CHexLocationView::GetDocument()
{
	ASSERT(m_pDocument == nullptr || m_pDocument->IsKindOf(RUNTIME_CLASS(CHexMergeDoc)));
	return static_cast<CHexMergeDoc*>(m_pDocument);
}

int CHexLocationView::GetYOffset() const
{
	CClientDC dc(const_cast<CHexLocationView*>(this));
	const int lpy = dc.GetDeviceCaps(LOGPIXELSY);
	return MulDiv(BASE_Y_OFFSET, lpy, 96);
}

void CHexLocationView::ForceRecalculate()
{
	m_bRecalculateBlocks = true;
	m_bContentDirty = false;
	if (GetSafeHwnd() != nullptr)
		Invalidate(FALSE);
}

void CHexLocationView::MarkContentDirty()
{
	m_bContentDirty = true;
}

void CHexLocationView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	UNREFERENCED_PARAMETER(pSender);
	UNREFERENCED_PARAMETER(lHint);
	UNREFERENCED_PARAMETER(pHint);

	ForceRecalculate();
}

BOOL CHexLocationView::OnEraseBkgnd(CDC* /*pDC*/)
{
	return FALSE;
}

COLORREF CHexLocationView::GetBackgroundColor()
{
	SyntaxColors* pSyntaxColors = theApp.GetMainSyntaxColors();
	COLORREF clrBackground = (pSyntaxColors != nullptr)
		? pSyntaxColors->GetColor(COLORINDEX_BKGND)
		: GetSysColor(COLOR_WINDOW);

	if (!IsColorDark(clrBackground))
	{
		return RGB(
			(std::max)(GetRValue(clrBackground) - 24, 0),
			(std::max)(GetGValue(clrBackground) - 24, 0),
			(std::max)(GetBValue(clrBackground) - 12, 0));
	}
	return RGB(
		(std::min)(GetRValue(clrBackground) + 20, 255),
		(std::min)(GetGValue(clrBackground) + 20, 255),
		(std::min)(GetBValue(clrBackground) + 32, 255));
}

void CHexLocationView::DrawBackground(CDC* pDC)
{
	CBrush backBrush(GetBackgroundColor());
	CBrush* pOldBrush = pDC->SelectObject(&backBrush);

	CRect rect;
	pDC->GetClipBox(&rect);
	pDC->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);

	pDC->SelectObject(pOldBrush);
}

void CHexLocationView::CalculateBars(const CRect& rc)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return;

	const int nBuffers = pDoc->m_nBuffers;
	const int w = rc.Width() / (nBuffers * 2);
	const int margin = (rc.Width() - w * nBuffers) / (nBuffers + 1);
	for (int pane = 0; pane < nBuffers; ++pane)
	{
		m_bar[pane].left = pane * (w + margin) + margin;
		m_bar[pane].right = m_bar[pane].left + w;
	}

	size_t maxLen = 0;
	int bpl = 16;
	for (int pane = 0; pane < nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView != nullptr && pView->GetInterface() != nullptr)
		{
			maxLen = (std::max)(maxLen, pView->GetLength());
			if (pane == 0)
			{
				const IHexEditorWindow::Settings* settings = pView->GetInterface()->get_settings();
				if (settings != nullptr && settings->iBytesPerLine > 0)
					bpl = settings->iBytesPerLine;
			}
		}
	}

	const int yOffset = GetYOffset();
	m_metrics = HexLocationMap::ComputeMetrics(maxLen, bpl, rc.Height(), yOffset, MAX_LINEPIX);

	for (int pane = 0; pane < nBuffers; ++pane)
	{
		m_bar[pane].top = m_metrics.barTop;
		m_bar[pane].bottom = m_metrics.barBottom;
	}
}

void CHexLocationView::CalculateBlocks()
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return;

	HexLocationMap::BufferSlice slices[3];
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView != nullptr && pView->GetInterface() != nullptr)
		{
			const size_t len = pView->GetLength();
			slices[pane].length = len;
			slices[pane].data = (len > 0) ? pView->GetBuffer(len) : nullptr;
			m_cachedLengths[pane] = len;
		}
		else
		{
			slices[pane] = {};
			m_cachedLengths[pane] = 0;
		}
	}

	m_cachedBytesPerLine = m_metrics.bytesPerLine;
	HexLocationMap::BuildDiffSpans(slices, pDoc->m_nBuffers, m_metrics, GetYOffset(), m_diffSpans);
	m_bRecalculateBlocks = false;
	m_bContentDirty = false;
}

bool CHexLocationView::GetSelectedDiffRange(size_t& selStart, size_t& selEnd) const
{
	CHexMergeDoc* pDoc = const_cast<CHexLocationView*>(this)->GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return false;

	CHexMergeView* pActiveView = pDoc->GetActiveMergeView();
	if (pActiveView == nullptr || pActiveView->GetInterface() == nullptr)
		return false;

	const IHexEditorWindow::Status* status = pActiveView->GetInterface()->get_status();
	if (status == nullptr || !status->bSelected)
		return false;

	selStart = (std::min)(status->iStartOfSelection, status->iEndOfSelection);
	selEnd = (std::max)(status->iStartOfSelection, status->iEndOfSelection);

	// Only treat the selection as a selected diff when the selected bytes actually differ.
	HexLocationMap::BufferSlice slices[3];
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView != nullptr && pView->GetInterface() != nullptr)
		{
			const size_t len = pView->GetLength();
			slices[pane].length = len;
			slices[pane].data = (len > 0) ? pView->GetBuffer(len) : nullptr;
		}
	}

	const size_t rangeEnd = (selEnd < SIZE_MAX) ? (selEnd + 1) : selEnd;
	if (pDoc->m_nBuffers == 2)
		return HexLocationMap::RangeDiffers(slices[0], slices[1], selStart, rangeEnd);

	return HexLocationMap::RangeDiffers(slices[0], slices[1], selStart, rangeEnd) ||
		HexLocationMap::RangeDiffers(slices[1], slices[2], selStart, rangeEnd);
}

void CHexLocationView::OnDraw(CDC* pDC)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2 || pDoc->GetView(0) == nullptr)
		return;

	CRect rc;
	GetClientRect(&rc);
	if (rc.IsRectEmpty())
		return;

	CMyMemDC dc(pDC, &rc);

	CalculateBars(rc);
	DrawBackground(&dc);

	COLORREF clrFace = GetBackgroundColor();
	COLORREF clrShadow = GetSysColor(COLOR_BTNSHADOW);
	COLORREF clrShadow2 = CEColor::GetIntermediateColor(clrFace, clrShadow, 0.9f);
	COLORREF clrShadow3 = CEColor::GetIntermediateColor(clrFace, clrShadow2, 0.5f);
	COLORREF clrShadow4 = CEColor::GetIntermediateColor(clrFace, clrShadow3, 0.5f);
	COLORREF clrShadow5 = CEColor::GetIntermediateColor(clrFace, clrShadow4, 0.5f);

	SyntaxColors* pSyntaxColors = theApp.GetMainSyntaxColors();
	COLORREF clrBarBg = (pSyntaxColors != nullptr)
		? pSyntaxColors->GetColor(COLORINDEX_BKGND)
		: GetSysColor(COLOR_WINDOW);

	// Draw bar outlines
	CPen* pOldPen = static_cast<CPen*>(dc.SelectStockObject(NULL_PEN));
	CBrush barBrush(clrBarBg);
	CBrush* pOldBrush = dc.SelectObject(&barBrush);
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		dc.Rectangle(m_bar[pane]);

		CRect rect = m_bar[pane];
		rect.InflateRect(1, 1);
		dc.Draw3dRect(rect, clrShadow5, clrShadow4);
		rect.InflateRect(-1, -1);
		dc.Draw3dRect(rect, clrShadow3, clrShadow2);
	}
	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);

	if (m_bRecalculateBlocks || m_bContentDirty)
		CalculateBlocks();

	COptionsMgr* pOptionsMgr = GetOptionsMgr();
	const COLORREF clrDiff = ResolveOptionalColor(
		pOptionsMgr, _T("Settings/LocationPaneDiffColor"),
		static_cast<COLORREF>(pOptionsMgr->GetInt(OPT_CLR_DIFF)));
	const COLORREF clrDeleted = ResolveOptionalColor(
		pOptionsMgr, _T("Settings/LocationPaneDiffDeletedColor"),
		static_cast<COLORREF>(pOptionsMgr->GetInt(OPT_CLR_DIFF_DELETED)));
	const COLORREF clrSelDiff = ResolveOptionalColor(
		pOptionsMgr, _T("Settings/LocationPaneSelectedDiffColor"),
		static_cast<COLORREF>(pOptionsMgr->GetInt(OPT_CLR_SELECTED_DIFF)));
	COLORREF clrFocusRing = 0;
	const bool bHasFocusRing = TryGetOptionalColor(
		pOptionsMgr, _T("Settings/SemanticFocusColor"), clrFocusRing);
	const int dpiY = dc.GetDeviceCaps(LOGPIXELSY);
	const int minOverviewPx = bHasFocusRing
		? (std::max)(3, ::MulDiv(3, (dpiY > 0) ? dpiY : 96, 96))
		: 1;
	const int yOffset = GetYOffset();
	const int barMaxY = yOffset + m_metrics.barHeight;

	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		for (const auto& span : m_diffSpans[pane])
		{
			const COLORREF cr = (span.kind == HexLocationMap::DiffKind::Missing) ? clrDeleted : clrDiff;
			CRect r(m_bar[pane].left, span.topY, m_bar[pane].right, span.bottomY);
			if (r.Height() < minOverviewPx)
				r.bottom = (std::min)(static_cast<long>(barMaxY), r.top + minOverviewPx);
			DrawRect(&dc, r, cr, false);
		}
	}

	// Highlight selected difference and draw selection markers
	size_t selStart = 0;
	size_t selEnd = 0;
	if (m_metrics.totalLines > 0 && GetSelectedDiffRange(selStart, selEnd))
	{
		const uint64_t bpl = static_cast<uint64_t>(m_metrics.bytesPerLine);
		const uint64_t startLine = selStart / bpl;
		const uint64_t endLine = (selEnd / bpl) + 1;
		int topY = static_cast<int>(startLine * m_metrics.lineInPix + yOffset);
		int bottomY = static_cast<int>(endLine * m_metrics.lineInPix + yOffset);
		topY = (std::clamp)(topY, yOffset, (std::max)(yOffset, barMaxY - 1));
		bottomY = (std::min)(barMaxY, (std::max)(bottomY, topY + minOverviewPx));
		if (bottomY - topY < minOverviewPx)
			topY = (std::max)(yOffset, bottomY - minOverviewPx);

		for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
		{
			CRect r(m_bar[pane].left, topY, m_bar[pane].right, bottomY);
			DrawRect(&dc, r, clrSelDiff, false);
			if (bHasFocusRing)
			{
				CRect focusRect(r);
				focusRect.DeflateRect(1, 0);
				if (focusRect.Width() > 0)
				{
					if (focusRect.Height() < minOverviewPx)
						focusRect.bottom = (std::min)(static_cast<long>(barMaxY), focusRect.top + minOverviewPx);
					dc.Draw3dRect(focusRect, clrFocusRing, clrFocusRing);
				}
			}
		}
		DrawDiffMarker(&dc, topY);
	}

	// Cache current selection state
	if (CHexMergeView* pActiveView = pDoc->GetActiveMergeView())
	{
		if (IHexEditorWindow* pif = pActiveView->GetInterface())
		{
			if (const IHexEditorWindow::Status* st = pif->get_status())
			{
				m_cachedSelected = st->bSelected;
				m_cachedSelStart = st->iStartOfSelection;
				m_cachedSelEnd = st->iEndOfSelection;
			}
		}
	}

	m_pSavedBackgroundBitmap.reset(CopyRectToBitmap(&dc, rc));

	m_visibleTop = -1;
	m_visibleBottom = -1;
	DrawVisibleAreaRect(&dc);

	m_bDrawn = true;
}

void CHexLocationView::DrawRect(CDC* pDC, const CRect& r, COLORREF cr, bool bSelected)
{
	if (cr != CLR_NONE && cr != GetSysColor(COLOR_WINDOW))
	{
		CRect drawRect(r);
		drawRect.DeflateRect(1, 0);
		if (drawRect.Width() <= 0)
			return;
		if (drawRect.Height() < 1)
			++drawRect.bottom;

		pDC->FillSolidRect(drawRect, cr);
		CRect topEdge(drawRect.left, drawRect.top, drawRect.right, drawRect.top + 1);
		pDC->FillSolidRect(topEdge, CEColor::GetDarkenColor(cr, 0.96f));
		CRect bottomEdge(drawRect.left, drawRect.bottom - 1, drawRect.right, drawRect.bottom);
		pDC->FillSolidRect(bottomEdge, CEColor::GetDarkenColor(cr, 0.91f));

		if (bSelected)
			DrawDiffMarker(pDC, r.top);
	}
}

void CHexLocationView::DrawDiffMarker(CDC* pDC, int yCoord)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return;

	const int lpx = pDC->GetDeviceCaps(LOGPIXELSX);
	const int lpy = pDC->GetDeviceCaps(LOGPIXELSY);
	const int markerWidth = MulDiv(BASE_DIFFMARKER_WIDTH, lpx, 96);
	const int markerHalf = MulDiv(BASE_DIFFMARKER_HALF, lpy, 96);
	const int nBuffers = pDoc->m_nBuffers;

	CPoint points[3];
	points[0].x = m_bar[0].left - markerWidth - 1;
	points[0].y = yCoord - markerHalf;
	points[1].x = m_bar[0].left - 1;
	points[1].y = yCoord;
	points[2].x = m_bar[0].left - markerWidth - 1;
	points[2].y = yCoord + markerHalf;

	const COLORREF clrBlue = ResolveOptionalColor(
		GetOptionsMgr(), _T("Settings/SemanticFocusColor"), GetSysColor(COLOR_ACTIVECAPTION));
	CPen penDarkBlue(PS_SOLID, 0, CEColor::GetDarkenColor(clrBlue, 0.9f));
	CPen* pOldPen = pDC->SelectObject(&penDarkBlue);
	CBrush brushBlue(clrBlue);
	CBrush* pOldBrush = pDC->SelectObject(&brushBlue);

	pDC->SetPolyFillMode(WINDING);
	pDC->Polygon(points, 3);

	points[0].x = m_bar[nBuffers - 1].right + 1 + markerWidth;
	points[1].x = m_bar[nBuffers - 1].right + 1;
	points[2].x = m_bar[nBuffers - 1].right + 1 + markerWidth;
	pDC->Polygon(points, 3);

	pDC->SelectObject(pOldBrush);
	pDC->SelectObject(pOldPen);
}

CHexMergeView* CHexLocationView::GetReferenceView() const
{
	CHexMergeDoc* pDoc = const_cast<CHexLocationView*>(this)->GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return nullptr;

	CHexMergeView* pBest = nullptr;
	size_t maxLen = 0;
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView == nullptr || pView->GetInterface() == nullptr)
			continue;
		const size_t len = pView->GetLength();
		if (pBest == nullptr || len > maxLen)
		{
			pBest = pView;
			maxLen = len;
		}
	}
	return pBest;
}

bool CHexLocationView::GetVisibleLineRange(int64_t& topLine, int64_t& bottomLine) const
{
	CHexMergeDoc* pDoc = const_cast<CHexLocationView*>(this)->GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2 || m_metrics.totalLines == 0)
		return false;

	CHexMergeView* pView = GetReferenceView();
	if (pView == nullptr || pView->GetInterface() == nullptr)
		return false;

	const IHexEditorWindow::Status* status = pView->GetInterface()->get_status();
	if (status == nullptr)
		return false;

	SCROLLINFO si = { sizeof(SCROLLINFO) };
	if (!pView->GetScrollInfo(SB_VERT, &si, SIF_ALL | SIF_DISABLENOSCROLL))
		return false;

	topLine = (std::max)(int64_t{ 0 }, status->iVscrollPos64);

	int64_t pageLines = static_cast<int64_t>(si.nPage);
	if (pageLines <= 0)
		pageLines = static_cast<int64_t>(m_metrics.totalLines);
	else if (si.nMax > 0 && status->iVscrollMax64 > si.nMax)
	{
		// Scale nPage when heksedit downscales 64-bit scroll coordinates to 32-bit SCROLLINFO.
		const double scale = static_cast<double>(status->iVscrollMax64) / static_cast<double>(si.nMax);
		pageLines = (std::max)(int64_t{ 1 }, static_cast<int64_t>(std::llround(pageLines * scale)));
	}

	bottomLine = (std::min)(static_cast<int64_t>(m_metrics.totalLines), topLine + pageLines);
	return true;
}

bool CHexLocationView::ComputeVisibleAreaCoords(CDC* pDC, int& topCoord, int& bottomCoord) const
{
	if (m_metrics.totalLines == 0 || m_metrics.barHeight <= 0)
		return false;

	int64_t topLine = 0;
	int64_t bottomLine = 0;
	if (!GetVisibleLineRange(topLine, bottomLine))
		return false;

	const int lpy = pDC->GetDeviceCaps(LOGPIXELSY);
	const int yOffset = GetYOffset();
	const int minHeight = (std::max)(2, MulDiv(BASE_INDICATOR_MIN_HEIGHT, lpy, 96));

	CRect rc;
	GetClientRect(&rc);

	int nTopCoord = static_cast<int>(yOffset + static_cast<double>(topLine) * m_metrics.lineInPix);
	int nBottomCoord = static_cast<int>(yOffset + static_cast<double>(bottomLine) * m_metrics.lineInPix);

	const int barBottom = (std::min)(yOffset + m_metrics.barHeight, rc.Height() - yOffset);
	nTopCoord = (std::clamp)(nTopCoord, yOffset, (std::max)(yOffset, barBottom - 1));
	nBottomCoord = (std::min)(nBottomCoord, barBottom);

	if (nBottomCoord - nTopCoord < minHeight)
	{
		if (nTopCoord < yOffset + 20)
			nBottomCoord = (std::min)(barBottom, nTopCoord + minHeight);
		else
			nBottomCoord = nTopCoord + minHeight;
	}

	topCoord = nTopCoord;
	bottomCoord = nBottomCoord;
	return true;
}

void CHexLocationView::DrawVisibleAreaRect(CDC* pClientDC)
{
	int nTopCoord = 0;
	int nBottomCoord = 0;
	if (!ComputeVisibleAreaCoords(pClientDC, nTopCoord, nBottomCoord))
		return;

	const int lpx = pClientDC->GetDeviceCaps(LOGPIXELSX);
	auto pointToPixel = [lpx](int point) { return MulDiv(point, lpx, 72); };

	CRect rc;
	GetClientRect(&rc);

	m_visibleTop = nTopCoord;
	m_visibleBottom = nBottomCoord;

	CRect rcVisibleArea(2, m_visibleTop, rc.right - 2, m_visibleBottom);
	if (rcVisibleArea.Width() <= 0 || rcVisibleArea.Height() <= 0)
		return;

	std::unique_ptr<CBitmap> pBitmap(CopyRectToBitmap(pClientDC, rcVisibleArea));
	if (!pBitmap)
		return;
	std::unique_ptr<CBitmap> pDarkenedBitmap(GetDarkenedBitmap(pClientDC, pBitmap.get(), pointToPixel(3), IsColorDark(GetBackgroundColor())));
	if (pDarkenedBitmap)
		DrawBitmap(pClientDC, rcVisibleArea.left, rcVisibleArea.top, pDarkenedBitmap.get());
}

void CHexLocationView::UpdateVisiblePos()
{
	if (!m_bDrawn || m_pSavedBackgroundBitmap == nullptr || m_metrics.totalLines == 0)
		return;

	CClientDC dc(this);
	int nTopCoord = 0;
	int nBottomCoord = 0;
	if (!ComputeVisibleAreaCoords(&dc, nTopCoord, nBottomCoord))
		return;

	if (m_visibleTop == nTopCoord && m_visibleBottom == nBottomCoord)
		return;

	CMyMemDC dcMem(&dc);
	DrawBitmap(&dcMem, 0, 0, m_pSavedBackgroundBitmap.get());
	DrawVisibleAreaRect(&dcMem);
}

void CHexLocationView::SyncState()
{
	if (GetSafeHwnd() == nullptr || !IsWindowVisible())
		return;

	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return;

	bool bNeedRecalc = m_bRecalculateBlocks || m_bContentDirty;
	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView == nullptr || pView->GetInterface() == nullptr)
			return;
		if (pView->GetLength() != m_cachedLengths[pane])
			bNeedRecalc = true;
	}

	const IHexEditorWindow::Settings* settings = pDoc->GetView(0)->GetInterface()->get_settings();
	const int bpl = (settings != nullptr && settings->iBytesPerLine > 0) ? settings->iBytesPerLine : 16;
	if (bpl != m_cachedBytesPerLine)
		bNeedRecalc = true;

	if (bNeedRecalc)
	{
		ForceRecalculate();
		return;
	}

	if (CHexMergeView* pActiveView = pDoc->GetActiveMergeView())
	{
		if (const IHexEditorWindow::Status* st = pActiveView->GetInterface()->get_status())
		{
			if (st->bSelected != m_cachedSelected ||
				st->iStartOfSelection != m_cachedSelStart ||
				st->iEndOfSelection != m_cachedSelEnd)
			{
				Invalidate(FALSE);
				return;
			}
		}
	}

	UpdateVisiblePos();
}

void CHexLocationView::ScrollToYPos(int yPos)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2 || m_metrics.totalLines == 0 || m_metrics.barHeight <= 0)
		return;

	CHexMergeView* pRefView = GetReferenceView();
	if (pRefView == nullptr || pRefView->GetInterface() == nullptr)
		return;

	SCROLLINFO si = { sizeof(SCROLLINFO) };
	if (!pRefView->GetScrollInfo(SB_VERT, &si, SIF_ALL | SIF_DISABLENOSCROLL))
		return;

	const int yOffset = GetYOffset();
	const double frac = (std::clamp)(
		static_cast<double>(yPos - yOffset) / static_cast<double>(m_metrics.barHeight),
		0.0, 1.0);

	const int64_t totalRange = static_cast<int64_t>(si.nMax) - static_cast<int64_t>(si.nMin) + 1;
	const int64_t page = static_cast<int64_t>(si.nPage);
	const int64_t maxPos = (std::max)(static_cast<int64_t>(si.nMin),
		static_cast<int64_t>(si.nMax) - (page > 0 ? page - 1 : 0));

	int64_t targetPos = static_cast<int64_t>(si.nMin) +
		static_cast<int64_t>(std::llround(frac * static_cast<double>(totalRange))) - (page / 2);
	targetPos = (std::clamp)(targetPos, static_cast<int64_t>(si.nMin), maxPos);

	si.fMask = SIF_POS | SIF_TRACKPOS;
	si.nPos = static_cast<int>(targetPos);
	si.nTrackPos = static_cast<int>(targetPos);

	for (int pane = 0; pane < pDoc->m_nBuffers; ++pane)
	{
		CHexMergeView* pView = pDoc->GetView(pane);
		if (pView != nullptr)
		{
			pView->SetScrollInfo(SB_VERT, &si);
			pView->SendMessage(WM_VSCROLL, MAKEWPARAM(SB_THUMBTRACK, si.nTrackPos), 0);
		}
	}

	if (CSplitterWndEx* pSplitter = static_cast<CSplitterWndEx*>(pRefView->GetParentSplitter(pRefView, TRUE)))
	{
		const int nCols = pSplitter->GetColumnCount();
		if (nCols > 0)
		{
			if (CScrollBar* pBar = pSplitter->GetScrollBarCtrl(pSplitter->GetPane(0, nCols - 1), SB_VERT))
				pBar->SetScrollInfo(&si);
		}
	}

	UpdateVisiblePos();
}

void CHexLocationView::OnLButtonDown(UINT nFlags, CPoint point)
{
	SetCapture();
	ScrollToYPos(point.y);
	CView::OnLButtonDown(nFlags, point);
}

void CHexLocationView::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (GetCapture() == this)
		ReleaseCapture();
	CView::OnLButtonUp(nFlags, point);
}

void CHexLocationView::OnMouseMove(UINT nFlags, CPoint point)
{
	if (GetCapture() == this)
		ScrollToYPos(point.y);
	CView::OnMouseMove(nFlags, point);
}

int CHexLocationView::OnMouseActivate(CWnd* /*pDesktopWnd*/, UINT /*nHitTest*/, UINT /*message*/)
{
	return MA_NOACTIVATE;
}

BOOL CHexLocationView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc != nullptr)
	{
		if (CHexMergeView* pView = pDoc->GetActiveMergeView())
		{
			return static_cast<BOOL>(pView->SendMessage(WM_MOUSEWHEEL,
				MAKEWPARAM(nFlags, zDelta), MAKELPARAM(pt.x, pt.y)));
		}
	}
	return CView::OnMouseWheel(nFlags, zDelta, pt);
}

void CHexLocationView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	ScrollToYPos(point.y);
	CView::OnLButtonDblClk(nFlags, point);
}

void CHexLocationView::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
	CHexMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || pDoc->m_nBuffers < 2)
		return;

	if (point.x == -1 && point.y == -1)
	{
		CRect rect;
		GetClientRect(&rect);
		ClientToScreen(&rect);
		point = rect.TopLeft();
		point.Offset(5, 5);
	}

	CPoint ptClient = point;
	ScreenToClient(&ptClient);

	BCMenu menu;
	menu.CreatePopupMenu();

	const int yOffset = GetYOffset();
	const bool inBarArea = (m_metrics.totalLines > 0 && m_metrics.barHeight > 0 &&
		ptClient.y >= m_metrics.barTop && ptClient.y <= m_metrics.barBottom);

	if (inBarArea)
	{
		const double frac = (std::clamp)(
			static_cast<double>(ptClient.y - yOffset) / static_cast<double>(m_metrics.barHeight),
			0.0, 1.0);
		const uint64_t line = (std::min)(m_metrics.totalLines - 1,
			static_cast<uint64_t>(std::floor(frac * static_cast<double>(m_metrics.totalLines))));
		const uint64_t offset = line * static_cast<uint64_t>(m_metrics.bytesPerLine);
		const String strOffset = strutils::format(_T("0x%llX"), static_cast<unsigned long long>(offset));
		const String strGotoOffset = strutils::format_string1(_("G&o to Offset %1"), strOffset);
		menu.AppendMenu(MF_STRING, ID_HEXLOC_GOTO_OFFSET, strGotoOffset.c_str());
	}

	const String strGoto = _("G&o to...");
	menu.AppendMenu(MF_STRING, ID_EDIT_WMGOTO, strGoto.c_str());

	const int cmd = menu.TrackPopupMenu(
		TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD,
		point.x, point.y, AfxGetMainWnd());

	if (cmd == static_cast<int>(ID_HEXLOC_GOTO_OFFSET))
	{
		ScrollToYPos(ptClient.y);
	}
	else if (cmd == ID_EDIT_WMGOTO)
	{
		if (CHexMergeView* pView = pDoc->GetActiveMergeView())
			pView->SendMessage(WM_COMMAND, ID_EDIT_WMGOTO);
	}
}

void CHexLocationView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);

	if (cy != m_currentSize.cy)
		m_bRecalculateBlocks = true;

	if (cx != m_currentSize.cx && m_hwndFrame != nullptr)
		::PostMessage(m_hwndFrame, MSG_STORE_PANESIZES, 0, 0);

	m_currentSize.cx = cx;
	m_currentSize.cy = cy;
}
