// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <propidl.h>
#include <oleauto.h>
#include <cstdint>
#include <string>
#include <utility>

namespace Salamander
{
enum class ArchiveMutationProperty { Path, ModificationTime, Attributes, Directory, Size };

struct ArchiveMutationMetadata
{
    std::wstring Path;
    FILETIME LastWrite{};
    DWORD Attributes = 0;
    bool IsDirectory = false;
    std::uint64_t Size = 0;
};

// Read the complete mutation metadata before accepting an item. Variant is
// the caller's owning PROPVARIANT wrapper; a fresh instance is used for each
// property so an engine failure cannot be mistaken for an earlier value.
// Missing optional metadata stays zero/empty, but a missing file size is not
// a valid zero-length file. No partial result is exposed on failure.
template<class Variant, class Read>
bool ReadArchiveMutationMetadata(Read read, ArchiveMutationMetadata& result)
{
    ArchiveMutationMetadata candidate;
    {
        Variant prop{};
        if (read(ArchiveMutationProperty::Path, prop) != S_OK ||
            (prop.vt != VT_BSTR && prop.vt != VT_EMPTY))
            return false;
        if (prop.vt == VT_BSTR && prop.bstrVal)
        {
            const auto length = SysStringLen(prop.bstrVal);
            candidate.Path.assign(prop.bstrVal, length);
            if (candidate.Path.find(L'\0') != std::wstring::npos)
                return false;
        }
    }
    {
        Variant prop{};
        if (read(ArchiveMutationProperty::ModificationTime, prop) != S_OK ||
            (prop.vt != VT_FILETIME && prop.vt != VT_EMPTY))
            return false;
        if (prop.vt == VT_FILETIME)
            candidate.LastWrite = prop.filetime;
    }
    {
        Variant prop{};
        if (read(ArchiveMutationProperty::Attributes, prop) != S_OK ||
            (prop.vt != VT_UI4 && prop.vt != VT_EMPTY))
            return false;
        if (prop.vt == VT_UI4)
            candidate.Attributes = prop.ulVal;
    }
    {
        Variant prop{};
        if (read(ArchiveMutationProperty::Directory, prop) != S_OK ||
            prop.vt != VT_BOOL ||
            (prop.boolVal != VARIANT_TRUE && prop.boolVal != VARIANT_FALSE))
            return false;
        candidate.IsDirectory = prop.boolVal == VARIANT_TRUE;
    }
    {
        Variant prop{};
        if (read(ArchiveMutationProperty::Size, prop) != S_OK)
            return false;
        switch (prop.vt)
        {
        case VT_UI1: candidate.Size = prop.bVal; break;
        case VT_UI2: candidate.Size = prop.uiVal; break;
        case VT_UI4: candidate.Size = prop.ulVal; break;
        case VT_UI8: candidate.Size = prop.uhVal.QuadPart; break;
        case VT_EMPTY:
            if (!candidate.IsDirectory)
                return false;
            break;
        default: return false;
        }
    }
    result = std::move(candidate);
    return true;
}
// The legacy listing has two documented differences from mutation:
// directory size is not queried, and view-only listing preserves the implicit
// file/zero-size defaults for genuinely absent properties (e.g. gzip/bzip2/xz).
// An HRESULT failure or
// wrong property type is never an absent optional value. Complete listings
// (used for extraction/deletion authorization) require the file size.
template<class Variant, class Read>
bool ReadArchiveListingMetadata(Read read, bool requireComplete,
                                ArchiveMutationMetadata& result)
{
    bool isDirectory = false;
    return ReadArchiveMutationMetadata<Variant>(
        [&](ArchiveMutationProperty property, Variant& value) -> HRESULT
        {
            if (property == ArchiveMutationProperty::Size && isDirectory)
                return S_OK; // fresh VT_EMPTY; no directory-size engine call

            const HRESULT hr = read(property, value);
            if (hr != S_OK)
                return hr;
            if (property == ArchiveMutationProperty::Directory)
            {
                if (!requireComplete && value.vt == VT_EMPTY)
                {
                    value.vt = VT_BOOL;
                    value.boolVal = VARIANT_FALSE;
                }
                isDirectory = value.vt == VT_BOOL && value.boolVal == VARIANT_TRUE;
            }
            if (property == ArchiveMutationProperty::Size &&
                !requireComplete && value.vt == VT_EMPTY)
            {
                value.vt = VT_UI8;
                value.uhVal.QuadPart = 0;
            }
            return S_OK;
        }, result);
}
} // namespace Salamander
