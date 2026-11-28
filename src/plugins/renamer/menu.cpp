// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"

namespace
{
BOOL WINAPI CanExecuteUnicodeMenu(int id)
{
    return id == MID_RENAME;
}

BOOL WINAPI ExecuteUnicodeMenu(HWND parent, int id, DWORD,
                              const SalamanderSdk::UnicodeMenuSelectionV2* selection)
{
    if (id != MID_RENAME || !selection)
        return FALSE;
    PARENT(parent);
    try
    {
        SG->GetConfigParameter(SALCFG_ALWAYSONTOP, &AlwaysOnTop, sizeof(AlwaysOnTop), NULL);
        // The constructor copies all borrowed selection text synchronously.
        CRenamerDialogThread* thread = new CRenamerDialogThread(selection);
        if (!thread->Create(ThreadQueue))
            delete thread;
    }
    catch (const std::bad_alloc&)
    {
        Error(IDS_LOWMEM);
    }
    // Retain the legacy selection, including when the dialog cannot start.
    return FALSE;
}
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeMenu(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeMenuV2* output)
{
    if (version != SalamanderSdk::UnicodeMenuVersion2 ||
        capacity < sizeof(*output) || !output)
        return FALSE;
    const SalamanderSdk::UnicodeMenuV2 extension{
        sizeof(extension), SalamanderSdk::UnicodeMenuVersion2,
        CanExecuteUnicodeMenu, ExecuteUnicodeMenu};
    *output = extension;
    return TRUE;
}

// ****************************************************************************
//
// CPluginInterfaceForMenuExt
//

DWORD
CPluginInterfaceForMenuExt::GetMenuItemState(int id, DWORD eventMask)
{
    CALL_STACK_MESSAGE3("CPluginInterfaceForMenuExt::GetMenuItemState(%d, 0x%X)",
                        id, eventMask);
    return 0;
}

BOOL CPluginInterfaceForMenuExt::ExecuteMenuItem(CSalamanderForOperationsAbstract* salamander, HWND parent,
                                                 int id, DWORD eventMask)
{
    CALL_STACK_MESSAGE3("CPluginInterfaceForMenuExt::ExecuteMenuItem(, , %d, 0x%X)",
                        id, eventMask);
    PARENT(parent);
    BOOL ret = FALSE;
    switch (id)
    {
    case MID_RENAME:
    {
        // The legacy renamer works on MAX_PATH-sized ANSI paths. Refuse
        // unsupported panel roots BEFORE creating its worker/dialog thread.
        char safeRoot[MAX_PATH] = {};
        if (!SG->GetPanelPath(PANEL_SOURCE, safeRoot, MAX_PATH, NULL, NULL))
        {
            SG->ShowMessageBox("The selected panel path cannot be represented by the "
                               "legacy batch renamer. No files were changed.",
                               LoadStr(IDS_PLUGINNAME), MSGBOX_INFO);
            break;
        }
        SG->GetConfigParameter(SALCFG_ALWAYSONTOP, &AlwaysOnTop, sizeof(AlwaysOnTop), NULL);
        if (SG->GetPanelSelection(PANEL_SOURCE, NULL, NULL))
        {
            CRenamerDialogThread* t = new CRenamerDialogThread();
            if (t)
            {
                if (!t->Create(ThreadQueue))
                    delete t;
            }
            else
                Error(IDS_LOWMEM);
        }
        break;
    }

    case MID_UNDO:
    {
        SG->ShowMessageBox("Undo", LoadStr(IDS_PLUGINNAME), MSGBOX_INFO);
        break;
    }
    }
    return ret;
};

BOOL CPluginInterfaceForMenuExt::HelpForMenuItem(HWND parent, int id)
{
    if (id == MID_RENAME)
        SG->OpenHtmlHelp(parent, HHCDisplayContext, IDH_BATCHRENAME, FALSE);
    return id == MID_RENAME;
}
