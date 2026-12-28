#pragma once

#include "cecolor.h"

/** 
 * @brief Color settings.
 */
struct COLORSETTINGS
{
	CEColor	clrDiff;			/**< Difference color */
	CEColor	clrDiffDeleted;		/**< Difference deleted color */
	CEColor	clrDiffText;		/**< Difference text color */
	CEColor	clrSelDiff;			/**< Selected difference color */
	CEColor	clrSelDiffDeleted;	/**< Selected difference deleted color */
	CEColor	clrSelDiffText;		/**< Selected difference text color */
	CEColor	clrTrivial;			/**< Ignored difference color */
	CEColor	clrTrivialDeleted;	/**< Ignored difference deleted color */
	CEColor	clrTrivialText;		/**< Ignored difference text color */
	CEColor	clrMoved;			/**< Moved block color */
	CEColor	clrMovedDeleted;	/**< Moved block deleted color */
	CEColor	clrMovedText;		/**< Moved block text color */
	CEColor	clrSelMoved;		/**< Selected moved block color */
	CEColor	clrSelMovedDeleted;	/**< Selected moved block deleted color */
	CEColor	clrSelMovedText;	/**< Selected moved block text color */
	CEColor	clrSNP;				/**< SNP block color */
	CEColor	clrSNPDeleted;		/**< SNP block deleted color */
	CEColor	clrSNPText;			/**< SNP block text color */
	CEColor	clrSelSNP;			/**< Selected SNP block color */
	CEColor	clrSelSNPDeleted;	/**< Selected SNP block deleted color */
	CEColor	clrSelSNPText;		/**< Selected SNP block text color */
	CEColor	clrWordDiff;		/**< Word difference color */
	CEColor	clrWordDiffDeleted;	/**< Word differenceDeleted color */
	CEColor	clrWordDiffText;	/**< Word difference text color */
	CEColor	clrSelWordDiff;		/**< Selected word difference color */
	CEColor	clrSelWordDiffDeleted;	/**< Selected word difference deleted color */
	CEColor	clrSelWordDiffText;	/**< Selected word difference text color */
	CEColor	clrBinaryDiff;		/**< Binary difference background color (COLOR_NONE = fallback) */
	CEColor	clrBinaryDiffText;	/**< Binary difference text color (COLOR_NONE = fallback) */
	CEColor	clrSelBinaryDiff;	/**< Selected binary difference background color (COLOR_NONE = fallback) */
	CEColor	clrSelBinaryDiffText;	/**< Selected binary difference text color (COLOR_NONE = fallback) */
	CEColor	clrBinarySeparator;	/**< Binary editor separator color (COLOR_NONE = default) */
	CEColor	clrLocationDiff;	/**< Location pane difference color (COLOR_NONE = fallback) */
	CEColor	clrLocationDiffDeleted;	/**< Location pane deleted difference color (COLOR_NONE = fallback) */
	CEColor	clrLocationSelDiff;	/**< Location pane selected difference color (COLOR_NONE = fallback) */
	CEColor	clrSemanticAddition;	/**< Semantic addition accent color (COLOR_NONE = default) */
	CEColor	clrSemanticDeletion;	/**< Semantic deletion accent color (COLOR_NONE = default) */
	CEColor	clrSemanticModification;/**< Semantic modification accent color (COLOR_NONE = default) */
	CEColor	clrSemanticFocus;	/**< Semantic active hunk focus ring color (COLOR_NONE = default) */
};

class COptionsMgr;

namespace Options { namespace DiffColors {

constexpr uint32_t COLOR_NONE = 0xffffffffu;

void Init(COptionsMgr *pOptionsMgr);
void Load(const COptionsMgr *pOptionsMgr, COLORSETTINGS& colors);
void Save(COptionsMgr *pOptionsMgr, const COLORSETTINGS& colors);
void ResetOptionalColors(COptionsMgr *pOptionsMgr);
inline CEColor ResolveColor(CEColor specific, CEColor fallback)
{
	return (static_cast<uint32_t>(specific) != COLOR_NONE) ? specific : fallback;
}

}}
