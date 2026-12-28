// SPDX-License-Identifier: GPL-2.0-or-later
#include "pch.h"
#include <gtest/gtest.h>
#include "DiffConnectMap.h"
#include <vector>

namespace
{

TEST(DiffConnectMapTest, BlockSpanNormalAndWrappedBlocks)
{
	// Simulated 6-line buffer where line 2 wraps into 3 sublines and lines 4..5 are ghost (0 sublines).
	const std::vector<int> subCounts = { 1, 1, 3, 1, 0, 0 };
	std::vector<int> prefix(subCounts.size(), 0);
	for (size_t i = 1; i < subCounts.size(); ++i)
		prefix[i] = prefix[i - 1] + subCounts[i - 1];

	auto getIdx = [&](int line) { return prefix[static_cast<size_t>(line)]; };
	auto getCnt = [&](int line) { return subCounts[static_cast<size_t>(line)]; };

	// Diff spanning apparent lines [2..5] with ghost lines starting at blankLine = 4:
	// real lines are 2 (3 sublines) and 3 (1 subline) -> span [2, 6).
	const auto span = DiffConnectMap::ComputeBlockSpan(2, 5, 4, 6, getIdx, getCnt);
	EXPECT_FALSE(span.isZeroRealLines);
	EXPECT_FALSE(span.isHiddenByFilter);
	EXPECT_EQ(2, span.topSubLine);
	EXPECT_EQ(6, span.bottomSubLine);
}

TEST(DiffConnectMapTest, BlockSpanZeroRealLinesPureInsertionOnOppositeSide)
{
	// Apparent lines [2..3] on this pane are collapsed ghost lines (0 sublines).
	const std::vector<int> subCounts = { 1, 1, 0, 0, 1 };
	const std::vector<int> prefix = { 0, 1, 2, 2, 2 };

	auto getIdx = [&](int line) { return prefix[static_cast<size_t>(line)]; };
	auto getCnt = [&](int line) { return subCounts[static_cast<size_t>(line)]; };

	const auto span = DiffConnectMap::ComputeBlockSpan(2, 3, 2, 5, getIdx, getCnt);
	EXPECT_TRUE(span.isZeroRealLines);
	EXPECT_FALSE(span.isHiddenByFilter);
	EXPECT_EQ(2, span.topSubLine);
	EXPECT_EQ(2, span.bottomSubLine);
}

TEST(DiffConnectMapTest, BlockSpanHiddenByFilterFlaggedDistinctly)
{
	// Real lines exist (blankLine == -1), but LF_INVISIBLE reduced their visible sublines to 0.
	const std::vector<int> subCounts = { 1, 0, 0, 1 };
	const std::vector<int> prefix = { 0, 1, 1, 1 };

	auto getIdx = [&](int line) { return prefix[static_cast<size_t>(line)]; };
	auto getCnt = [&](int line) { return subCounts[static_cast<size_t>(line)]; };

	const auto span = DiffConnectMap::ComputeBlockSpan(1, 2, -1, 4, getIdx, getCnt);
	EXPECT_FALSE(span.isZeroRealLines);
	EXPECT_TRUE(span.isHiddenByFilter);
	EXPECT_EQ(1, span.topSubLine);
	EXPECT_EQ(1, span.bottomSubLine);
}

TEST(DiffConnectMapTest, ClassicBezierHorizontalTangents)
{
	const auto bz = DiffConnectMap::ComputeClassicBezier(0.0f, 32.0f, 100.0f, 160.0f);
	EXPECT_FLOAT_EQ(0.0f, bz.x0);
	EXPECT_FLOAT_EQ(100.0f, bz.y0);
	EXPECT_FLOAT_EQ(16.0f, bz.x1);
	EXPECT_FLOAT_EQ(100.0f, bz.y1);
	EXPECT_FLOAT_EQ(16.0f, bz.x2);
	EXPECT_FLOAT_EQ(160.0f, bz.y2);
	EXPECT_FLOAT_EQ(32.0f, bz.x3);
	EXPECT_FLOAT_EQ(160.0f, bz.y3);
}

TEST(DiffConnectMapTest, ScrollSyncBoundaryAndEmptyFileSafety)
{
	std::vector<DiffConnectMap::AnchorPair> emptyAnchors;
	EXPECT_EQ(0, DiffConnectMap::MapTopSubLine(0, 40, 0, 40, 200, emptyAnchors));
	EXPECT_EQ(0, DiffConnectMap::MapTopSubLine(50, 40, 200, 40, 0, emptyAnchors));
	EXPECT_EQ(0, DiffConnectMap::MapTopSubLine(10, 40, 25, 40, 30, emptyAnchors));

	std::vector<DiffConnectMap::AnchorPair> anchors;
	DiffConnectMap::AppendMonotonicAnchor(anchors, 0, 0);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 50, 50);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 120, 50); // 70-line deletion on A
	DiffConnectMap::AppendMonotonicAnchor(anchors, 220, 150);

	const int screenLines = 30;
	const int maxTopA = 220 - screenLines; // 190
	const int maxTopB = 150 - screenLines; // 120

	EXPECT_EQ(0, DiffConnectMap::MapTopSubLine(0, screenLines, 220, screenLines, 150, anchors));
	EXPECT_EQ(maxTopB, DiffConnectMap::MapTopSubLine(maxTopA, screenLines, 220, screenLines, 150, anchors));
}

TEST(DiffConnectMapTest, ScrollSyncHoldsOppositePaneAcrossPureDeletionAndStaysMonotonic)
{
	// File A: 300 sublines; File B: 180 sublines; viewport: 30 lines (ref = 10).
	// [0..80) identical -> [80..200) 120-line pure deletion on A (0 lines on B at subB=80) -> [200..300) identical to [80..180).
	std::vector<DiffConnectMap::AnchorPair> anchors;
	DiffConnectMap::AppendMonotonicAnchor(anchors, 0, 0);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 80, 80);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 200, 80);
	DiffConnectMap::AppendMonotonicAnchor(anchors, 300, 180);

	const int screenLines = 30;
	const int maxTopA = 300 - screenLines; // 270
	const int maxTopB = 180 - screenLines; // 150

	// Before deletion block reaches ref=10 (e.g. topA = 40 -> uA = 50 -> uB = 50 -> topB = 40): 1:1 alignment.
	EXPECT_EQ(40, DiffConnectMap::MapTopSubLine(40, screenLines, 300, screenLines, 180, anchors));

	// While deletion block [80..200) passes through ref=10 (topA in [70..190]): B holds steady at topB = 80 - 10 = 70!
	EXPECT_EQ(70, DiffConnectMap::MapTopSubLine(70, screenLines, 300, screenLines, 180, anchors));
	EXPECT_EQ(70, DiffConnectMap::MapTopSubLine(130, screenLines, 300, screenLines, 180, anchors));
	EXPECT_EQ(70, DiffConnectMap::MapTopSubLine(190, screenLines, 300, screenLines, 180, anchors));

	// After deletion block (e.g. topA = 220 -> uA = 230 -> uB = 110 -> topB = 100): back in 1:1 lockstep!
	EXPECT_EQ(100, DiffConnectMap::MapTopSubLine(220, screenLines, 300, screenLines, 180, anchors));

	// Verify strict monotonicity across every single scroll step [0..maxTopA] in both directions.
	int prevB = -1;
	for (int topA = 0; topA <= maxTopA; ++topA)
	{
		const int mappedB = DiffConnectMap::MapTopSubLine(topA, screenLines, 300, screenLines, 180, anchors);
		EXPECT_GE(mappedB, prevB) << "Non-monotonic A->B at topA=" << topA;
		prevB = mappedB;
	}
	EXPECT_EQ(maxTopB, prevB);

	std::vector<DiffConnectMap::AnchorPair> reverseAnchors;
	for (const auto& a : anchors)
		DiffConnectMap::AppendMonotonicAnchor(reverseAnchors, a.subB, a.subA);

	int prevA = -1;
	for (int topB = 0; topB <= maxTopB; ++topB)
	{
		const int mappedA = DiffConnectMap::MapTopSubLine(topB, screenLines, 180, screenLines, 300, reverseAnchors);
		EXPECT_GE(mappedA, prevA) << "Non-monotonic B->A at topB=" << topB;
		prevA = mappedA;
	}
}

TEST(DiffConnectMapTest, VirtualTimelinePreservesAlignmentNearEofWhenShorterPaneHitsMaxTop)
{
	// Reproduces FWPret_Flash.c lines 3896..EOF:
	// Lines [0..3900) identical, then Left has 54 lines [3900..3954) while Right has 32 lines [3900..3932).
	// Viewport = 43 lines (ref = 14): maxTopL = 3911, maxTopR = 3889, maxVTop = 3911.
	std::vector<DiffConnectMap::VirtualAnchor> vAnchors;
	DiffConnectMap::AppendVirtualAnchor(vAnchors, 2, { 0, 0, 0 });
	DiffConnectMap::AppendVirtualAnchor(vAnchors, 2, { 3900, 3900, 0 });
	DiffConnectMap::AppendVirtualAnchor(vAnchors, 2, { 3954, 3932, 0 });

	EXPECT_EQ(3954, vAnchors.back().vSub);

	// At vTop = 3896 (viewing function header at line 3896):
	// Left stays right at 3896 (NOT jumping to 3911!), while Right clamps cleanly at maxTopR = 3889.
	EXPECT_EQ(3896, DiffConnectMap::MapVirtualToPaneTop(3896, 43, 0, 3954, vAnchors));
	EXPECT_EQ(3889, DiffConnectMap::MapVirtualToPaneTop(3896, 43, 1, 3932, vAnchors));

	// Scrolling vTop all the way to maxVTop = 3911 smoothly brings Left to its EOF (3911) while Right stays at 3889.
	EXPECT_EQ(3911, DiffConnectMap::MapVirtualToPaneTop(3911, 43, 0, 3954, vAnchors));
	EXPECT_EQ(3889, DiffConnectMap::MapVirtualToPaneTop(3911, 43, 1, 3932, vAnchors));
}

TEST(DiffConnectMapTest, ThreeWayHidesIdenticalSideBlockAndConnector)
{
	// 3-way OP_3RDONLY (Left == Middle, only Right differs):
	// Left (pane 0) has no diff block; Left<->Middle (0, 1) has no connector;
	// Middle (pane 1), Right (pane 2), and Middle<->Right (1, 2) show diff block & connector.
	EXPECT_FALSE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, true, 0));
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, true, 1));
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, true, 2));
	EXPECT_FALSE(DiffConnectMap::ShouldConnectAdjacentPanes(3, false, true, 0, 1));
	EXPECT_TRUE(DiffConnectMap::ShouldConnectAdjacentPanes(3, false, true, 1, 2));

	// 3-way OP_1STONLY (Middle == Right, only Left differs):
	// Right (pane 2) has no diff block; Middle<->Right (1, 2) has no connector;
	// Left (pane 0), Middle (pane 1), and Left<->Middle (0, 1) show diff block & connector.
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, true, false, 0));
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, true, false, 1));
	EXPECT_FALSE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, true, false, 2));
	EXPECT_TRUE(DiffConnectMap::ShouldConnectAdjacentPanes(3, true, false, 0, 1));
	EXPECT_FALSE(DiffConnectMap::ShouldConnectAdjacentPanes(3, true, false, 1, 2));

	// 3-way OP_2NDONLY or conflict (both is1stOnly and is3rdOnly are false): all panes & both gutters active.
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, false, 0));
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, false, 1));
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(3, false, false, 2));
	EXPECT_TRUE(DiffConnectMap::ShouldConnectAdjacentPanes(3, false, false, 0, 1));
	EXPECT_TRUE(DiffConnectMap::ShouldConnectAdjacentPanes(3, false, false, 1, 2));

	// 2-way comparison always shows diff blocks and connectors.
	EXPECT_TRUE(DiffConnectMap::ShouldShowDiffBlockOnPane(2, false, true, 0));
	EXPECT_TRUE(DiffConnectMap::ShouldConnectAdjacentPanes(2, false, true, 0, 1));
}

TEST(DiffConnectMapTest, SemanticClassificationTwoWayAndThreeWay)
{
	using Kind = DiffConnectMap::DiffSemanticKind;

	// 2-way pure addition (Left empty, Right has lines).
	const std::array<bool, 3> twoWayAdd = { true, false, false };
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyPaneDiffKind(2, 0, false, false, false, twoWayAdd));
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyPaneDiffKind(2, 1, false, false, false, twoWayAdd));
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyConnectorDiffKind(2, 0, 1, false, false, false, twoWayAdd));

	// 2-way pure deletion (Left has lines, Right empty).
	const std::array<bool, 3> twoWayDel = { false, true, false };
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyPaneDiffKind(2, 0, false, false, false, twoWayDel));
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyPaneDiffKind(2, 1, false, false, false, twoWayDel));
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyConnectorDiffKind(2, 0, 1, false, false, false, twoWayDel));

	// 2-way modification (both sides have real lines).
	const std::array<bool, 3> twoWayMod = { false, false, false };
	EXPECT_EQ(Kind::Modification, DiffConnectMap::ClassifyPaneDiffKind(2, 0, false, false, false, twoWayMod));
	EXPECT_EQ(Kind::Modification, DiffConnectMap::ClassifyPaneDiffKind(2, 1, false, false, false, twoWayMod));
	EXPECT_EQ(Kind::Modification, DiffConnectMap::ClassifyConnectorDiffKind(2, 0, 1, false, false, false, twoWayMod));

	// Moved block overrides normal addition/deletion/modification.
	EXPECT_EQ(Kind::Moved, DiffConnectMap::ClassifyPaneDiffKind(2, 0, true, false, false, twoWayMod));
	EXPECT_EQ(Kind::Moved, DiffConnectMap::ClassifyConnectorDiffKind(2, 0, 1, true, false, false, twoWayMod));

	// 3-way OP_3RDONLY (Left == Middle empty, Right adds lines).
	const std::array<bool, 3> threeWayRightAdd = { true, true, false };
	EXPECT_EQ(Kind::None, DiffConnectMap::ClassifyPaneDiffKind(3, 0, false, false, true, threeWayRightAdd));
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyPaneDiffKind(3, 1, false, false, true, threeWayRightAdd));
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyPaneDiffKind(3, 2, false, false, true, threeWayRightAdd));
	EXPECT_EQ(Kind::None, DiffConnectMap::ClassifyConnectorDiffKind(3, 0, 1, false, false, true, threeWayRightAdd));
	EXPECT_EQ(Kind::Addition, DiffConnectMap::ClassifyConnectorDiffKind(3, 1, 2, false, false, true, threeWayRightAdd));

	// 3-way OP_1STONLY (Left has lines, Middle == Right empty -> pure deletion from Left).
	const std::array<bool, 3> threeWayLeftDel = { false, true, true };
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyPaneDiffKind(3, 0, false, true, false, threeWayLeftDel));
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyPaneDiffKind(3, 1, false, true, false, threeWayLeftDel));
	EXPECT_EQ(Kind::None, DiffConnectMap::ClassifyPaneDiffKind(3, 2, false, true, false, threeWayLeftDel));
	EXPECT_EQ(Kind::Deletion, DiffConnectMap::ClassifyConnectorDiffKind(3, 0, 1, false, true, false, threeWayLeftDel));
	EXPECT_EQ(Kind::None, DiffConnectMap::ClassifyConnectorDiffKind(3, 1, 2, false, true, false, threeWayLeftDel));
}

} // anonymous namespace
