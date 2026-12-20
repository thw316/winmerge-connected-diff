#include "pch.h"
#include <gtest/gtest.h>
#include "DiffContext.h"
#include "PathContext.h"
#include "CompareEngines/BinaryCompare.h"
#include "HexLocationMap.h"
#include "DiffWrapper.h"
#include <fstream>

namespace
{
	struct TempFile
	{
		TempFile(const std::string& filename, const char *data, size_t len) : m_filename(filename)
		{
			std::ofstream ostr(filename.c_str(), std::ios::out|std::ios::binary|std::ios::trunc);
			ostr.write(data, len);
		}
		~TempFile()
		{
			remove(m_filename.c_str());
		}
		std::string m_filename;
	};

	// The fixture for testing paths functions.
	class BinaryCompareTest : public testing::Test
	{
	protected:
		// You can remove any or all of the following functions if its body
		// is	empty.

		BinaryCompareTest()
		{
			// You can do set-up work for each test	here.
		}

		virtual ~BinaryCompareTest()
		{
			// You can do clean-up work	that doesn't throw exceptions here.
		}

		// If	the	constructor	and	destructor are not enough for setting up
		// and cleaning up each test, you can define the following methods:

		virtual void SetUp()
		{
			// before each test).
		}

		virtual void TearDown()
		{
			// Code	here will be called	immediately	after each test	(right
			// before the destructor).
		}

		// Objects declared here can be used by all tests in the test case for Foo.
	};

	TEST_F(BinaryCompareTest, SameSize)
	{
		PathContext paths;
		paths.SetLeft(_T("."));
		paths.SetRight(_T("."));
		CDiffContext ctxt(paths, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc(ctxt);
		PathContext paths3;
		paths3.SetLeft(_T("."));
		paths3.SetMiddle(_T("."));
		paths3.SetRight(_T("."));
		CDiffContext ctxt3(paths3, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc3(ctxt3);
		DIFFITEM di;

		{
			TempFile l1("A", "1", 1);
			TempFile r1("B", "1", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			bc.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::SAME), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "1", 1);
			TempFile r1("B", "2", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			bc.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "1", 1);
			TempFile m1("B", "1", 1);
			TempFile r1("C", "1", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffcode.setSideFlag(2);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[2].SetFile(_T("C"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			di.diffFileInfo[2].size = 1;
			bc3.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::SAME), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "1", 1);
			TempFile m1("B", "1", 1);
			TempFile r1("C", "2", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffcode.setSideFlag(2);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[2].SetFile(_T("C"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			di.diffFileInfo[2].size = 1;
			bc3.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF3RDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "1", 1);
			TempFile m1("B", "2", 1);
			TempFile r1("C", "1", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffcode.setSideFlag(2);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[2].SetFile(_T("C"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			di.diffFileInfo[2].size = 1;
			bc3.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF2NDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "2", 1);
			TempFile m1("B", "1", 1);
			TempFile r1("C", "1", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffcode.setSideFlag(2);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[2].SetFile(_T("C"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			di.diffFileInfo[2].size = 1;
			bc3.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF1STONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}

		{
			TempFile l1("A", "1", 1);
			TempFile m1("B", "2", 1);
			TempFile r1("C", "3", 1);
			di.diffcode.setSideFlag(0);
			di.diffcode.setSideFlag(1);
			di.diffcode.setSideFlag(2);
			di.diffFileInfo[0].SetFile(_T("A"));
			di.diffFileInfo[1].SetFile(_T("B"));
			di.diffFileInfo[2].SetFile(_T("C"));
			di.diffFileInfo[0].size = 1;
			di.diffFileInfo[1].size = 1;
			di.diffFileInfo[2].size = 1;
			bc3.CompareFiles(di);
			EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
		}
	}

	TEST_F(BinaryCompareTest, DifferentSize)
	{
		PathContext paths;
		paths.SetLeft(_T("."));
		paths.SetRight(_T("."));
		CDiffContext ctxt(paths, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc(ctxt);

		PathContext paths3;
		paths3.SetLeft(_T("."));
		paths3.SetMiddle(_T("."));
		paths3.SetRight(_T("."));
		CDiffContext ctxt3(paths3, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc3(ctxt3);

		DIFFITEM di;

		TempFile l1("A", "1", 1);
		TempFile m1("B", "1", 1);
		TempFile r1("C", "1", 1);
		TempFile l2("Ae", "", 0);
		TempFile m2("Be", "", 0);
		TempFile r2("Ce", "", 0);

		di.diffcode.setSideFlag(0);
		di.diffcode.unsetSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = DirItem::FILE_SIZE_NONE;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.unsetSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[0].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[1].size = 1;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.unsetSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("Ae"));
		di.diffFileInfo[1].SetFile(_T("NUL"));
		di.diffFileInfo[0].size = 0;
		di.diffFileInfo[1].size = DirItem::FILE_SIZE_NONE;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.unsetSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("NUL"));
		di.diffFileInfo[1].SetFile(_T("Be"));
		di.diffFileInfo[0].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[1].size = 0;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 2;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[2].SetFile(_T("C"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 1;
		di.diffFileInfo[2].size = 2;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF3RDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[2].SetFile(_T("C"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 2;
		di.diffFileInfo[2].size = 1;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF2NDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[2].SetFile(_T("C"));
		di.diffFileInfo[0].size = 2;
		di.diffFileInfo[1].size = 1;
		di.diffFileInfo[2].size = 1;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF1STONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.unsetSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("NUL"));
		di.diffFileInfo[1].SetFile(_T("Be"));
		di.diffFileInfo[2].SetFile(_T("Ce"));
		di.diffFileInfo[0].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[1].size = 0;
		di.diffFileInfo[2].size = 0;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF1STONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.unsetSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("Ae"));
		di.diffFileInfo[1].SetFile(_T("NUL"));
		di.diffFileInfo[2].SetFile(_T("Ce"));
		di.diffFileInfo[0].size = 0;
		di.diffFileInfo[1].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[2].size = 0;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF2NDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.unsetSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("Ae"));
		di.diffFileInfo[1].SetFile(_T("Be"));
		di.diffFileInfo[2].SetFile(_T("NUL"));
		di.diffFileInfo[0].size = 0;
		di.diffFileInfo[1].size = 0;
		di.diffFileInfo[2].size = DirItem::FILE_SIZE_NONE;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF3RDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.unsetSideFlag(1);
		di.diffcode.unsetSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("Ae"));
		di.diffFileInfo[1].SetFile(_T("NUL"));
		di.diffFileInfo[2].SetFile(_T("NUL"));
		di.diffFileInfo[0].size = 0;
		di.diffFileInfo[1].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[2].size = DirItem::FILE_SIZE_NONE;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF1STONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.unsetSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.unsetSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("NUL"));
		di.diffFileInfo[1].SetFile(_T("Be"));
		di.diffFileInfo[2].SetFile(_T("NUL"));
		di.diffFileInfo[0].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[1].size = 0;
		di.diffFileInfo[2].size = DirItem::FILE_SIZE_NONE;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF2NDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.unsetSideFlag(0);
		di.diffcode.unsetSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("NUL"));
		di.diffFileInfo[1].SetFile(_T("NUL"));
		di.diffFileInfo[2].SetFile(_T("Ce"));
		di.diffFileInfo[0].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[1].size = DirItem::FILE_SIZE_NONE;
		di.diffFileInfo[2].size = 0;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::DIFF | DIFFCODE::DIFF3RDONLY), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

	}

	TEST_F(BinaryCompareTest, Error)
	{
		PathContext paths;
		paths.SetLeft(_T("."));
		paths.SetRight(_T("."));
		CDiffContext ctxt(paths, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc(ctxt);

		PathContext paths3;
		paths3.SetLeft(_T("."));
		paths3.SetMiddle(_T("."));
		paths3.SetRight(_T("."));
		CDiffContext ctxt3(paths3, CMP_BINARY_CONTENT);
		CompareEngines::BinaryCompare bc3(ctxt3);

		DIFFITEM di;

		TempFile l1("A", "1", 1);
		TempFile r1("B", "1", 1);

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("/1>"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 1;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::CMPERR), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("/2>"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 1;
		bc.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::CMPERR), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));

		di.diffcode.setSideFlag(0);
		di.diffcode.setSideFlag(1);
		di.diffcode.setSideFlag(2);
		di.diffFileInfo[0].SetFile(_T("A"));
		di.diffFileInfo[1].SetFile(_T("B"));
		di.diffFileInfo[2].SetFile(_T("/3>"));
		di.diffFileInfo[0].size = 1;
		di.diffFileInfo[1].size = 1;
		di.diffFileInfo[2].size = 1;
		bc3.CompareFiles(di);
		EXPECT_EQ(int(DIFFCODE::FILE|DIFFCODE::CMPERR), di.diffcode.diffcode & (DIFFCODE::TYPEFLAGS | DIFFCODE::COMPAREFLAGS | DIFFCODE::COMPAREFLAGS3WAY));
	}

	TEST(HexLocationMapTest, EmptyAndIdenticalBuffers)
	{
		HexLocationMap::BufferSlice empty[3] = {};
		std::vector<HexLocationMap::DiffSpan> spans[3];
		auto m0 = HexLocationMap::ComputeMetrics(0, 16, 400, 5, 4.0);
		EXPECT_EQ(0u, m0.totalLines);
		EXPECT_EQ(0, m0.barHeight);
		HexLocationMap::BuildDiffSpans(empty, 2, m0, 5, spans);
		EXPECT_TRUE(spans[0].empty());
		EXPECT_TRUE(spans[1].empty());

		std::vector<uint8_t> a(1024, 0x5A);
		std::vector<uint8_t> b(1024, 0x5A);
		HexLocationMap::BufferSlice slices[3] = { { a.data(), a.size() }, { b.data(), b.size() }, {} };
		auto m1 = HexLocationMap::ComputeMetrics(1024, 16, 400, 5, 4.0);
		EXPECT_EQ(64u, m1.totalLines);
		HexLocationMap::BuildDiffSpans(slices, 2, m1, 5, spans);
		EXPECT_TRUE(spans[0].empty());
		EXPECT_TRUE(spans[1].empty());
	}

	TEST(HexLocationMapTest, DetectsSingleByteDiffsInLargeBuffer)
	{
		std::vector<uint8_t> a(65536, 0x00);
		std::vector<uint8_t> b(65536, 0x00);
		// Single-byte diffs near top, middle, and bottom
		b[0x10] = 0xFF;
		b[0x8000] = 0xAA;
		b[0xFFF0] = 0x55;

		HexLocationMap::BufferSlice slices[3] = { { a.data(), a.size() }, { b.data(), b.size() }, {} };
		std::vector<HexLocationMap::DiffSpan> spans[3];
		auto m = HexLocationMap::ComputeMetrics(a.size(), 16, 410, 5, 4.0);
		EXPECT_EQ(4096u, m.totalLines);
		EXPECT_EQ(400, m.barHeight);
		HexLocationMap::BuildDiffSpans(slices, 2, m, 5, spans);

		EXPECT_EQ(3u, spans[0].size());
		EXPECT_EQ(3u, spans[1].size());
		for (size_t i = 0; i < spans[0].size(); ++i)
		{
			EXPECT_EQ(HexLocationMap::DiffKind::Diff, spans[0][i].kind);
			EXPECT_EQ(HexLocationMap::DiffKind::Diff, spans[1][i].kind);
			EXPECT_LT(spans[0][i].topY, spans[0][i].bottomY);
		}
		// Top diff near y=5, middle near y=205, bottom near y=404
		EXPECT_LE(spans[0][0].topY, 6);
		EXPECT_GE(spans[0][1].topY, 200);
		EXPECT_LE(spans[0][1].bottomY, 210);
		EXPECT_GE(spans[0][2].bottomY, 404);
	}

	TEST(HexLocationMapTest, UnequalLengthsMarkMissingOnShorterSide)
	{
		std::vector<uint8_t> shorter(256, 0x11);
		std::vector<uint8_t> longer(512, 0x11);
		HexLocationMap::BufferSlice slices[3] = { { shorter.data(), shorter.size() }, { longer.data(), longer.size() }, {} };
		std::vector<HexLocationMap::DiffSpan> spans[3];
		auto m = HexLocationMap::ComputeMetrics(512, 16, 400, 5, 4.0);
		EXPECT_EQ(32u, m.totalLines);
		// Capped at MAX_LINEPIX = 4.0 => 32 * 4 = 128 px
		EXPECT_EQ(128, m.barHeight);
		HexLocationMap::BuildDiffSpans(slices, 2, m, 5, spans);

		ASSERT_EQ(1u, spans[0].size());
		ASSERT_EQ(1u, spans[1].size());
		EXPECT_EQ(HexLocationMap::DiffKind::Missing, spans[0][0].kind);
		EXPECT_EQ(HexLocationMap::DiffKind::Diff, spans[1][0].kind);
		EXPECT_EQ(5 + 64, spans[0][0].topY);
		EXPECT_EQ(5 + 128, spans[0][0].bottomY);
	}

	TEST(HexLocationMapTest, ThreeWayDiffsFollowMiddleSiblingSemantics)
	{
		std::vector<uint8_t> left(512, 0x00);
		std::vector<uint8_t> mid(512, 0x00);
		std::vector<uint8_t> right(512, 0x00);
		// Left-only diff in first quarter
		left[0x10] = 0x01;
		// Right-only diff in last quarter
		right[0x1F0] = 0x02;

		HexLocationMap::BufferSlice slices[3] = {
			{ left.data(), left.size() },
			{ mid.data(), mid.size() },
			{ right.data(), right.size() }
		};
		std::vector<HexLocationMap::DiffSpan> spans[3];
		auto m = HexLocationMap::ComputeMetrics(512, 16, 400, 5, 4.0);
		HexLocationMap::BuildDiffSpans(slices, 3, m, 5, spans);

		// Left has 1 diff (top), Right has 1 diff (bottom), Middle sees both
		EXPECT_EQ(1u, spans[0].size());
		EXPECT_EQ(2u, spans[1].size());
		EXPECT_EQ(1u, spans[2].size());
	}

}  // namespace

