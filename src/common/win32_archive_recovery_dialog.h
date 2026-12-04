// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "win32_archive_recovery_resolve.h"
#include <shellapi.h>
#include <new>

#pragma comment(lib, "Shell32.lib")

namespace Salamander
{
namespace ArchiveRecoveryDialogDetail
{
constexpr int DetailsId = 1001;
constexpr wchar_t Title[] = L"Open Salamander - Archive recovery";

inline HWND AddControl(HWND dialog, DWORD exStyle, const wchar_t* type,
    const wchar_t* text, DWORD style, int id, int x, int y, int width, int height) noexcept
{
    RECT rect{x, y, x + width, y + height};
    if (!MapDialogRect(dialog, &rect))
        return nullptr;
    const HWND control = CreateWindowExW(exStyle, type, text, WS_CHILD | WS_VISIBLE | style,
        rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
        dialog, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control)
        SendMessageW(control, WM_SETFONT,
            reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return control;
}

struct ConfirmationContent
{
    const wchar_t* Heading;
    const wchar_t* Action;
    const wchar_t* Details;
};

inline INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) noexcept
{
    switch (message)
    {
    case WM_INITDIALOG:
    {
        const auto* content = reinterpret_cast<const ConfirmationContent*>(lParam);
        const auto* details = content->Details;
        const HWND label = AddControl(dialog, 0, L"STATIC",
            content->Heading, 0, -1, 8, 8, 304, 12);
        const HWND edit = AddControl(dialog, WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            DetailsId, 8, 22, 304, 126);
        const HWND restore = AddControl(dialog, 0, L"BUTTON", content->Action,
            WS_TABSTOP | BS_PUSHBUTTON, IDYES, 148, 156, 80, 16);
        const HWND cancel = AddControl(dialog, 0, L"BUTTON", L"Cancel",
            WS_TABSTOP | BS_DEFPUSHBUTTON, IDCANCEL, 236, 156, 76, 16);
        if (!label || !edit || !restore || !cancel || !SetWindowTextW(dialog, Title))
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        // The text may contain several full extended-length paths. Keep it
        // scrollable, selectable and read-only; never abbreviate a path.
        SendMessageW(edit, EM_SETLIMITTEXT, 0x7FFFFFFE, 0);
        if (!SetWindowTextW(edit, details) ||
            static_cast<size_t>(GetWindowTextLengthW(edit)) != wcslen(details))
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        SendMessageW(edit, EM_SETSEL, 0, 0);
        SendMessageW(dialog, DM_SETDEFID, IDCANCEL, 0);
        SetFocus(cancel);
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDYES || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(dialog, LOWORD(wParam));
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

inline bool ConfirmAction(HWND owner, const ConfirmationContent& content)
{
    // Empty standard modal template, followed by menu/class/title WORDs.
    // The controls are created with wide APIs in WM_INITDIALOG.
    struct alignas(DWORD) Template
    {
        DLGTEMPLATE Dialog;
        WORD Menu, Class, Caption;
    } data{};
    static_assert(offsetof(Template, Menu) == sizeof(DLGTEMPLATE), "dialog template layout");
    data.Dialog.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER;
    data.Dialog.cx = 320;
    data.Dialog.cy = 180;
    return DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &data.Dialog, owner,
        DialogProc, reinterpret_cast<LPARAM>(&content)) == IDYES;
}

inline bool Confirm(HWND owner, const ArchiveRecoveryRestorePlan& plan)
{
    const std::wstring details =
        L"The recovery record is untrusted. Matching file identities do not prove file contents "
        L"or transaction completion.\r\n\r\n"
        L"Only move the retained original back to the currently missing target. "
        L"No existing file will be replaced. The staging file and record will remain. "
        L"Extraction will not be retried.\r\n\r\n"
        L"Target:\r\n" + plan.Target + L"\r\n\r\n"
        L"Original to move:\r\n" + plan.Original + L"\r\n\r\n"
        L"Retained staging:\r\n" + plan.Staging + L"\r\n\r\n"
        L"Retained record:\r\n" + plan.Record + L"\r\n\r\n"
        L"Volume-bound target:\r\n" + plan.VolumeTarget + L"\r\n\r\n"
        L"Restore this original only if these are the files you intended to recover.";
    return ConfirmAction(owner, {L"Review the complete paths before restoring the original.",
        L"Restore original", details.c_str()});
}

inline bool ConfirmArchive(HWND owner, const std::wstring& target,
    const std::wstring& stage, const std::wstring& record,
    const std::wstring& archived, const std::wstring& volume)
{
    const std::wstring details =
        L"The recovery record is untrusted. Matching file identities do not prove file contents "
        L"or transaction completion.\r\n\r\n"
        L"Only archive the recovery record after the original is back at its target. "
        L"No existing file will be replaced. The original and staging file will remain. "
        L"The archived record will no longer block ordinary extraction to the original target. "
        L"Extraction will not be retried.\r\n\r\n"
        L"Original at target:\r\n" + target + L"\r\n\r\n"
        L"Retained staging:\r\n" + stage + L"\r\n\r\n"
        L"Record to move:\r\n" + record + L"\r\n\r\n"
        L"Archived record:\r\n" + archived + L"\r\n\r\n"
        L"Volume-bound archived record:\r\n" + volume + L"\r\n\r\n"
        L"Archive this record only if these are the files you intended to retain.";
    return ConfirmAction(owner, {L"Review the complete paths before archiving the record.",
        L"Archive record", details.c_str()});
}

struct Arguments
{
    LPWSTR* Values;
    ~Arguments() { if (Values) LocalFree(Values); }
    Arguments(const Arguments&) = delete;
    Arguments& operator=(const Arguments&) = delete;
    explicit Arguments(LPWSTR* values) : Values(values) {}
};
} // namespace ArchiveRecoveryDialogDetail

// Deliberately separate invocation: normal F5 and startup are unchanged.
// Both exact extended paths are explicitly selected by the caller. A record
// path alone is never permission to choose the target or perform a rename.
inline bool TryRunArchiveRecoveryCommand(int& exitCode)
{
    using namespace ArchiveRecoveryDialogDetail;
    int count = 0;
    const Arguments args(CommandLineToArgvW(GetCommandLineW(), &count));
    if (!args.Values || count < 2)
        return false;
    const std::wstring_view command(args.Values[1]);
    const bool archive = command == L"--archive-resolved-recovery";
    if (!archive && command != L"--restore-archive-original")
        return false;

    DWORD result = ERROR_INVALID_PARAMETER;
    try
    {
        if (archive && count == 5)
            result = ArchiveResolvedRecoveryRecord(args.Values[2], args.Values[3], args.Values[4],
                [](const std::wstring& target, const std::wstring& stage, const std::wstring& record,
                    const std::wstring& archived, const std::wstring& volume) {
                    return ConfirmArchive(nullptr, target, stage, record, archived, volume);
                });
        else if (!archive && count == 4)
            result = RestoreMissingArchiveOriginal(args.Values[2], args.Values[3],
                [](const ArchiveRecoveryRestorePlan& plan) { return Confirm(nullptr, plan); });
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_GEN_FAILURE;
    }
    exitCode = static_cast<int>(result);
    if (result == ERROR_SUCCESS)
        MessageBoxW(nullptr, archive ?
            L"Recovery record archived. The original and staging file remain. No extraction has been retried." :
            L"Original restored. The recovery record and staging file remain. "
            L"No extraction has been retried.", Title, MB_OK | MB_ICONINFORMATION);
    else if (result != ERROR_CANCELLED)
    {
        // Keep failure reporting allocation-free, including low-memory errors.
        wchar_t message[160]{};
        swprintf_s(message, L"Recovery refused or failed (Win32 error %lu). No retry will be attempted.",
            result);
        MessageBoxW(nullptr, message, Title, MB_OK | MB_ICONWARNING);
    }
    return true;
}
} // namespace Salamander
