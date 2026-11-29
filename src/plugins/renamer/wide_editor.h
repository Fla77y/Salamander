// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace RenamerWide
{
enum class EditorField { Command, Arguments, Directory };
BOOL ExpandEditorText(const std::wstring& text, EditorField field,
                      const std::wstring& fullName, const std::wstring& shortName,
                      std::wstring& result, BOOL (*ignoreMissingEnvironment)(const WCHAR*) = NULL);
}
