/**
 * @file  PropBinaryLocationColors.h
 *
 * @brief Declaration file for PropBinaryLocationColors property page
 *
 */
#pragma once

#include "ColorButton.h"
#include "OptionsPanel.h"
#include "OptionsDiffColors.h"
#include <array>

class COptionsMgr;

constexpr int CustomBinaryLocationColorsAmount = 16;

/** @brief Property page for binary compare, location pane, and semantic accent colors */
class PropBinaryLocationColors : public OptionsPanel
{
public:
	explicit PropBinaryLocationColors(COptionsMgr *optionsMgr);

private:
	enum { IDD = IDD_PROPPAGE_COLORS_BINARY_LOCATION };
	CColorButton m_cBinaryDiff;
	CColorButton m_cBinaryDiffText;
	CColorButton m_cSelBinaryDiff;
	CColorButton m_cSelBinaryDiffText;
	CColorButton m_cBinarySep;
	CColorButton m_cLocationDiff;
	CColorButton m_cLocationDiffDeleted;
	CColorButton m_cLocationSelDiff;
	CColorButton m_cSemanticAddition;
	CColorButton m_cSemanticDeletion;
	CColorButton m_cSemanticModification;
	CColorButton m_cSemanticFocus;
	unsigned m_clrBinaryDiff;
	unsigned m_clrBinaryDiffText;
	unsigned m_clrSelBinaryDiff;
	unsigned m_clrSelBinaryDiffText;
	unsigned m_clrBinarySep;
	unsigned m_clrLocationDiff;
	unsigned m_clrLocationDiffDeleted;
	unsigned m_clrLocationSelDiff;
	unsigned m_clrSemanticAddition;
	unsigned m_clrSemanticDeletion;
	unsigned m_clrSemanticModification;
	unsigned m_clrSemanticFocus;

protected:
	virtual void DoDataExchange(CDataExchange* pDX) override;

protected:
	static constexpr COLORREF COLOR_NONE = Options::DiffColors::COLOR_NONE;

	void BrowseColor(unsigned id);
	void UpdateColorButtonState(int checkboxId, CColorButton& btn);
	void UpdateColorButtonsState();

	void OnUseColorOption(int checkboxId, int colorButtonId, const String& fallbackOption);
	void OnUseColorDefault(int checkboxId, int colorButtonId, COLORREF defaultColor);

	afx_msg void OnUseCheckboxRange(UINT checkboxId);
	DECLARE_MESSAGE_MAP()

	std::array<COLORREF, CustomBinaryLocationColorsAmount> m_cCustColors;
};
