// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once
#include "wide_editor.h"

extern char Command[MAX_PATH];
extern char Arguments[MAX_PATH];
extern char InitDir[MAX_PATH];
extern std::wstring WideEditorCommand, WideEditorArguments, WideEditorDirectory;
extern std::mutex EditorSettingsMutex;

extern CSalamanderVarStrEntry ExpCommandVariables[];
extern CSalamanderVarStrEntry ExpArgumentsVariables[];
extern CSalamanderVarStrEntry ExpInitDirVariables[];

BOOL ExecuteEditor(const WCHAR* tempFile);
