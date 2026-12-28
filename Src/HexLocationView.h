/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  HexLocationView.h
 *
 * @brief Declaration of CHexLocationView class for binary file comparison.
 */
#pragma once

#include <memory>
#include <vector>
#include "HexLocationMap.h"

class CHexMergeDoc;
class CHexMergeView;

/**
 * @brief Location pane view showing a scaled difference map for binary files.
 *
 * Mirrors CLocationView's visual presentation and mouse navigation for
 * CHexMergeDoc / CHexMergeView comparisons (both 2-way and 3-way).
 */
class CHexLocationView : public CView
{
public:
	CHexLocationView();
	~CHexLocationView() override;
	DECLARE_DYNCREATE(CHexLocationView)

	void SetFrameHwnd(HWND hwndFrame) { m_hwndFrame = hwndFrame; }
	void ForceRecalculate();
	void MarkContentDirty();
	void SyncState();

protected:
	void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint) override;
	void OnDraw(CDC* pDC) override;

protected:
	CHexMergeDoc* GetDocument();
	CHexMergeView* GetReferenceView() const;
	COLORREF GetBackgroundColor();
	void DrawBackground(CDC* pDC);
	void CalculateBars(const CRect& rc);
	void CalculateBlocks();
	void DrawRect(CDC* pDC, const CRect& r, COLORREF cr, bool bSelected = false);
	void DrawDiffMarker(CDC* pDC, int yCoord);
	void DrawVisibleAreaRect(CDC* pDC);
	void UpdateVisiblePos();
	void ScrollToYPos(int yPos);
	bool GetVisibleLineRange(int64_t& topLine, int64_t& bottomLine) const;
	bool ComputeVisibleAreaCoords(CDC* pDC, int& topCoord, int& bottomCoord) const;
	bool GetSelectedDiffRange(size_t& selStart, size_t& selEnd) const;
	int GetYOffset() const;

private:
	HexLocationMap::Metrics m_metrics;
	CRect m_bar[3];
	std::vector<HexLocationMap::DiffSpan> m_diffSpans[3];
	std::unique_ptr<CBitmap> m_pSavedBackgroundBitmap;
	HWND m_hwndFrame;
	CSize m_currentSize;
	int m_visibleTop;
	int m_visibleBottom;
	bool m_bDrawn;
	bool m_bRecalculateBlocks;
	bool m_bContentDirty;

	// Cached state for lightweight idle change detection
	size_t m_cachedLengths[3];
	int m_cachedBytesPerLine;
	bool m_cachedSelected;
	size_t m_cachedSelStart;
	size_t m_cachedSelEnd;

protected:
	//{{AFX_MSG(CHexLocationView)
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg int OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};
