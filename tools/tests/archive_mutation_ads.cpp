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

// Independent Win32 stream operations, not the product's copy path.
void WriteStream(const fs::path& path, const std::string& bytes)
{
    Handle h;
    // CREATE_NEW can report the existing base file for an absent ADS.
    // OPEN_ALWAYS avoids that ambiguity and never truncates an existing stream.
    SetLastError(ERROR_SUCCESS);
    h.Value = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    const DWORD openError = GetLastError();
    if (h.Value == INVALID_HANDLE_VALUE || openError != ERROR_SUCCESS)
        throw std::runtime_error("cannot create a new named stream (Win32 " +
            std::to_string(openError) + ")");
    DWORD written = 0;
    Require(WriteFile(h.Value, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) &&
        written == bytes.size(), "named stream write failed");
}

Inventory ReadStreams(const fs::path& path)
{
    Inventory result;
    WIN32_FIND_STREAM_DATA data{};
    HANDLE search = FindFirstStreamW(path.c_str(), FindStreamInfoStandard, &data, 0);
    Require(search != INVALID_HANDLE_VALUE, "stream enumeration failed");
    try
    {
        do
        {
            const std::wstring name = data.cStreamName;
            Handle h;
            const auto full = path.wstring() + name;
            h.Value = CreateFileW(full.c_str(), GENERIC_READ, FILE_SHARE_READ,
                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            Require(h.Value != INVALID_HANDLE_VALUE, "cannot open enumerated stream");
            std::string bytes;
            char buffer[4096];
            DWORD count = 0;
            do
            {
                Require(ReadFile(h.Value, buffer, sizeof(buffer), &count, nullptr) != FALSE,
                    "stream read failed");
                bytes.append(buffer, count);
            } while (count != 0);
            Require(result.emplace(name, bytes).second, "duplicate stream name");
        } while (FindNextStreamW(search, &data));
        Require(GetLastError() == ERROR_HANDLE_EOF, "stream enumeration incomplete");
    }
    catch (...)
    {
        FindClose(search);
        throw;
    }
    FindClose(search);
    return result;
}

void Run(bool collision)
{
    Fixture fixture;
    WCHAR volume[MAX_PATH]{};
    DWORD flags = 0;
    Require(GetVolumePathNameW(fixture.Root.c_str(), volume, _countof(volume)) &&
        GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0),
        "cannot determine fixture filesystem");
    Require((flags & FILE_NAMED_STREAMS) != 0, "BLOCKED: fixture filesystem has no named streams");
    const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
    const auto guard = fixture.Root / L"guard.txt";
    const std::wstring unicodeName = L":\u4E2D\u6587-\U0001F680:$DATA";
    const std::string binary("a\0b\xff", 4);
    const Inventory originalStreams{{L"::$DATA", "original"},
        {L":Zone.Identifier:$DATA", "[ZoneTransfer]\r\nZoneId=3\r\n"},
        {unicodeName, binary}, {L":empty:$DATA", ""}};
    Write(target, "original");
    Write(guard, "guard");
    for (const auto& entry : originalStreams)
        if (entry.first != L"::$DATA")
            WriteStream(fs::path(target.wstring() + entry.first), entry.second);
    Require(ReadStreams(target) == originalStreams, "fixture streams do not match");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    fs::path stagePath, conflictPath;
    BY_HANDLE_FILE_INFORMATION stagedId{};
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
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Inventory expectedStreams = originalStreams;
    if (!collision)
        expectedStreams.at(L"::$DATA") = "replacement";
    Require(ReadStreams(target) == expectedStreams, "archive named streams were not preserved");
}
}

int main()
{
    try
    {
        Run(true);
        Run(false);
        std::puts("PASS: archive named streams, Unicode names, binary bytes, empty streams and collision preservation.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
