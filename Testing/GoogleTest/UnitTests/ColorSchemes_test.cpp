#include "pch.h"
#include <gtest/gtest.h>
#include <fstream>
#include "ColorSchemes.h"
#include "Environment.h"
#include "OptionsDef.h"
#include "OptionsDiffColors.h"
#include "RegOptionsMgr.h"
#include "TFile.h"
#include "paths.h"

namespace
{
	String WriteTempIni(const String& filename, const std::string& content)
	{
		const String fullPath = paths::ConcatPath(env::GetTemporaryPath(), filename);
		std::ofstream out(fullPath.c_str(), std::ios::binary | std::ios::trunc);
		out.write(content.data(), static_cast<std::streamsize>(content.size()));
		out.close();
		return fullPath;
	}

	TEST(ColorSchemesTest, OptionalColorOptionsDefaultToColorNone)
	{
		CRegOptionsMgr mgr(_T("Thingamahoochie\\WinMerge\\UnitTestingColorSchemes"));
		mgr.SetSerializing(false);
		Options::DiffColors::Init(&mgr);

		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_DIFF_TEXT)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SELECTED_BINARY_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SELECTED_BINARY_DIFF_TEXT)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_SEPARATOR)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_DIFF_DELETED)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_SELECTED_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_ADDITION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_DELETION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_MODIFICATION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_FOCUS)));
	}

	TEST(ColorSchemesTest, ResolveColorFallsBackWhenColorNone)
	{
		const CEColor fallback(0x112233u);
		const CEColor explicitClr(0x445566u);
		EXPECT_EQ(static_cast<uint32_t>(fallback),
			static_cast<uint32_t>(Options::DiffColors::ResolveColor(Options::DiffColors::COLOR_NONE, fallback)));
		EXPECT_EQ(static_cast<uint32_t>(explicitClr),
			static_cast<uint32_t>(Options::DiffColors::ResolveColor(explicitClr, fallback)));
	}

	TEST(ColorSchemesTest, ImportColorSchemeResetsOptionalColorsOnLegacyIni)
	{
		CRegOptionsMgr mgr(_T("Thingamahoochie\\WinMerge\\UnitTestingColorSchemes"));
		mgr.SetSerializing(false);
		Options::DiffColors::Init(&mgr);

		const String modernIni = WriteTempIni(_T("wm_colorscheme_modern_test.ini"),
			"[WinMerge]\r\n"
			"Settings/DifferenceColor=0x2b2b10\r\n"
			"Settings/DifferenceDeletedColor=0x261b2b\r\n"
			"Settings/SelectedDifferenceColor=0x452e14\r\n"
			"Settings/BinaryDifferenceColor=0x464c0f\r\n"
			"Settings/BinaryDifferenceTextColor=0xfcfaf8\r\n"
			"Settings/SelectedBinaryDifferenceColor=0xa16903\r\n"
			"Settings/SelectedBinaryDifferenceTextColor=0xfcfaf8\r\n"
			"Settings/BinarySeparatorColor=0x554133\r\n"
			"Settings/LocationPaneDiffColor=0x0b9ef5\r\n"
			"Settings/LocationPaneDiffDeletedColor=0x5e3ff4\r\n"
			"Settings/LocationPaneSelectedDiffColor=0xf8bd38\r\n"
			"Settings/SemanticAdditionColor=0x81b910\r\n"
			"Settings/SemanticDeletionColor=0x5e3ff4\r\n"
			"Settings/SemanticModificationColor=0x0b9ef5\r\n"
			"Settings/SemanticFocusColor=0xf8bd38\r\n");

		const String legacyIni = WriteTempIni(_T("wm_colorscheme_legacy_test.ini"),
			"[WinMerge]\r\n"
			"Settings/DifferenceColor=0x293d37\r\n"
			"Settings/DifferenceDeletedColor=0x18184b\r\n"
			"Settings/SelectedDifferenceColor=0x2a5a4b\r\n");

		EXPECT_EQ(COption::OPT_OK, ColorSchemes::ImportColorScheme(&mgr, modernIni));
		EXPECT_EQ(0x464c0fu, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_DIFF)));
		EXPECT_EQ(0xa16903u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SELECTED_BINARY_DIFF)));
		EXPECT_EQ(0x554133u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_SEPARATOR)));
		EXPECT_EQ(0x0b9ef5u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_DIFF)));
		EXPECT_EQ(0x81b910u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_ADDITION)));
		EXPECT_EQ(0x5e3ff4u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_DELETION)));
		EXPECT_EQ(0x0b9ef5u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_MODIFICATION)));
		EXPECT_EQ(0xf8bd38u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_FOCUS)));

		// Switching to a legacy custom .ini without the new keys must reset them to COLOR_NONE
		EXPECT_EQ(COption::OPT_OK, ColorSchemes::ImportColorScheme(&mgr, legacyIni));
		EXPECT_EQ(0x293d37u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_DIFF_TEXT)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SELECTED_BINARY_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SELECTED_BINARY_DIFF_TEXT)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_BINARY_SEPARATOR)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_DIFF_DELETED)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_LOCATION_SELECTED_DIFF)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_ADDITION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_DELETION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_MODIFICATION)));
		EXPECT_EQ(Options::DiffColors::COLOR_NONE, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_FOCUS)));

		TFile(modernIni).remove();
		TFile(legacyIni).remove();
	}

	TEST(ColorSchemesTest, ImportColorSchemeMissingFilePreservesExistingColors)
	{
		CRegOptionsMgr mgr(_T("Thingamahoochie\\WinMerge\\UnitTestingColorSchemes"));
		mgr.SetSerializing(false);
		Options::DiffColors::Init(&mgr);
		mgr.SaveOption(OPT_CLR_SEMANTIC_FOCUS, static_cast<int>(0xf8bd38u));

		const String missingIni = paths::ConcatPath(env::GetTemporaryPath(), _T("wm_colorscheme_does_not_exist_test.ini"));
		EXPECT_EQ(COption::OPT_NOTFOUND, ColorSchemes::ImportColorScheme(&mgr, missingIni));
		EXPECT_EQ(0xf8bd38u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_FOCUS)));
		EXPECT_EQ(COption::OPT_NOTFOUND, ColorSchemes::ImportColorScheme(&mgr, env::GetTemporaryPath()));
		EXPECT_EQ(0xf8bd38u, static_cast<uint32_t>(mgr.GetInt(OPT_CLR_SEMANTIC_FOCUS)));
	}

	TEST(ColorSchemesTest, LoadAndSaveRoundTripOptionalColors)
	{
		CRegOptionsMgr mgr(_T("Thingamahoochie\\WinMerge\\UnitTestingColorSchemes"));
		mgr.SetSerializing(false);
		Options::DiffColors::Init(&mgr);

		COLORSETTINGS saved{};
		Options::DiffColors::Load(&mgr, saved);
		saved.clrBinaryDiff = CEColor(0x464c0fu);
		saved.clrBinaryDiffText = CEColor(0xfcfaf8u);
		saved.clrSelBinaryDiff = CEColor(0xa16903u);
		saved.clrSelBinaryDiffText = CEColor(0xfcfaf8u);
		saved.clrBinarySeparator = CEColor(0x554133u);
		saved.clrLocationDiff = CEColor(0x0b9ef5u);
		saved.clrLocationDiffDeleted = CEColor(0x5e3ff4u);
		saved.clrLocationSelDiff = CEColor(0xf8bd38u);
		saved.clrSemanticAddition = CEColor(0x81b910u);
		saved.clrSemanticDeletion = CEColor(0x5e3ff4u);
		saved.clrSemanticModification = CEColor(0x0b9ef5u);
		saved.clrSemanticFocus = CEColor(0xf8bd38u);
		Options::DiffColors::Save(&mgr, saved);

		COLORSETTINGS loaded{};
		Options::DiffColors::Load(&mgr, loaded);
		EXPECT_EQ(0x464c0fu, static_cast<uint32_t>(loaded.clrBinaryDiff));
		EXPECT_EQ(0xfcfaf8u, static_cast<uint32_t>(loaded.clrBinaryDiffText));
		EXPECT_EQ(0xa16903u, static_cast<uint32_t>(loaded.clrSelBinaryDiff));
		EXPECT_EQ(0xfcfaf8u, static_cast<uint32_t>(loaded.clrSelBinaryDiffText));
		EXPECT_EQ(0x554133u, static_cast<uint32_t>(loaded.clrBinarySeparator));
		EXPECT_EQ(0x0b9ef5u, static_cast<uint32_t>(loaded.clrLocationDiff));
		EXPECT_EQ(0x5e3ff4u, static_cast<uint32_t>(loaded.clrLocationDiffDeleted));
		EXPECT_EQ(0xf8bd38u, static_cast<uint32_t>(loaded.clrLocationSelDiff));
		EXPECT_EQ(0x81b910u, static_cast<uint32_t>(loaded.clrSemanticAddition));
		EXPECT_EQ(0x5e3ff4u, static_cast<uint32_t>(loaded.clrSemanticDeletion));
		EXPECT_EQ(0x0b9ef5u, static_cast<uint32_t>(loaded.clrSemanticModification));
		EXPECT_EQ(0xf8bd38u, static_cast<uint32_t>(loaded.clrSemanticFocus));
	}
}
