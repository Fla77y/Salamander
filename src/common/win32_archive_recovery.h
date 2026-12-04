// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "win32_archive_publication.h"
#include <string_view>

namespace Salamander
{
// Observations only. A v1 record is untrusted and is not a commit marker,
// durable transaction log, or authority to rename/delete any object.
enum class ArchiveRecoveryState
{
    None, OriginalAtTarget, OriginalMoved, ReplacementWithOriginal,
    ReplacementWithoutOriginal, Ambiguous
};

struct ArchiveRecoveryInspection
{
    ArchiveRecoveryState State = ArchiveRecoveryState::None;
    std::wstring RecordPath;
    std::wstring Target;
    bool ArchivedRecord = false;
};

inline const wchar_t* DescribeArchiveRecoveryState(ArchiveRecoveryState state) noexcept
{
    switch (state)
    {
    case ArchiveRecoveryState::OriginalAtTarget: return L"An object matching the original identity is at the target.";
    case ArchiveRecoveryState::OriginalMoved: return L"The target is absent; the original and staging identities match their recovery names.";
    case ArchiveRecoveryState::ReplacementWithOriginal: return L"The replacement identity is at the target; the original identity is still at the recovery name.";
    case ArchiveRecoveryState::ReplacementWithoutOriginal: return L"The replacement identity is at the target; no original recovery object was found.";
    default: return L"The state is ambiguous, or a recovery artifact was selected as a destination.";
    }
}

namespace ArchiveRecoveryDetail
{
struct ReadHandle
{
    HANDLE Value;
    ~ReadHandle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    ReadHandle(const ReadHandle&) = delete;
    ReadHandle& operator=(const ReadHandle&) = delete;
    explicit ReadHandle(HANDLE value) : Value(value) {}
};

struct FindHandle
{
    HANDLE Value;
    ~FindHandle() { if (Value != INVALID_HANDLE_VALUE) FindClose(Value); }
    FindHandle(const FindHandle&) = delete;
    FindHandle& operator=(const FindHandle&) = delete;
    explicit FindHandle(HANDLE value) : Value(value) {}
};

inline bool IsRecordName(std::wstring_view name) noexcept
{
    constexpr std::wstring_view prefix = L".opensal-7z-";
    constexpr std::wstring_view suffix = L".tmp.record";
    if (name.size() != prefix.size() + 8 + 1 + 16 + 1 + 16 + suffix.size() ||
        name.substr(0, prefix.size()) != prefix ||
        name.substr(name.size() - suffix.size()) != suffix)
        return false;
    std::size_t offset = prefix.size();
    for (const unsigned count : {8u, 16u, 16u})
    {
        for (unsigned i = 0; i != count; ++i)
        {
            const wchar_t c = name[offset++];
            if (!((c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'F')))
                return false;
        }
        if (count == 8u || offset != name.size() - suffix.size())
        {
            if (name[offset++] != L'-')
                return false;
        }
    }
    return true;
}

inline bool OrdinarySingleLink(const BY_HANDLE_FILE_INFORMATION& info) noexcept
{
    return !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) &&
        info.nNumberOfLinks == 1 && (info.nFileIndexHigh || info.nFileIndexLow);
}

inline bool ReadRecord(const std::wstring& path, std::wstring& text)
{
    ReadHandle file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (file.Value == INVALID_HANDLE_VALUE)
        return false;
    BY_HANDLE_FILE_INFORMATION info{};
    LARGE_INTEGER size{};
    // Three paths of at most 32766 UTF-16 units, plus fixed fields.
    constexpr DWORD maxBytes = 2u * (3u * 32767u + 512u);
    if (!GetFileInformationByHandle(file.Value, &info) || !OrdinarySingleLink(info) ||
        !GetFileSizeEx(file.Value, &size) || size.QuadPart <= 0 ||
        size.QuadPart > maxBytes || size.QuadPart % sizeof(WCHAR) != 0)
        return false;
    const DWORD bytes = static_cast<DWORD>(size.QuadPart);
    text.resize(bytes / sizeof(WCHAR));
    DWORD read = 0;
    return ReadFile(file.Value, text.data(), bytes, &read, nullptr) && read == bytes;
}

inline bool TakeLine(std::wstring_view& input, std::wstring_view prefix,
                     std::wstring_view& value) noexcept
{
    const auto end = input.find(L"\r\n");
    if (end == std::wstring_view::npos || input.substr(0, prefix.size()) != prefix ||
        end < prefix.size())
        return false;
    value = input.substr(prefix.size(), end - prefix.size());
    input.remove_prefix(end + 2);
    return value.find(L'\0') == std::wstring_view::npos &&
        value.find(L'\r') == std::wstring_view::npos && value.find(L'\n') == std::wstring_view::npos;
}

inline bool ValidIdentity(std::wstring_view value) noexcept
{
    unsigned long long parts[3]{};
    for (unsigned i = 0; i != 3; ++i)
    {
        const auto end = value.find(L':');
        if ((i != 2 && end == std::wstring_view::npos) ||
            (i == 2 && end != std::wstring_view::npos))
            return false;
        const auto part = value.substr(0, end);
        if (part.empty() || part.size() > 10 || (part.size() > 1 && part.front() == L'0'))
            return false;
        for (const wchar_t c : part)
        {
            if (c < L'0' || c > L'9')
                return false;
            parts[i] = parts[i] * 10u + static_cast<unsigned>(c - L'0');
        }
        if (parts[i] > MAXDWORD)
            return false;
        if (i != 2)
            value.remove_prefix(end + 1);
    }
    return parts[1] != 0 || parts[2] != 0;
}

struct RecordFields
{
    std::wstring_view Target, Staging, Recovery, OldIdentity, NewIdentity;
};

inline bool ParseRecord(std::wstring_view text, RecordFields& fields) noexcept
{
    std::wstring_view ignored;
    return TakeLine(text, L"\uFEFFOpen Salamander archive recovery record v1", ignored) && ignored.empty() &&
        TakeLine(text, L"Intent only; not a commit marker. Do not overwrite or delete by name alone.", ignored) && ignored.empty() &&
        TakeLine(text, L"Target: ", fields.Target) && !fields.Target.empty() &&
        TakeLine(text, L"Staging: ", fields.Staging) &&
        TakeLine(text, L"Original recovery: ", fields.Recovery) &&
        TakeLine(text, L"Original identity (volume:index-high:index-low): ", fields.OldIdentity) &&
        TakeLine(text, L"Staging identity (volume:index-high:index-low): ", fields.NewIdentity) &&
        text.empty() && ValidIdentity(fields.OldIdentity) && ValidIdentity(fields.NewIdentity) &&
        fields.OldIdentity != fields.NewIdentity;
}

inline bool SamePath(std::wstring_view a, std::wstring_view b) noexcept
{
    return !a.empty() && !b.empty() && a.size() < 32767 && b.size() < 32767 &&
        CompareStringOrdinal(a.data(), static_cast<int>(a.size()),
            b.data(), static_cast<int>(b.size()), TRUE) == CSTR_EQUAL;
}

enum class Object { Absent, Original, Replacement, Unknown };

inline Object Observe(const std::wstring& path, const RecordFields& fields)
{
    ReadHandle file(CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (file.Value == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND ? Object::Absent : Object::Unknown;
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(file.Value, &info) || !OrdinarySingleLink(info))
        return Object::Unknown;
    const auto identity = ArchiveRecoveryIdentity(info);
    if (identity == fields.OldIdentity)
        return Object::Original;
    if (identity == fields.NewIdentity)
        return Object::Replacement;
    return Object::Unknown;
}

inline ArchiveRecoveryState Classify(Object target, Object stage, Object backup) noexcept
{
    if (target == Object::Original && backup == Object::Absent &&
        (stage == Object::Replacement || stage == Object::Absent))
        return ArchiveRecoveryState::OriginalAtTarget;
    if (target == Object::Absent && stage == Object::Replacement && backup == Object::Original)
        return ArchiveRecoveryState::OriginalMoved;
    if (target == Object::Replacement && stage == Object::Absent)
    {
        if (backup == Object::Original)
            return ArchiveRecoveryState::ReplacementWithOriginal;
        if (backup == Object::Absent)
            return ArchiveRecoveryState::ReplacementWithoutOriginal;
    }
    return ArchiveRecoveryState::Ambiguous;
}
} // namespace ArchiveRecoveryDetail

// Caller supplies a trusted, pinned absolute parent with trailing separator
// and a lookup limited to its validated, selected destination paths.
// Record-supplied paths are NEVER used to open arbitrary objects. Only
// derived sibling artifact paths and a selected destination are probed.
// Unreadable/invalid records are not authority over unrelated destinations;
// their own reserved artifact names are nevertheless protected.
template <class TargetLookup>
DWORD FindArchiveRecoveryConflict(const std::wstring& parent, TargetLookup lookup,
                                  ArchiveRecoveryInspection& inspection)
{
    using namespace ArchiveRecoveryDetail;
    inspection = {};
    if (parent.empty() || parent.back() != L'\\')
        return ERROR_INVALID_PARAMETER;
    WIN32_FIND_DATAW data{};
    FindHandle find(FindFirstFileW((parent + L".opensal-7z-*.tmp.record*").c_str(), &data));
    if (find.Value == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : error;
    }
    do
    {
        std::wstring_view name(data.cFileName);
        constexpr std::wstring_view resolvedSuffix = L".resolved";
        const bool archived = name.size() > resolvedSuffix.size() &&
            name.substr(name.size() - resolvedSuffix.size()) == resolvedSuffix;
        if (archived)
            name.remove_suffix(resolvedSuffix.size());
        if (!IsRecordName(name))
            continue;
        const std::wstring record = parent + std::wstring(name);
        const std::wstring stage = record.substr(0, record.size() - 7);
        const std::wstring backup = stage + L".previous";
        const std::wstring resolved = record + L".resolved";
        // Reserve the exact generated sibling names even after explicit
        // record archival. Never trust an archived record to select a
        // normal target, and never read its contents for this check.
        const std::wstring* selected = lookup(record);
        if (!selected) selected = lookup(stage);
        if (!selected) selected = lookup(backup);
        if (!selected) selected = lookup(resolved);
        if (selected)
        {
            inspection = {ArchiveRecoveryState::Ambiguous, archived ? resolved : record, *selected, archived};
            return ERROR_SUCCESS;
        }
        if (archived)
            continue;

        std::wstring text;
        RecordFields fields;
        if (!ReadRecord(record, text) || !ParseRecord(text, fields) ||
            !SamePath(fields.Staging, stage) || !SamePath(fields.Recovery, backup))
            continue;
        // Exact same parent, one leaf, no ADS or traversal. Lookup then
        // supplies the trusted destination path instead of the record text.
        if (fields.Target.size() <= parent.size() ||
            !SamePath(fields.Target.substr(0, parent.size()), parent))
            continue;
        const auto leaf = fields.Target.substr(parent.size());
        if (leaf == L"." || leaf == L".." || leaf.find_first_of(L"\\/:") != std::wstring_view::npos)
            continue;
        selected = lookup(std::wstring(fields.Target));
        if (!selected || !SamePath(*selected, fields.Target))
            continue;
        inspection = {Classify(Observe(*selected, fields), Observe(stage, fields),
            Observe(backup, fields)), record, *selected};
        return ERROR_SUCCESS;
    } while (FindNextFileW(find.Value, &data));
    const DWORD error = GetLastError();
    return error == ERROR_NO_MORE_FILES ? ERROR_SUCCESS : error;
}
} // namespace Salamander
