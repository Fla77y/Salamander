// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_metadata.h"
#include <array>
#include <cstdio>
#include <stdexcept>

namespace
{
using Property = Salamander::ArchiveMutationProperty;
using Metadata = Salamander::ArchiveMutationMetadata;

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct Fixture
{
    const std::wstring Name = L"\u4e2d\u6587-\U0001F680.txt";
    BSTR Path = SysAllocStringLen(Name.data(), static_cast<UINT>(Name.size()));
    std::array<PROPVARIANT, 5> Values{};
    std::array<HRESULT, 5> Status{S_OK, S_OK, S_OK, S_OK, S_OK};

    Fixture()
    {
        Require(Path != nullptr, "BSTR allocation failed");
        Values[0].vt = VT_BSTR;
        Values[0].bstrVal = Path;
        Values[1].vt = VT_FILETIME;
        Values[1].filetime = {123, 456};
        Values[2].vt = VT_UI4;
        Values[2].ulVal = FILE_ATTRIBUTE_ARCHIVE;
        Values[3].vt = VT_BOOL;
        Values[3].boolVal = VARIANT_FALSE;
        Values[4].vt = VT_UI8;
        Values[4].uhVal.QuadPart = 0x100000001ull;
    }

    ~Fixture() { SysFreeString(Path); }

    bool Read(Metadata& result) const
    {
        return Salamander::ReadArchiveMutationMetadata<PROPVARIANT>(
            [&](Property property, PROPVARIANT& value)
            {
                const auto index = static_cast<std::size_t>(property);
                // Borrow the fixture-owned BSTR. No ownership is transferred.
                value = Values[index];
                return Status[index];
            }, result);
    }

    bool ReadListing(bool complete, Metadata& result) const
    {
        return Salamander::ReadArchiveListingMetadata<PROPVARIANT>(
            [&](Property property, PROPVARIANT& value)
            {
                const auto index = static_cast<std::size_t>(property);
                value = Values[index];
                return Status[index];
            }, complete, result);
    }
};

void RequireRejected(const Fixture& fixture)
{
    Metadata result;
    result.Path = L"sentinel";
    result.Size = 97;
    result.Attributes = FILE_ATTRIBUTE_HIDDEN;
    result.LastWrite = {13, 17};
    result.IsDirectory = true;
    Require(!fixture.Read(result), "invalid engine result accepted");
    Require(result.Path == L"sentinel" && result.Size == 97 &&
        result.Attributes == FILE_ATTRIBUTE_HIDDEN && result.IsDirectory &&
        result.LastWrite.dwLowDateTime == 13 && result.LastWrite.dwHighDateTime == 17,
        "failure published partial metadata");
}
}

int main()
{
    try
    {
        Fixture valid;
        Metadata result;
        Require(valid.Read(result), "valid file rejected");
        Require(result.Path == valid.Name && result.Size == 0x100000001ull &&
            result.LastWrite.dwLowDateTime == 123 && result.LastWrite.dwHighDateTime == 456 &&
            result.Attributes == FILE_ATTRIBUTE_ARCHIVE && !result.IsDirectory,
            "exact UTF-16 or 64-bit metadata changed");

        for (std::size_t index = 0; index != valid.Status.size(); ++index)
        {
            Fixture invalid;
            invalid.Status[index] = E_FAIL;
            RequireRejected(invalid);
            invalid.Status[index] = S_FALSE;
            RequireRejected(invalid);

            Fixture wrongType;
            wrongType.Values[index].vt = VT_I4;
            RequireRejected(wrongType);
        }

        Fixture invalidPath;
        SysFreeString(invalidPath.Path);
        const wchar_t embedded[] = {L'a', L'\0', L'b'};
        invalidPath.Path = SysAllocStringLen(embedded, 3);
        Require(invalidPath.Path != nullptr, "embedded BSTR allocation failed");
        invalidPath.Values[0].bstrVal = invalidPath.Path;
        RequireRejected(invalidPath);

        Fixture missingFileSize;
        missingFileSize.Values[4].vt = VT_EMPTY;
        RequireRejected(missingFileSize);

        Fixture invalidBool;
        invalidBool.Values[3].boolVal = 1;
        RequireRejected(invalidBool);

        Fixture directory;
        directory.Values[0].vt = VT_EMPTY;
        directory.Values[1].vt = VT_EMPTY;
        directory.Values[2].vt = VT_EMPTY;
        directory.Values[3].boolVal = VARIANT_TRUE;
        directory.Values[4].vt = VT_EMPTY;
        Require(directory.Read(result), "optional directory properties rejected");
        Require(result.Path.empty() && result.Attributes == 0 && result.Size == 0 &&
            result.LastWrite.dwLowDateTime == 0 && result.LastWrite.dwHighDateTime == 0 &&
            result.IsDirectory, "missing optional metadata was not reset");

        Fixture smallSizeFixture;
        smallSizeFixture.Values[4].vt = VT_UI1;
        smallSizeFixture.Values[4].bVal = 0;
        Require(smallSizeFixture.Read(result) && result.Size == 0, "valid empty file rejected");
        smallSizeFixture.Values[4].vt = VT_UI2;
        smallSizeFixture.Values[4].uiVal = 257;
        Require(smallSizeFixture.Read(result) && result.Size == 257, "UI2 size rejected");
        smallSizeFixture.Values[4].vt = VT_UI4;
        smallSizeFixture.Values[4].ulVal = 65537;
        Require(smallSizeFixture.Read(result) && result.Size == 65537, "UI4 size rejected");
        std::puts("PASS: archive mutation property types, HRESULTs, UTF-16 identity and atomic metadata output.");

        // New legacy listing contract: genuinely absent optional properties
        // retain their established display; errors never publish a partial row.
        Require(valid.ReadListing(true, result) && result.Path == valid.Name &&
                result.Size == 0x100000001ull && !result.IsDirectory,
                "complete legacy listing changed valid metadata");
        Require(missingFileSize.ReadListing(false, result) && result.Size == 0,
                "view-only absent size fallback changed");
        Require(!missingFileSize.ReadListing(true, result),
                "complete legacy listing accepted absent file size");
        Fixture implicitStreamFile;
        implicitStreamFile.Values[0].vt = VT_EMPTY;
        implicitStreamFile.Values[3].vt = VT_EMPTY;
        implicitStreamFile.Values[4].vt = VT_EMPTY;
        Require(implicitStreamFile.ReadListing(false, result) && !result.IsDirectory &&
                result.Path.empty() && result.Size == 0,
                "view-only single-stream archive lost implicit file defaults");
        Require(!implicitStreamFile.ReadListing(true, result),
                "complete listing accepted missing directory and file size properties");
        directory.Status[4] = E_NOTIMPL;
        Require(directory.ReadListing(true, result) && result.IsDirectory && result.Size == 0,
                "directory listing unexpectedly requires a size query");
        for (std::size_t index = 0; index != valid.Status.size(); ++index)
        {
            for (const HRESULT status : {E_FAIL, S_FALSE})
            {
                Fixture invalid;
                invalid.Status[index] = status;
                Metadata sentinel;
                sentinel.Path = L"untouched";
                sentinel.Size = 97;
                Require(!invalid.ReadListing(false, sentinel) &&
                        sentinel.Path == L"untouched" && sentinel.Size == 97,
                        "legacy listing published metadata after engine failure");
            }
            Fixture wrongType;
            wrongType.Values[index].vt = VT_I4;
            Require(!wrongType.ReadListing(false, result),
                    "legacy listing accepted invalid property type");
        }
        Require(!invalidPath.ReadListing(false, result),
                "legacy listing accepted an embedded NUL identity");
        Require(!invalidBool.ReadListing(false, result),
                "legacy listing accepted a noncanonical BOOL");
        std::puts("PASS: legacy listing metadata, absent-size policy and atomic failure.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
