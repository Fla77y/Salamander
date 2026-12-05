// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_original.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
using Salamander::ArchiveMutationOriginal;
using Salamander::ArchiveMutationStage;
using Inventory = std::map<std::wstring, std::string>;

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct Fixture
{
    fs::path Root;
    Fixture()
    {
        const auto parent = fs::temp_directory_path();
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-MutationFileMetadata-" +
                std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(i));
            if (fs::create_directory(candidate))
            {
                Root = candidate;
                return;
            }
        }
        throw std::runtime_error("cannot create private fixture");
    }
    ~Fixture()
    {
        std::error_code error;
        fs::remove_all(Root, error);
    }
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
};

struct Handle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    Handle() = default;
    ~Handle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
};

void Write(const fs::path& path, const std::string& bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    Require(static_cast<bool>(out), "fixture write failed");
}

Inventory ReadInventory(const fs::path& root)
{
    Inventory result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        Require(entry.is_regular_file(), "unexpected fixture object");
        std::ifstream in(entry.path(), std::ios::binary);
        Require(static_cast<bool>(in), "cannot open fixture bytes");
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Require(!in.bad(), "fixture read failed");
        result.emplace(entry.path().filename().wstring(), bytes);
    }
    return result;
}

BY_HANDLE_FILE_INFORMATION Identity(HANDLE handle)
{
    BY_HANDLE_FILE_INFORMATION info{};
    Require(GetFileInformationByHandle(handle, &info) != FALSE, "identity query failed");
    return info;
}

BY_HANDLE_FILE_INFORMATION Identity(const fs::path& path)
{
    Handle handle;
    handle.Value = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(handle.Value != INVALID_HANDLE_VALUE, "cannot open identity");
    return Identity(handle.Value);
}

bool SameIdentity(const BY_HANDLE_FILE_INFORMATION& a, const BY_HANDLE_FILE_INFORMATION& b)
{
    return a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
        a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
}

constexpr DWORD Preserved = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;

FILETIME Time(unsigned short year)
{
    SYSTEMTIME time{};
    time.wYear = year;
    time.wMonth = 1;
    time.wDay = 2;
    time.wHour = 12;
    FILETIME result{};
    Require(SystemTimeToFileTime(&time, &result) != FALSE, "invalid fixture timestamp");
    return result;
}

void SetTimes(const fs::path& path, const FILETIME& creation, const FILETIME& write)
{
    Handle handle;
    handle.Value = CreateFileW(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(handle.Value != INVALID_HANDLE_VALUE, "cannot set fixture timestamps");
    Require(SetFileTime(handle.Value, &creation, nullptr, &write) != FALSE, "fixture timestamp set failed");
}

void Run(bool flags, bool collision)
{
    Fixture fixture;
    const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
    const auto guard = fixture.Root / L"guard.txt";
    Write(target, "original");
    Write(guard, "guard");
    const auto creation = Time(2000);
    const auto oldWrite = Time(2010);
    const auto newWrite = Time(2021);
    SetTimes(target, creation, oldWrite);
    Require(SetFileAttributesW(target.c_str(), flags ? Preserved : FILE_ATTRIBUTE_NORMAL) != FALSE,
        "cannot set fixture attributes");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    Require(CompareFileTime(&originalId.ftCreationTime, &creation) == 0 &&
        CompareFileTime(&originalId.ftLastWriteTime, &oldWrite) == 0 &&
        (originalId.dwFileAttributes & (Preserved | FILE_ATTRIBUTE_ARCHIVE)) == (flags ? Preserved : 0),
        "fixture metadata does not match");
    BY_HANDLE_FILE_INFORMATION stagedId{};
    fs::path stagePath, conflictPath;
    {
        ArchiveMutationOriginal original;
        ArchiveMutationStage stage;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
        Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
        stagePath = stage.Path();
        {
            Handle writer;
            Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
            constexpr char bytes[] = "replacement";
            DWORD written = 0;
            Require(WriteFile(writer.Value, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
                written == sizeof(bytes) - 1, "stage write failed");
            Require(SetFileTime(writer.Value, nullptr, nullptr, &newWrite) != FALSE, "stage timestamp set failed");
            stagedId = Identity(writer.Value);
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? error != ERROR_SUCCESS : error == ERROR_SUCCESS, "unexpected publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }

    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    const auto published = Identity(target);
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(CompareFileTime(&published.ftCreationTime, &creation) == 0, "creation time changed");
    if (collision)
    {
        Require(SameIdentity(published, originalId), "original identity changed on collision");
        Require(CompareFileTime(&published.ftLastWriteTime, &oldWrite) == 0 &&
            published.dwFileAttributes == originalId.dwFileAttributes, "original metadata changed on collision");
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed on collision");
    }
    else
    {
        Require(SameIdentity(published, stagedId), "replacement identity changed");
        Require(CompareFileTime(&published.ftLastWriteTime, &newWrite) == 0,
            "replacement write timestamp was not retained");
        Require((published.dwFileAttributes & (Preserved | FILE_ATTRIBUTE_ARCHIVE)) ==
            ((flags ? Preserved : 0) | FILE_ATTRIBUTE_ARCHIVE), "replacement attributes differ");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
}
}

int main()
{
    try
    {
        Run(true, false);
        Run(false, false);
        Run(true, true);
        std::puts("PASS: archive file creation time, attributes, replacement write time and collision preservation.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
