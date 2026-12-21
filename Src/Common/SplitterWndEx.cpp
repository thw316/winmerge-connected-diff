//////////////////////////////////////////////////////////////////////
/** 
 * @file  SplitterWndEx.cpp
 *
 * @brief Implementation file for CSplitterWndEx
 *
 */
//
//////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include <vector>
#include "SplitterWndEx.h"
#include "DiffConnectGutter.h"
#include "MergeEditView.h"
#include "cecolor.h"
#include "DarkModeLib.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CSplitterWndEx, CSplitterWnd)
	//{{AFX_MSG_MAP(CSplitterWndEx)
	ON_WM_HSCROLL()
	ON_WM_VSCROLL()
	ON_WM_SIZE()
	ON_WM_SETTINGCHANGE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

IMPLEMENT_DYNCREATE(CSplitterWndEx, CSplitterWnd)

CSplitterWndEx::CSplitterWndEx()
{
	m_bBarLocked = false;
	m_bResizePanes = false;
	m_bAutoResizePanes = false;
	m_bHideBorders = false;
	m_bConnectDiffBlocks = false;
}

CSplitterWndEx::~CSplitterWndEx()
{

}

int CSplitterWndEx::HitTest(CPoint pt) const
{
	if (m_bBarLocked)
		return 0;
	return CSplitterWnd::HitTest(pt);
}

BOOL CSplitterWndEx::CreateScrollBarCtrl(DWORD dwStyle, UINT nID)
{
	BOOL bResult = CSplitterWnd::CreateScrollBarCtrl(dwStyle, nID);
	auto pBar = static_cast<CScrollBar*>(GetDlgItem(nID));
	if (pBar != nullptr && pBar->GetSafeHwnd())
	{
		DarkMode::setDarkScrollBar(pBar->GetSafeHwnd());
		pBar->Invalidate();
	}
	return bResult;
}

CScrollBar* CSplitterWndEx::GetScrollBarCtrl(CWnd* pWnd, int nBar) const
{
	UINT nID = pWnd->GetDlgCtrlID();
	//IdFromRowCol(row, col);
	if (nID < AFX_IDW_PANE_FIRST || nID > AFX_IDW_PANE_LAST)
		return nullptr;            // not a standard pane ID

	// appropriate PANE id - look for sibling (splitter, or just frame)
	UINT nIDScroll;
	if (nBar == SB_HORZ)
		nIDScroll = AFX_IDW_HSCROLL_FIRST + (nID - AFX_IDW_PANE_FIRST) % 16;
	else
		nIDScroll = AFX_IDW_VSCROLL_FIRST + (nID - AFX_IDW_PANE_FIRST) / 16;

	// return shared scroll bars that are immediate children of splitter
	return (CScrollBar*)GetDlgItem(nIDScroll);
}

void CSplitterWndEx::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
  // Ignore scroll events sent directly to the splitter (i.e. not from a
  // scroll bar)
  if (pScrollBar == nullptr)
    return;
	// maintain original synchronization functionality (all panes above the scrollbar)
	CSplitterWnd::OnHScroll(nSBCode, nPos, pScrollBar);

	// only sync if shared horizontal bars
	if((GetScrollStyle()&WS_HSCROLL) == 0)
		return;

	// enhance with proportional horizontal scroll synchronization
	ASSERT(pScrollBar != nullptr);
	int curCol = ::GetDlgCtrlID(pScrollBar->m_hWnd) - AFX_IDW_HSCROLL_FIRST;
	ASSERT(curCol >= 0 && curCol < m_nMaxCols);

	ASSERT(m_nRows > 0);

	// broadcast to all panes (other horizontal scrollbars and other panes)
	for (int col = 0; col < m_nCols; col++)
	{
		// for current column, already handled in base OnHScroll
		if(col==curCol)
			continue;

		CScrollBar* curBar = GetScrollBarCtrl(GetPane(0, col), SB_HORZ);
		int newPos = min(pScrollBar->GetScrollPos(), curBar->GetScrollLimit());

		// Set the scrollbar info using SetScrollInfo(), limited to 2.000.000.000 characters,
		// better than the 32.768 characters (signed short) of SendMessage(WM_HSCROLL,...) 
		SCROLLINFO si;
		si.nPos = newPos;
		si.nTrackPos = newPos;
		si.fMask = SIF_POS | SIF_TRACKPOS;
		curBar->SetScrollInfo(&si, FALSE);

		// iterate through all rows
		for (int row = 0; row < m_nRows; row++)
		{
			// repaint all rows
			GetPane(row, col)->SendMessage(WM_HSCROLL,
				MAKELONG(SB_THUMBPOSITION, newPos), (LPARAM)curBar->m_hWnd);
		}
	}

}


void CSplitterWndEx::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
  // Ignore scroll events sent directly to the splitter (i.e. not from a
  // scroll bar)
  if (pScrollBar == nullptr)
    return;

	// only sync if shared vertical bars
	if((GetScrollStyle()&WS_VSCROLL) == 0)
		return;

	if (m_bConnectDiffBlocks && m_nCols > 1)
	{
		const int curRow = ::GetDlgCtrlID(pScrollBar->m_hWnd) - AFX_IDW_VSCROLL_FIRST;
		if (curRow >= 0 && curRow < m_nRows)
		{
			auto* pFirstView = dynamic_cast<CMergeEditView*>(GetPane(curRow, 0));
			if (pFirstView != nullptr)
			{
				SCROLLINFO si{ sizeof(si) };
				si.fMask = SIF_PAGE | SIF_POS | SIF_RANGE | SIF_TRACKPOS;
				pScrollBar->GetScrollInfo(&si);

				int vCur = GetVirtualTopSubLine(curRow);
				const int vMin = si.nMin;
				const int vMaxTop = (std::max)(0, si.nMax - static_cast<int>(si.nPage) + 1);

				switch (nSBCode)
				{
				case SB_TOP:
					vCur = vMin;
					break;
				case SB_BOTTOM:
					vCur = vMaxTop;
					break;
				case SB_LINEUP:
					if (vCur > vMin)
						--vCur;
					break;
				case SB_LINEDOWN:
					if (vCur < vMaxTop)
						++vCur;
					break;
				case SB_PAGEUP:
					vCur = (std::max)(vMin, vCur - static_cast<int>(si.nPage) + 1);
					break;
				case SB_PAGEDOWN:
					vCur = (std::min)(vMaxTop, vCur + static_cast<int>(si.nPage) - 1);
					break;
				case SB_THUMBPOSITION:
				case SB_THUMBTRACK:
					vCur = std::clamp(si.nTrackPos, vMin, vMaxTop);
					break;
				default:
					return;
				}

				pFirstView->SyncGroupToVirtualTop(vCur);
				InvalidateConnectorBars();
				return;
			}
		}
	}

	// maintain original synchronization functionality (all panes left from the scrollbar)
	CSplitterWnd::OnVScroll(nSBCode, nPos, pScrollBar);

	// enhance with proportional vertical scroll synchronization
	ASSERT(pScrollBar != nullptr);
	int curRow = ::GetDlgCtrlID(pScrollBar->m_hWnd) - AFX_IDW_VSCROLL_FIRST;
	ASSERT(curRow >= 0 && curRow < m_nMaxRows);

	ASSERT(m_nCols > 0);
	const int oldLimit = pScrollBar->GetScrollLimit();

	// broadcast to all panes (other vertical scrollbars and other panes)
	for (int row = 0; row < m_nRows; row++)
	{
		// for current row, already handled in base OnHScroll
		if(row==curRow)
			continue;

		CScrollBar* curBar = GetScrollBarCtrl(GetPane(row, 0), SB_VERT);
		double temp = ((double) pScrollBar->GetScrollPos()) * curBar->GetScrollLimit() + oldLimit/2;
		int newPos = (int) (temp/oldLimit);

		// Set the scrollbar info using SetScrollInfo(), limited to 2.000.000.000 characters,
		// better than the 32.768 characters (signed short) of SendMessage(WM_HSCROLL,...) 
		SCROLLINFO si;
		si.nPos = newPos;
		si.nTrackPos = newPos;
		si.fMask = SIF_POS | SIF_TRACKPOS;
		curBar->SetScrollInfo(&si, FALSE);

		// iterate through all columns
		for (int col = 0; col < m_nCols; col++)
		{
			// repaint all columns
			GetPane(row, col)->SendMessage(WM_VSCROLL,
				MAKELONG(SB_THUMBPOSITION, newPos), (LPARAM)curBar->m_hWnd);
		}
	}

}

static void initializeRatios(std::vector<int>& ratios, int n)
{
	ratios.clear();
	for (int sum = 0, i = 0; i < n; ++i)
	{
		ratios.push_back((i + 1) * 10000 / n - sum);
		sum = (i + 1) * 10000 / n;
	}
}

static void updateRatios(CSplitterWnd& wnd, int pane, int newpos, std::vector<int>& ratios, bool horizontal)
{
	const int n = horizontal ? wnd.GetColumnCount(): wnd.GetRowCount();
	if (static_cast<size_t>(n) != ratios.size())
		initializeRatios(ratios, n);

	int sum = 0;
	std::vector<int> sizes(n);
	for (int i = 0 ; i < n; i++)
	{
		int min;
		if (horizontal)
			wnd.GetColumnInfo(i, sizes[i], min);
		else
			wnd.GetRowInfo(i, sizes[i], min);
		sum += sizes[i];
	}
	sum = (std::max)(sum, 1);
	int sumratio = 0;
	int i;
	for (i = 0; i < pane; i++)
	{
		ratios[i] = sizes[i] * 10000 / sum;
		sumratio += ratios[i];
	}
	ratios[i] = newpos * 10000 / sum - sumratio;
	sumratio += ratios[i];
	++i;
	for (; i < n - 1; i++)
	{
		if (ratios[i] + sumratio > 10000)
			ratios[i] = 10000 - sumratio;
		sumratio += ratios[i];
	}
	ratios[n - 1] = 10000 - sumratio;
}

void CSplitterWndEx::EqualizeRows() 
{
	if (m_nRows < 2)
		return;

	if (static_cast<size_t>(m_nRows) != m_rowRatios.size())
		initializeRatios(m_rowRatios, m_nRows);

	int i;
	int sum = 0;
	int hmin = 0;
	for (i = 0 ; i < m_nRows ; i++)
	{
		int h;
		GetRowInfo(i, h, hmin);
		sum += h;
	}
	if (sum > 0)
	{
		int remain = sum;
		for (i = 0 ; i < m_nRows-1 ; i++)
		{
			const int height = m_rowRatios[i] * sum / 10000;
			SetRowInfo(i, height, hmin);
			remain -= height;
		}
		SetRowInfo(i, remain, hmin);
		CSplitterWnd::RecalcLayout();
	}
}

void CSplitterWndEx::EqualizeCols() 
{
	if (m_nCols < 2)
		return;

	if (static_cast<size_t>(m_nCols) != m_colRatios.size())
		initializeRatios(m_colRatios, m_nCols);

	int i;
	int sum = 0;
	int hmin = 0;

	if (m_hWnd != nullptr)
	{
		CRect rcInside;
		GetInsideRect(rcInside);
		const int avail = rcInside.Width() - (m_nCols - 1) * m_cxSplitterGap;
		if (avail > 0)
			sum = avail;
	}

	if (sum <= 0)
	{
		for (i = 0 ; i < m_nCols ; i++)
		{
			int v;
			GetColumnInfo(i, v, hmin);
			sum += v;
		}
	}

	// Sum is negative if WinMerge started minimized.
	if (sum > 0)
	{
		int remain = sum;
		for (i = 0 ; i < m_nCols-1 ; i++)
		{
			const int width = m_colRatios[i] * sum / 10000;
			SetColumnInfo(i, width, hmin);
			remain -= width;
		}
		SetColumnInfo(i, remain, hmin);
		CSplitterWnd::RecalcLayout();
	}
}

double CSplitterWndEx::GetSplitterRatio(int index, bool horizontal) const
{
	const auto& ratios = horizontal ? m_colRatios : m_rowRatios;
	if (index < 0 || static_cast<size_t>(index) >= ratios.size())
		return 0.0;
	return static_cast<double>(ratios[index]) / 10000.0;
}

void CSplitterWndEx::SetSplitterRatios(const double* ratios, int count, bool horizontal)
{
	const int nPanes = horizontal ? m_nCols : m_nRows;
	if (count != nPanes - 1)
		return;

	auto& ratiosVec = horizontal ? m_colRatios : m_rowRatios;
	ratiosVec.clear();

	int sumRatio = 0;
	for (int i = 0; i < count; ++i)
	{
		const double d = ratios[i];
		if (!(d > 0.0 && d < 1.0))
		{
			initializeRatios(ratiosVec, nPanes);
			if (horizontal)
				EqualizeCols();
			else
				EqualizeRows();
			return;
		}
		const int ratio = static_cast<int>(d * 10000);
		if (ratio <= 0 || sumRatio + ratio >= 10000)
		{
			initializeRatios(ratiosVec, nPanes);
			if (horizontal)
				EqualizeCols();
			else
				EqualizeRows();
			return;
		}
		ratiosVec.push_back(ratio);
		sumRatio += ratio;
	}
	ratiosVec.push_back(10000 - sumRatio);

	if (horizontal)
		EqualizeCols();
	else
		EqualizeRows();
}

void CSplitterWndEx::ResetSplitterRatios(bool horizontal)
{
	auto& ratios = horizontal ? m_colRatios : m_rowRatios;
	initializeRatios(ratios, horizontal ? m_nCols : m_nRows);

	if (horizontal)
		EqualizeCols();
	else
		EqualizeRows();
}

void CSplitterWndEx::RecalcLayout()
{
	if (m_nCols == 2 && m_bAutoResizePanes)
	{
		// If WinMerge spans multiple monitors, split the panes on the monitor split.
		CRect vSplitterWndRect;
		GetWindowRect(vSplitterWndRect);
		HMONITOR hLeftMonitor = MonitorFromPoint(vSplitterWndRect.TopLeft(), MONITOR_DEFAULTTONEAREST);
		HMONITOR hRightMonitor = MonitorFromPoint(CPoint(vSplitterWndRect.right, vSplitterWndRect.top), MONITOR_DEFAULTTONEAREST);

		bool bSplitPanesInHalf = true;
		if (hLeftMonitor != hRightMonitor)
		{
			MONITORINFO info{ sizeof(MONITORINFO) };
			GetMonitorInfo(hLeftMonitor, &info);

			int iDesiredWidthOfLeftPane = info.rcMonitor.right - vSplitterWndRect.left;
			int iDesiredWidthOfRightPane = vSplitterWndRect.right - info.rcMonitor.right;

			// Edge case - don't split if either pane would be less than 100 pixels.
			if (iDesiredWidthOfLeftPane > 100 && iDesiredWidthOfRightPane > 100)
			{
				bSplitPanesInHalf = false;
				SetColumnInfo(0, iDesiredWidthOfLeftPane, 0);
				SetColumnInfo(1, iDesiredWidthOfRightPane, 0);
			}
		}
		
		// If we don't want to split panes across monitors, just split them in half.
		// We want to do this so that if the window used to be split across monitors,
		// but now occupies only a single monitor, then the panes are updated correctly.
		if (bSplitPanesInHalf)
		{
			EqualizeCols();
		}
	}

	CSplitterWnd::RecalcLayout();
}

void CSplitterWndEx::TrackRowSize(int y, int row)
{
	__super::TrackRowSize(y, row);
	updateRatios(*this, row, y, m_rowRatios, false);
}

void CSplitterWndEx::TrackColumnSize(int x, int col)
{
	__super::TrackColumnSize(x, col);
	updateRatios(*this, col, x, m_colRatios, true);
}

// Override GetActivePane() because CSplitterWnd::GetActivePane() does not take into account the case of nested Splitter Windows.
CWnd* CSplitterWndEx::GetActivePane(int* pRow, int* pCol)
{
	ASSERT_VALID(this);

	// attempt to use active view of frame window
	CWnd* pView = NULL;
	CFrameWnd* pFrameWnd = EnsureParentFrame();
	pView = pFrameWnd ? pFrameWnd->GetActiveView() : nullptr;

	// failing that, use the current focus
	if (pView == NULL)
		pView = GetFocus();

	CWnd* pActiveView = pView;
	if (pView)
	{
		while (pView && pView->GetParent() != this)
			pView = pView->GetParent();
	}

	// make sure the pane is a child pane of the splitter
	if (pView != NULL && !IsChildPane(pView, pRow, pCol))
		pActiveView = NULL;

	return pActiveView;
}

void CSplitterWndEx::OnSize(UINT nType, int cx, int cy) 
{
	CSplitterWnd::OnSize(nType, cx, cy);

	// and resize the panes 
	if (m_bResizePanes)
	{
		if (m_nCols == 2 && m_bAutoResizePanes)
		{
			RecalcLayout();
			EqualizeRows();
		}
		else
		{
			EqualizeCols();
			EqualizeRows();
		}
	}
}

void CSplitterWndEx::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	if (WinMergeDarkMode::IsImmersiveColorSet(lpszSection))
		DarkMode::setChildCtrlsTheme(GetSafeHwnd());
	if (m_bConnectDiffBlocks)
		ApplySplitterGapMetrics();
	__super::OnSettingChange(uFlags, lpszSection);
}

void CSplitterWndEx::ApplySplitterGapMetrics()
{
	const bool bUseWideConnector = m_bConnectDiffBlocks && (m_nCols > 1);
	if (bUseWideConnector)
	{
		const int gap = DiffConnectGutter::GetConnectorGapWidth(GetSafeHwnd());
		m_cxSplitter = gap;
		m_cxSplitterGap = gap;
		m_cxBorder = 0;
		m_cyBorder = 0;
	}
	else
	{
		m_cxSplitter = 7;
		m_cxSplitterGap = 7;
		m_cxBorder = m_bHideBorders ? 0 : 2;
		m_cyBorder = m_bHideBorders ? 0 : 2;
	}
}

void CSplitterWndEx::SetConnectDiffBlocks(bool bEnable)
{
	m_bConnectDiffBlocks = bEnable;
	ApplySplitterGapMetrics();
	if (m_hWnd != nullptr && m_nCols > 0 && m_nRows > 0)
	{
		if (m_nCols > 1)
			EqualizeCols();
		else
			CSplitterWnd::RecalcLayout();
		Invalidate(FALSE);
	}
}

int CSplitterWndEx::GetVerticalOverheadForRows(int nRows) const
{
	const int rows = (std::max)(1, nRows);
	const int hscroll = ((GetScrollStyle() & WS_HSCROLL) != 0) ? ::GetSystemMetrics(SM_CYHSCROLL) : 0;
	return (rows - 1) * m_cySplitterGap + 2 * m_cyBorder + hscroll;
}

void CSplitterWndEx::InvalidateConnectorBars()
{
	if (!m_bConnectDiffBlocks || m_hWnd == nullptr || m_nCols < 2)
		return;

	CRect rcClient;
	GetClientRect(&rcClient);
	int x = m_cxBorder;
	for (int col = 0; col < m_nCols - 1; ++col)
	{
		int curW = 0;
		int minW = 0;
		GetColumnInfo(col, curW, minW);
		x += curW + m_cxBorderShare;
		CRect rcBar(x, rcClient.top, x + m_cxSplitter, rcClient.bottom);
		InvalidateRect(&rcBar, FALSE);
		x += m_cxSplitter + m_cxBorderShare;
	}
}

void CSplitterWndEx::FlipSplit()
{
	int nRows = m_nCols, nCols = m_nRows;
	std::vector<CWnd *> pColPanes(nCols);
	std::vector<CWnd *> pRowPanes(nRows);

	bool bHasVScroll = !!m_bHasHScroll;
	bool bHasHScroll = !!m_bHasVScroll;

	CScrollBar *pBar;
	int pane;
	for (pane = 1; pane < nRows; pane++)
	{
		pRowPanes[pane] = GetDlgItem(IdFromRowCol( 0, pane ));
		pBar = pRowPanes[pane]->GetScrollBarCtrl(SB_HORZ);
		if (pBar != nullptr)
			pBar->ShowWindow(SW_HIDE);
		pBar = pRowPanes[pane]->GetScrollBarCtrl(SB_VERT);
		if (pBar != nullptr)
			pBar->ShowWindow(SW_HIDE);
	}
	for (pane = 1; pane < nCols; pane++)
	{
		pColPanes[pane] = GetDlgItem(IdFromRowCol( pane, 0 ));
		pBar = pColPanes[pane]->GetScrollBarCtrl(SB_HORZ);
		if (pBar != nullptr)
			pBar->ShowWindow(SW_HIDE);
		pBar = pColPanes[pane]->GetScrollBarCtrl(SB_VERT);
		if (pBar != nullptr)
			pBar->ShowWindow(SW_HIDE);
	}

	m_nMaxCols = m_nCols = nCols;
	m_nMaxRows = m_nRows = nRows;

	CRowColInfo* pTmp = m_pColInfo;
	m_pColInfo = m_pRowInfo;
	m_pRowInfo = pTmp;

	for (pane = 1; pane < nRows; pane++)
		pRowPanes[pane]->SetDlgCtrlID( IdFromRowCol( pane, 0 ));
	for (pane = 1; pane < nCols; pane++)
		pColPanes[pane]->SetDlgCtrlID( IdFromRowCol( 0, pane ));

	SetScrollStyle(0);
	SetScrollStyle(
		(bHasVScroll ? WS_VSCROLL : 0) | 
		(bHasHScroll ? WS_HSCROLL : 0));

	ApplySplitterGapMetrics();

	RecalcLayout();

	EqualizeCols();
	EqualizeRows();

}

void CSplitterWndEx::OnDrawSplitter(CDC* pDC, ESplitType nType, const CRect& rectArg)
{
	if (nType == splitBar && pDC != nullptr && m_bConnectDiffBlocks && m_nCols > 1)
	{
		DiffConnectGutter::DrawConnectorStrip(pDC, *this, rectArg);
		return;
	}
	if (nType == splitBorder && pDC != nullptr && !m_bHideBorders && !(m_bConnectDiffBlocks && m_nCols > 1))
	{
		CRect rect = rectArg;
		COLORREF clrShadow  = GetSysColor(COLOR_BTNSHADOW);
		COLORREF clrFace    = GetSysColor(COLOR_BTNFACE);
		COLORREF clrShadow2 = CEColor::GetIntermediateColor(clrFace, clrShadow, 0.9f);
		COLORREF clrShadow3 = CEColor::GetIntermediateColor(clrFace, clrShadow2, 0.5f);
		COLORREF clrShadow4 = CEColor::GetIntermediateColor(clrFace, clrShadow3, 0.5f);
		COLORREF clrShadow5 = CEColor::GetIntermediateColor(clrFace, clrShadow4, 0.5f);
		pDC->Draw3dRect(rect, clrShadow5, clrShadow4);
		rect.InflateRect(-1, -1);
		pDC->Draw3dRect(rect, clrShadow3, clrShadow2);
		return;
	}
	return CSplitterWnd::OnDrawSplitter(pDC, nType, rectArg);
}
