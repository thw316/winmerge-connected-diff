/////////////////////////////////////////////////////////////////////////////
//    WinMerge:  an interactive diff/merge utility
//    SPDX-License-Identifier: GPL-2.0-or-later
/////////////////////////////////////////////////////////////////////////////
/**
 * @file  HexLocationMap.h
 *
 * @brief Pure binary diff-map calculation helpers for CHexLocationView.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace HexLocationMap
{

enum class DiffKind : uint8_t
{
	Equal = 0,
	Diff = 1,
	Missing = 2,
};

struct BufferSlice
{
	const uint8_t* data = nullptr;
	size_t length = 0;
};

struct DiffSpan
{
	int topY = 0;
	int bottomY = 0;
	DiffKind kind = DiffKind::Equal;
};

struct Metrics
{
	size_t maxLength = 0;
	int bytesPerLine = 16;
	uint64_t totalLines = 0;
	double lineInPix = 0.0;
	double pixInLines = 0.0;
	int barTop = 0;
	int barBottom = 0;
	int barHeight = 0;
};

inline bool RangeDiffers(const BufferSlice& a, const BufferSlice& b, size_t byteStart, size_t byteEnd)
{
	if (byteStart >= byteEnd)
		return false;

	const size_t lenA = (a.data != nullptr) ? a.length : 0;
	const size_t lenB = (b.data != nullptr) ? b.length : 0;

	const size_t aStart = (std::min)(byteStart, lenA);
	const size_t aEnd = (std::min)(byteEnd, lenA);
	const size_t bStart = (std::min)(byteStart, lenB);
	const size_t bEnd = (std::min)(byteEnd, lenB);

	const size_t countA = aEnd - aStart;
	const size_t countB = bEnd - bStart;
	if (countA != countB)
		return true;
	if (countA == 0)
		return false;

	return std::memcmp(a.data + aStart, b.data + bStart, countA) != 0;
}

inline Metrics ComputeMetrics(size_t maxLength, int bytesPerLine, int clientHeight, int yOffset, double maxLinePix)
{
	Metrics m;
	m.maxLength = maxLength;
	m.bytesPerLine = (bytesPerLine > 0) ? bytesPerLine : 16;

	const int hTotal = (std::max)(1, clientHeight - 2 * yOffset);
	if (maxLength == 0)
	{
		m.totalLines = 0;
		m.lineInPix = 0.0;
		m.pixInLines = 0.0;
		m.barHeight = 0;
		m.barTop = yOffset - 1;
		m.barBottom = yOffset + 1;
		return m;
	}

	const uint64_t bpl = static_cast<uint64_t>(m.bytesPerLine);
	m.totalLines = (static_cast<uint64_t>(maxLength) + bpl - 1) / bpl;
	m.lineInPix = static_cast<double>(hTotal) / static_cast<double>(m.totalLines);
	if (m.lineInPix > maxLinePix)
		m.lineInPix = maxLinePix;
	m.pixInLines = 1.0 / m.lineInPix;

	m.barHeight = static_cast<int>(std::lround(m.lineInPix * static_cast<double>(m.totalLines)));
	m.barHeight = (std::clamp)(m.barHeight, 1, hTotal);
	m.barTop = yOffset - 1;
	m.barBottom = yOffset + m.barHeight + 1;
	return m;
}

inline void BuildDiffSpans(
	const BufferSlice buffers[3],
	int nBuffers,
	const Metrics& metrics,
	int yOffset,
	std::vector<DiffSpan> outSpans[3])
{
	for (int pane = 0; pane < 3; ++pane)
		outSpans[pane].clear();

	if (nBuffers < 2 || nBuffers > 3 || metrics.totalLines == 0 || metrics.barHeight <= 0)
		return;

	const uint64_t bpl = static_cast<uint64_t>(metrics.bytesPerLine);
	DiffKind activeKind[3] = { DiffKind::Equal, DiffKind::Equal, DiffKind::Equal };
	int runStartY[3] = { 0, 0, 0 };

	auto flushSpan = [&](int pane, int endY)
	{
		if (activeKind[pane] != DiffKind::Equal)
		{
			outSpans[pane].push_back(DiffSpan{ runStartY[pane], endY, activeKind[pane] });
			activeKind[pane] = DiffKind::Equal;
		}
	};

	for (int py = 0; py < metrics.barHeight; ++py)
	{
		uint64_t lineStart = static_cast<uint64_t>(std::floor(static_cast<double>(py) * metrics.pixInLines));
		if (lineStart >= metrics.totalLines)
			lineStart = metrics.totalLines - 1;

		uint64_t lineEnd = static_cast<uint64_t>(std::ceil(static_cast<double>(py + 1) * metrics.pixInLines));
		if (lineEnd <= lineStart)
			lineEnd = lineStart + 1;
		if (lineEnd > metrics.totalLines)
			lineEnd = metrics.totalLines;

		const uint64_t rawStart = lineStart * bpl;
		const uint64_t rawEnd = lineEnd * bpl;
		const size_t byteStart = (rawStart >= metrics.maxLength) ? metrics.maxLength : static_cast<size_t>(rawStart);
		const size_t byteEnd = (rawEnd >= metrics.maxLength) ? metrics.maxLength : static_cast<size_t>(rawEnd);

		bool paneDiff[3] = { false, false, false };
		if (nBuffers == 2)
		{
			const bool diff01 = RangeDiffers(buffers[0], buffers[1], byteStart, byteEnd);
			paneDiff[0] = diff01;
			paneDiff[1] = diff01;
		}
		else
		{
			const bool diff01 = RangeDiffers(buffers[0], buffers[1], byteStart, byteEnd);
			const bool diff12 = RangeDiffers(buffers[1], buffers[2], byteStart, byteEnd);
			paneDiff[0] = diff01;
			paneDiff[1] = diff01 || diff12;
			paneDiff[2] = diff12;
		}

		const int y = yOffset + py;
		for (int pane = 0; pane < nBuffers; ++pane)
		{
			DiffKind kind = DiffKind::Equal;
			if (paneDiff[pane])
			{
				const size_t paneLen = (buffers[pane].data != nullptr) ? buffers[pane].length : 0;
				kind = (byteStart >= paneLen) ? DiffKind::Missing : DiffKind::Diff;
			}

			if (kind != activeKind[pane])
			{
				flushSpan(pane, y);
				if (kind != DiffKind::Equal)
				{
					activeKind[pane] = kind;
					runStartY[pane] = y;
				}
			}
		}
	}

	const int endY = yOffset + metrics.barHeight;
	for (int pane = 0; pane < nBuffers; ++pane)
		flushSpan(pane, endY);
}

} // namespace HexLocationMap
