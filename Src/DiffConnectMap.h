/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  DiffConnectMap.h
 *
 * @brief Pure geometry and composite virtual-timeline scroll synchronization
 *        helpers for compact connected-diff comparison mode.
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace DiffConnectMap
{

struct BlockSubLineSpan
{
	int topSubLine = 0;
	int bottomSubLine = 0;
	bool isZeroRealLines = false;
	bool isHiddenByFilter = false;
};

struct AnchorPair
{
	int subA = 0;
	int subB = 0;
};

struct VirtualAnchor
{
	int vSub = 0;
	std::array<int, 3> paneSub = { 0, 0, 0 };
};

struct BezierPoints
{
	float x0 = 0.0f;
	float y0 = 0.0f;
	float x1 = 0.0f;
	float y1 = 0.0f;
	float x2 = 0.0f;
	float y2 = 0.0f;
	float x3 = 0.0f;
	float y3 = 0.0f;
};

/**
 * @brief Decide whether a diff block should be drawn on a given pane in Connect Diff Blocks mode.
 *
 * In 3-way comparison:
 * - OP_3RDONLY (Left == Middle, only Right differs): hide diff block on Left (pane 0).
 * - OP_1STONLY (Middle == Right, only Left differs): hide diff block on Right (pane 2).
 */
inline bool ShouldShowDiffBlockOnPane(int nBuffers, bool is1stOnly, bool is3rdOnly, int paneIndex)
{
	if (nBuffers < 3)
		return true;
	if (is3rdOnly && paneIndex == 0)
		return false;
	if (is1stOnly && paneIndex == 2)
		return false;
	return true;
}

/**
 * @brief Decide whether an S-curve connector should be drawn between two adjacent panes.
 *
 * In 3-way comparison:
 * - OP_3RDONLY (Left == Middle): no connector between Left (0) and Middle (1).
 * - OP_1STONLY (Middle == Right): no connector between Middle (1) and Right (2).
 */
inline bool ShouldConnectAdjacentPanes(int nBuffers, bool is1stOnly, bool is3rdOnly, int leftPane, int rightPane)
{
	if (nBuffers < 3)
		return true;
	if (is3rdOnly && leftPane == 0 && rightPane == 1)
		return false;
	if (is1stOnly && leftPane == 1 && rightPane == 2)
		return false;
	return true;
}

enum class DiffSemanticKind
{
	None = 0,
	Addition,
	Deletion,
	Modification,
	Moved
};

/**
 * @brief Classify the WCAG semantic diff kind for a specific pane in a diff hunk.
 *
 * paneEmpty[p] is true when pane p has zero real lines in the hunk (all ghost lines).
 */
inline DiffSemanticKind ClassifyPaneDiffKind(
	int nBuffers,
	int paneIndex,
	bool isMoved,
	bool is1stOnly,
	bool is3rdOnly,
	const std::array<bool, 3>& paneEmpty)
{
	if (paneIndex < 0 || paneIndex >= nBuffers || nBuffers <= 0 || nBuffers > 3)
		return DiffSemanticKind::None;
	if (!ShouldShowDiffBlockOnPane(nBuffers, is1stOnly, is3rdOnly, paneIndex))
		return DiffSemanticKind::None;
	if (isMoved)
		return DiffSemanticKind::Moved;

	auto classifyPair = [](bool oldEmpty, bool newEmpty) -> DiffSemanticKind
	{
		if (oldEmpty && !newEmpty)
			return DiffSemanticKind::Addition;
		if (!oldEmpty && newEmpty)
			return DiffSemanticKind::Deletion;
		if (!oldEmpty && !newEmpty)
			return DiffSemanticKind::Modification;
		return DiffSemanticKind::None;
	};

	if (nBuffers < 3)
		return classifyPair(paneEmpty[0], paneEmpty[1]);

	if (is3rdOnly)
		return classifyPair(paneEmpty[1], paneEmpty[2]);
	if (is1stOnly)
		return classifyPair(paneEmpty[0], paneEmpty[1]);

	int nonEmptyCount = 0;
	for (int p = 0; p < 3; ++p)
	{
		if (!paneEmpty[static_cast<size_t>(p)])
			++nonEmptyCount;
	}
	if (nonEmptyCount == 0)
		return DiffSemanticKind::None;
	if (nonEmptyCount == 1)
		return !paneEmpty[0] ? DiffSemanticKind::Deletion : DiffSemanticKind::Addition;
	if (paneEmpty[static_cast<size_t>(paneIndex)])
		return (paneIndex == 0) ? DiffSemanticKind::Addition : DiffSemanticKind::Deletion;
	return DiffSemanticKind::Modification;
}

/**
 * @brief Classify the WCAG semantic diff kind for a connector strip between two adjacent panes.
 */
inline DiffSemanticKind ClassifyConnectorDiffKind(
	int nBuffers,
	int leftPane,
	int rightPane,
	bool isMoved,
	bool is1stOnly,
	bool is3rdOnly,
	const std::array<bool, 3>& paneEmpty)
{
	if (nBuffers <= 0 || nBuffers > 3)
		return DiffSemanticKind::None;
	if (!ShouldConnectAdjacentPanes(nBuffers, is1stOnly, is3rdOnly, leftPane, rightPane))
		return DiffSemanticKind::None;
	if (isMoved)
		return DiffSemanticKind::Moved;
	if (leftPane < 0 || rightPane < 0 || leftPane >= nBuffers || rightPane >= nBuffers)
		return DiffSemanticKind::None;

	const bool leftEmpty = paneEmpty[static_cast<size_t>(leftPane)];
	const bool rightEmpty = paneEmpty[static_cast<size_t>(rightPane)];
	if (leftEmpty && !rightEmpty)
		return DiffSemanticKind::Addition;
	if (!leftEmpty && rightEmpty)
		return DiffSemanticKind::Deletion;
	if (!leftEmpty && !rightEmpty)
		return DiffSemanticKind::Modification;
	return DiffSemanticKind::None;
}

/**
 * @brief Compute the visual subline span [topSubLine, bottomSubLine) of a diff block on one pane.
 */
template <typename SubLineIndexFn, typename SubLinesFn>
inline BlockSubLineSpan ComputeBlockSpan(
	int dbegin,
	int dend,
	int blankLine,
	int lineCount,
	SubLineIndexFn&& getSubLineIndex,
	SubLinesFn&& getSubLines)
{
	BlockSubLineSpan span;
	if (lineCount <= 0 || dbegin < 0 || dend < dbegin)
		return span;

	const int clampedBegin = (std::min)(dbegin, lineCount - 1);
	const int clampedEnd = (std::min)(dend, lineCount - 1);

	if (blankLine >= 0 && blankLine <= dbegin)
	{
		const int seamSub = getSubLineIndex(clampedBegin);
		span.topSubLine = seamSub;
		span.bottomSubLine = seamSub;
		span.isZeroRealLines = true;
		return span;
	}

	const int lastReal = (blankLine > dbegin)
		? (std::min)(blankLine - 1, clampedEnd)
		: clampedEnd;

	span.topSubLine = getSubLineIndex(clampedBegin);
	span.bottomSubLine = getSubLineIndex(lastReal) + getSubLines(lastReal);
	if (span.bottomSubLine <= span.topSubLine)
	{
		span.bottomSubLine = span.topSubLine;
		span.isHiddenByFilter = true;
	}
	return span;
}

/**
 * @brief Compute horizontal-tangent cubic Bezier control points for a single-line S-curve connector.
 */
inline BezierPoints ComputeClassicBezier(float leftX, float rightX, float leftMidY, float rightMidY)
{
	const float midX = (leftX + rightX) * 0.5f;
	return BezierPoints{
		leftX, leftMidY,
		midX,  leftMidY,
		midX,  rightMidY,
		rightX, rightMidY
	};
}

/**
 * @brief Append a multi-pane anchor point onto the composite virtual timeline V,
 *        where each segment advances V by max_p(delta paneSub[p]).
 */
inline void AppendVirtualAnchor(
	std::vector<VirtualAnchor>& anchors,
	int nPanes,
	const std::array<int, 3>& rawSubs)
{
	const int clampedPanes = std::clamp(nPanes, 1, 3);
	std::array<int, 3> subs = { 0, 0, 0 };
	for (int p = 0; p < clampedPanes; ++p)
		subs[p] = (std::max)(0, rawSubs[p]);

	if (anchors.empty())
	{
		int initV = 0;
		for (int p = 0; p < clampedPanes; ++p)
			initV = (std::max)(initV, subs[p]);
		anchors.push_back(VirtualAnchor{ initV, subs });
		return;
	}

	const VirtualAnchor& prev = anchors.back();
	int maxDelta = 0;
	bool anyChanged = false;
	for (int p = 0; p < clampedPanes; ++p)
	{
		subs[p] = (std::max)(subs[p], prev.paneSub[p]);
		const int delta = subs[p] - prev.paneSub[p];
		if (delta > 0)
			anyChanged = true;
		maxDelta = (std::max)(maxDelta, delta);
	}
	if (!anyChanged)
		return;

	anchors.push_back(VirtualAnchor{ prev.vSub + maxDelta, subs });
}

/**
 * @brief Interpolate pane subline position u_p(vSub) at virtual subline vSub.
 */
inline double VirtualToPaneSub(
	int vSub,
	int pane,
	const std::vector<VirtualAnchor>& anchors)
{
	if (anchors.empty() || pane < 0 || pane >= 3)
		return 0.0;
	if (vSub <= anchors.front().vSub)
		return static_cast<double>(anchors.front().paneSub[pane]);
	if (vSub >= anchors.back().vSub)
		return static_cast<double>(anchors.back().paneSub[pane]);

	auto it = std::upper_bound(
		anchors.begin(), anchors.end(), vSub,
		[](int val, const VirtualAnchor& a) { return val < a.vSub; });

	if (it == anchors.begin())
		return static_cast<double>(anchors.front().paneSub[pane]);
	if (it == anchors.end())
		return static_cast<double>(anchors.back().paneSub[pane]);

	const VirtualAnchor& a1 = *it;
	const VirtualAnchor& a0 = *(it - 1);
	const int spanV = a1.vSub - a0.vSub;
	if (spanV <= 0)
		return static_cast<double>(a0.paneSub[pane]);

	const double ratio = static_cast<double>(vSub - a0.vSub) / static_cast<double>(spanV);
	return static_cast<double>(a0.paneSub[pane]) +
		ratio * static_cast<double>(a1.paneSub[pane] - a0.paneSub[pane]);
}

/**
 * @brief Map composite virtual top subline vTop to a specific pane's top subline.
 *
 * Since 0 <= du_p/dV <= 1 everywhere:
 * - At vTop == 0: u_p(ref) <= ref => clamp(u_p(ref) - ref) == 0 (exact top alignment).
 * - At vTop == maxVTop: u_p(V_total - S + ref) - ref >= paneTotal - S == maxPaneTop (exact EOF convergence).
 * - At EOF when one pane has fewer than screenLines left, the longer pane still aligns at the top of the
 *   shared function instead of jumping prematurely to its own EOF until vTop continues scrolling down.
 */
inline int MapVirtualToPaneTop(
	int vTop,
	int screenLines,
	int pane,
	int paneTotalSub,
	const std::vector<VirtualAnchor>& anchors)
{
	const int effScreen = (std::max)(1, screenLines);
	const int maxPaneTop = (std::max)(0, paneTotalSub - effScreen);
	if (maxPaneTop <= 0 || anchors.empty() || vTop <= 0)
		return 0;

	const int totalV = anchors.back().vSub;
	const int maxVTop = (std::max)(0, totalV - effScreen);
	if (maxVTop <= 0)
		return 0;
	if (vTop >= maxVTop)
		return maxPaneTop;

	const int ref = (std::max)(0, effScreen / 3);
	const double uPane = VirtualToPaneSub(vTop + ref, pane, anchors);
	return std::clamp(static_cast<int>(std::lround(uPane - static_cast<double>(ref))), 0, maxPaneTop);
}

/**
 * @brief Inverse map: convert a pane's subline coordinate uPane back to virtual subline vSub.
 */
inline int PaneSubToVirtualSub(
	int pane,
	int uPane,
	const std::vector<VirtualAnchor>& anchors)
{
	if (anchors.empty() || pane < 0 || pane >= 3 || uPane <= 0)
		return 0;
	if (uPane >= anchors.back().paneSub[pane])
		return anchors.back().vSub;

	auto it = std::lower_bound(
		anchors.begin(), anchors.end(), uPane,
		[pane](const VirtualAnchor& a, int val) { return a.paneSub[pane] < val; });

	if (it == anchors.begin())
		return it->vSub;
	if (it == anchors.end())
		return anchors.back().vSub;

	if (it->paneSub[pane] == uPane)
		return it->vSub;

	const VirtualAnchor& a1 = *it;
	const VirtualAnchor& a0 = *(it - 1);
	const int spanP = a1.paneSub[pane] - a0.paneSub[pane];
	if (spanP <= 0)
		return a0.vSub;

	const double ratio = static_cast<double>(uPane - a0.paneSub[pane]) / static_cast<double>(spanP);
	return a0.vSub + static_cast<int>(std::lround(ratio * static_cast<double>(a1.vSub - a0.vSub)));
}

/**
 * @brief Inverse map: convert a pane's top subline into a composite virtual top subline.
 */
inline int PaneTopToVirtualTop(
	int pane,
	int paneTop,
	int screenLines,
	int paneTotalSub,
	const std::vector<VirtualAnchor>& anchors)
{
	if (anchors.empty() || paneTop <= 0)
		return 0;
	const int effScreen = (std::max)(1, screenLines);
	const int totalV = anchors.back().vSub;
	const int maxVTop = (std::max)(0, totalV - effScreen);
	if (maxVTop <= 0)
		return 0;

	const int maxPaneTop = (std::max)(0, paneTotalSub - effScreen);
	const int clampedTop = std::clamp(paneTop, 0, maxPaneTop);
	const int ref = (std::max)(0, effScreen / 3);
	const int vRef = PaneSubToVirtualSub(pane, clampedTop + ref, anchors);
	return std::clamp(vRef - ref, 0, maxVTop);
}

/**
 * @brief Legacy 2-pane convenience helpers built on top of VirtualAnchor.
 */
inline void AppendMonotonicAnchor(std::vector<AnchorPair>& anchors, int subA, int subB)
{
	subA = (std::max)(0, subA);
	subB = (std::max)(0, subB);
	if (!anchors.empty())
	{
		subA = (std::max)(subA, anchors.back().subA);
		subB = (std::max)(subB, anchors.back().subB);
		if (subA == anchors.back().subA && subB == anchors.back().subB)
			return;
	}
	anchors.push_back(AnchorPair{ subA, subB });
}

inline int MapTopSubLine(
	int topSubA,
	int screenLinesA,
	int totalSubA,
	int screenLinesB,
	int totalSubB,
	const std::vector<AnchorPair>& anchors)
{
	const int maxTopA = (std::max)(0, totalSubA - (std::max)(1, screenLinesA));
	const int maxTopB = (std::max)(0, totalSubB - (std::max)(1, screenLinesB));
	if (maxTopB <= 0 || maxTopA <= 0 || topSubA <= 0)
		return 0;

	std::vector<VirtualAnchor> vAnchors;
	vAnchors.reserve(anchors.size() + 2);
	AppendVirtualAnchor(vAnchors, 2, { 0, 0, 0 });
	for (const auto& a : anchors)
		AppendVirtualAnchor(vAnchors, 2, { a.subA, a.subB, 0 });
	AppendVirtualAnchor(vAnchors, 2, { totalSubA, totalSubB, 0 });

	const int effScreen = (std::max)(1, (std::min)(screenLinesA, screenLinesB));
	const int vTop = PaneTopToVirtualTop(0, topSubA, effScreen, totalSubA, vAnchors);
	return MapVirtualToPaneTop(vTop, effScreen, 1, totalSubB, vAnchors);
}

} // namespace DiffConnectMap
