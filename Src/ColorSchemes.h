#pragma once

#include "UnicodeString.h"
#include <vector>

class COptionsMgr;

namespace ColorSchemes
{
std::vector<String> GetColorSchemesFolders();
String GetPrivateColorSchemesFolder(bool useMyDocument);
bool IsPrivateColorSchemePath(const String& path);
String GetColorSchemePath(const String& name);
std::vector<String> GetColorSchemeNames();
int ImportColorScheme(COptionsMgr* pOptionsMgr, const String& path);
}
