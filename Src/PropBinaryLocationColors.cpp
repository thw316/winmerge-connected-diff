/**
 * @file  PropBinaryLocationColors.cpp
 *
 * @brief Implementation of PropBinaryLocationColors property page
 */

#include "stdafx.h"
#include "PropBinaryLocationColors.h"
#include "OptionsCustomColors.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "OptionsPanel.h"
#include "MyColorDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

PropBinaryLocationColors::PropBinaryLocationColors(COptionsMgr *optionsMgr)
 : OptionsPanel(optionsMgr, PropBinaryLocationColors::IDD)
 , m_clrBinaryDiff(COLOR_NONE)
 , m_clrBinaryDiffText(COLOR_NONE)
 , m_clrSelBinaryDiff(COLOR_NONE)
 , m_clrSelBinaryDiffText(COLOR_NONE)
 , m_clrBinarySep(COLOR_NONE)
 , m_clrLocationDiff(COLOR_NONE)
 , m_clrLocationDiffDeleted(COLOR_NONE)
 , m_clrLocationSelDiff(COLOR_NONE)
 , m_clrSemanticAddition(COLOR_NONE)
 , m_clrSemanticDeletion(COLOR_NONE)
 , m_clrSemanticModification(COLOR_NONE)
 , m_clrSemanticFocus(COLOR_NONE)
 , m_cCustColors()
{
	BindOption(OPT_CLR_BINARY_DIFF, m_clrBinaryDiff, IDC_BINARY_DIFF_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_BINARY_DIFF_TEXT, m_clrBinaryDiffText, IDC_BINARY_DIFF_TEXT_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SELECTED_BINARY_DIFF, m_clrSelBinaryDiff, IDC_SEL_BINARY_DIFF_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SELECTED_BINARY_DIFF_TEXT, m_clrSelBinaryDiffText, IDC_SEL_BINARY_DIFF_TEXT_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_BINARY_SEPARATOR, m_clrBinarySep, IDC_BINARY_SEP_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_LOCATION_DIFF, m_clrLocationDiff, IDC_LOCATION_DIFF_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_LOCATION_DIFF_DELETED, m_clrLocationDiffDeleted, IDC_LOCATION_DIFF_DELETED_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_LOCATION_SELECTED_DIFF, m_clrLocationSelDiff, IDC_LOCATION_SEL_DIFF_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SEMANTIC_ADDITION, m_clrSemanticAddition, IDC_SEMANTIC_ADDITION_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SEMANTIC_DELETION, m_clrSemanticDeletion, IDC_SEMANTIC_DELETION_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SEMANTIC_MODIFICATION, m_clrSemanticModification, IDC_SEMANTIC_MODIFICATION_COLOR, DDX_ColorButton);
	BindOption(OPT_CLR_SEMANTIC_FOCUS, m_clrSemanticFocus, IDC_SEMANTIC_FOCUS_COLOR, DDX_ColorButton);
}

void PropBinaryLocationColors::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_BINARY_DIFF_COLOR, m_cBinaryDiff);
	DDX_Control(pDX, IDC_BINARY_DIFF_TEXT_COLOR, m_cBinaryDiffText);
	DDX_Control(pDX, IDC_SEL_BINARY_DIFF_COLOR, m_cSelBinaryDiff);
	DDX_Control(pDX, IDC_SEL_BINARY_DIFF_TEXT_COLOR, m_cSelBinaryDiffText);
	DDX_Control(pDX, IDC_BINARY_SEP_COLOR, m_cBinarySep);
	DDX_Control(pDX, IDC_LOCATION_DIFF_COLOR, m_cLocationDiff);
	DDX_Control(pDX, IDC_LOCATION_DIFF_DELETED_COLOR, m_cLocationDiffDeleted);
	DDX_Control(pDX, IDC_LOCATION_SEL_DIFF_COLOR, m_cLocationSelDiff);
	DDX_Control(pDX, IDC_SEMANTIC_ADDITION_COLOR, m_cSemanticAddition);
	DDX_Control(pDX, IDC_SEMANTIC_DELETION_COLOR, m_cSemanticDeletion);
	DDX_Control(pDX, IDC_SEMANTIC_MODIFICATION_COLOR, m_cSemanticModification);
	DDX_Control(pDX, IDC_SEMANTIC_FOCUS_COLOR, m_cSemanticFocus);
	DoDataExchangeBindOptions(pDX);
	UpdateColorButtonsState();
}

BEGIN_MESSAGE_MAP(PropBinaryLocationColors, OptionsPanel)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_BINARY_DIFF_COLOR, IDC_SEMANTIC_FOCUS_COLOR, BrowseColor)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_BINARY_DIFF_USE_COLOR, IDC_SEMANTIC_FOCUS_USE_COLOR, OnUseCheckboxRange)
END_MESSAGE_MAP()

void PropBinaryLocationColors::BrowseColor(unsigned id)
{
	CColorButton& colorButton = *dynamic_cast<CColorButton*>(GetDlgItem(id));
	CMyColorDialog dialog(colorButton.GetColor());
	Options::CustomColors::Load(GetOptionsMgr(), m_cCustColors.data());
	dialog.m_cc.lpCustColors = m_cCustColors.data();

	if (dialog.DoModal() == IDOK)
		colorButton.SetColor(dialog.GetColor());
	Options::CustomColors::Save(GetOptionsMgr(), m_cCustColors.data());
}

void PropBinaryLocationColors::UpdateColorButtonState(int checkboxId, CColorButton& btn)
{
	const bool enabled = (btn.GetColor() != COLOR_NONE);
	CheckDlgButton(checkboxId, enabled ? BST_CHECKED : BST_UNCHECKED);
	btn.ShowWindow(enabled ? SW_SHOW : SW_HIDE);
}

void PropBinaryLocationColors::UpdateColorButtonsState()
{
	UpdateColorButtonState(IDC_BINARY_DIFF_USE_COLOR, m_cBinaryDiff);
	UpdateColorButtonState(IDC_BINARY_DIFF_USE_TEXT_COLOR, m_cBinaryDiffText);
	UpdateColorButtonState(IDC_SEL_BINARY_DIFF_USE_COLOR, m_cSelBinaryDiff);
	UpdateColorButtonState(IDC_SEL_BINARY_DIFF_USE_TEXT_COLOR, m_cSelBinaryDiffText);
	UpdateColorButtonState(IDC_BINARY_SEP_USE_COLOR, m_cBinarySep);
	UpdateColorButtonState(IDC_LOCATION_DIFF_USE_COLOR, m_cLocationDiff);
	UpdateColorButtonState(IDC_LOCATION_DIFF_DELETED_USE_COLOR, m_cLocationDiffDeleted);
	UpdateColorButtonState(IDC_LOCATION_SEL_DIFF_USE_COLOR, m_cLocationSelDiff);
	UpdateColorButtonState(IDC_SEMANTIC_ADDITION_USE_COLOR, m_cSemanticAddition);
	UpdateColorButtonState(IDC_SEMANTIC_DELETION_USE_COLOR, m_cSemanticDeletion);
	UpdateColorButtonState(IDC_SEMANTIC_MODIFICATION_USE_COLOR, m_cSemanticModification);
	UpdateColorButtonState(IDC_SEMANTIC_FOCUS_USE_COLOR, m_cSemanticFocus);
}

void PropBinaryLocationColors::OnUseColorDefault(int checkboxId, int colorButtonId, COLORREF defaultColor)
{
	CColorButton* cButton = dynamic_cast<CColorButton*>(GetDlgItem(colorButtonId));
	if (cButton == nullptr)
		return;
	if (IsDlgButtonChecked(checkboxId) != 0)
	{
		cButton->ShowWindow(SW_SHOW);
		cButton->SetColor((defaultColor != COLOR_NONE) ? defaultColor : 0);
	}
	else
	{
		cButton->ShowWindow(SW_HIDE);
		cButton->SetColor(COLOR_NONE);
	}
}

void PropBinaryLocationColors::OnUseColorOption(int checkboxId, int colorButtonId, const String& fallbackOption)
{
	const COLORREF initClr = static_cast<COLORREF>(GetOptionsMgr()->GetInt(fallbackOption));
	OnUseColorDefault(checkboxId, colorButtonId, initClr);
}

void PropBinaryLocationColors::OnUseCheckboxRange(UINT checkboxId)
{
	switch (checkboxId)
	{
	case IDC_BINARY_DIFF_USE_COLOR:
		OnUseColorOption(checkboxId, IDC_BINARY_DIFF_COLOR, OPT_CLR_DIFF);
		break;
	case IDC_BINARY_DIFF_USE_TEXT_COLOR:
		OnUseColorOption(checkboxId, IDC_BINARY_DIFF_TEXT_COLOR, OPT_CLR_DIFF_TEXT);
		break;
	case IDC_SEL_BINARY_DIFF_USE_COLOR:
		OnUseColorOption(checkboxId, IDC_SEL_BINARY_DIFF_COLOR, OPT_CLR_SELECTED_DIFF);
		break;
	case IDC_SEL_BINARY_DIFF_USE_TEXT_COLOR:
		OnUseColorOption(checkboxId, IDC_SEL_BINARY_DIFF_TEXT_COLOR, OPT_CLR_SELECTED_DIFF_TEXT);
		break;
	case IDC_BINARY_SEP_USE_COLOR:
		OnUseColorDefault(checkboxId, IDC_BINARY_SEP_COLOR, RGB(148, 163, 184));
		break;
	case IDC_LOCATION_DIFF_USE_COLOR:
		OnUseColorOption(checkboxId, IDC_LOCATION_DIFF_COLOR, OPT_CLR_DIFF);
		break;
	case IDC_LOCATION_DIFF_DELETED_USE_COLOR:
		OnUseColorOption(checkboxId, IDC_LOCATION_DIFF_DELETED_COLOR, OPT_CLR_DIFF_DELETED);
		break;
	case IDC_LOCATION_SEL_DIFF_USE_COLOR:
		OnUseColorOption(checkboxId, IDC_LOCATION_SEL_DIFF_COLOR, OPT_CLR_SELECTED_DIFF);
		break;
	case IDC_SEMANTIC_ADDITION_USE_COLOR:
		OnUseColorDefault(checkboxId, IDC_SEMANTIC_ADDITION_COLOR, RGB(16, 185, 129));
		break;
	case IDC_SEMANTIC_DELETION_USE_COLOR:
		OnUseColorDefault(checkboxId, IDC_SEMANTIC_DELETION_COLOR, RGB(244, 63, 94));
		break;
	case IDC_SEMANTIC_MODIFICATION_USE_COLOR:
		OnUseColorDefault(checkboxId, IDC_SEMANTIC_MODIFICATION_COLOR, RGB(245, 158, 11));
		break;
	case IDC_SEMANTIC_FOCUS_USE_COLOR:
		OnUseColorDefault(checkboxId, IDC_SEMANTIC_FOCUS_COLOR, RGB(56, 189, 248));
		break;
	default:
		break;
	}
}
