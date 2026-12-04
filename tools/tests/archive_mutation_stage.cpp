// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_publication.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
using Salamander::ArchiveMutationStage;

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
            const auto candidate = parent / (L"OpenSal-OwnedStage-" +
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

void Write(const fs::path& path, const std::string& bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    Require(static_cast<bool>(out), "fixture write failed");
}

std::string Bytes(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    Require(static_cast<bool>(in), "cannot open fixture bytes");
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Require(!in.bad(), "fixture read failed");
    return bytes;
}

struct Writer
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    explicit Writer(const ArchiveMutationStage& stage)
    {
        Require(stage.DuplicateForWriter(Value) == ERROR_SUCCESS, "cannot duplicate stage");
    }
    ~Writer() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;
    void WriteBytes(const std::string& bytes)
    {
        DWORD written = 0;
        Require(WriteFile(Value, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) &&
            written == bytes.size(), "stage write failed");
    }
};

BY_HANDLE_FILE_INFORMATION Identity(HANDLE handle)
{
    BY_HANDLE_FILE_INFORMATION info{};
    Require(GetFileInformationByHandle(handle, &info) != FALSE, "identity query failed");
    return info;
}

bool SameIdentity(const BY_HANDLE_FILE_INFORMATION& a, const BY_HANDLE_FILE_INFORMATION& b)
{
    return a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
        a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
}

BY_HANDLE_FILE_INFORMATION Identity(const fs::path& path)
{
    HANDLE handle = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(handle != INVALID_HANDLE_VALUE, "cannot open identity");
    BY_HANDLE_FILE_INFORMATION info{};
    const BOOL success = GetFileInformationByHandle(handle, &info);
    CloseHandle(handle);
    Require(success != FALSE, "identity query failed");
    return info;
}
}

int main()
{
    try
    {
        Fixture fixture;
        const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
        const auto candidate = fixture.Root / L"stage.tmp";
        const auto foreign = fixture.Root / L"foreign.tmp";
        const auto moved = fixture.Root / L"moved.tmp";
        Write(target, "original");
        Write(foreign, "foreign");
        const auto originalId = Identity(target);
        const auto foreignId = Identity(foreign);

        // A failed CREATE_NEW never takes ownership of somebody else's file.
        {
            ArchiveMutationStage stage;
            Require(stage.CreateAt(foreign.c_str()) != ERROR_SUCCESS, "foreign stage accepted");
            Require(stage.Close() == ERROR_SUCCESS, "closing failed create failed");
        }
        Require(Bytes(foreign) == "foreign" && SameIdentity(foreignId, Identity(foreign)),
            "foreign file or identity changed");

        // A partial output can only delete its own retained object.
        {
            ArchiveMutationStage stage;
            Require(stage.CreateAt(candidate.c_str()) == ERROR_SUCCESS, "stage create failed");
            {
                Writer writer(stage);
                writer.WriteBytes("incomplete");
                Require(MoveFileW(candidate.c_str(), moved.c_str()) == FALSE, "stage rename was not excluded");
                Require(DeleteFileW(candidate.c_str()) == FALSE, "stage deletion was not excluded");
            }
            Require(stage.Publish(target.c_str(), true) != ERROR_SUCCESS, "uncompleted stage published");
            Require(stage.Close() == ERROR_SUCCESS, "partial stage cleanup failed");
        }
        Require(!fs::exists(candidate) && !fs::exists(moved) &&
            Bytes(target) == "original" && SameIdentity(originalId, Identity(target)),
            "partial-stage cleanup changed other objects");

        // Publication failure leaves the completed stage, with the exact ID
        // written by the duplicate handle, and preserves the original.
        BY_HANDLE_FILE_INFORMATION stagedId{};
        {
            ArchiveMutationStage stage;
            Require(stage.CreateAt(candidate.c_str()) == ERROR_SUCCESS, "stage create failed");
            {
                Writer writer(stage);
                writer.WriteBytes("completed");
                stagedId = Identity(writer.Value);
            }
            Require(stage.Complete() == ERROR_SUCCESS, "stage flush failed");
            Require(stage.Publish(target.c_str(), false) != ERROR_SUCCESS, "collision unexpectedly replaced");
            Require(stage.Close() == ERROR_SUCCESS, "preserved stage close failed");
        }
        Require(Bytes(candidate) == "completed" && SameIdentity(stagedId, Identity(candidate)) &&
            Bytes(target) == "original" && SameIdentity(originalId, Identity(target)),
            "collision changed completed stage or original");
        Require(DeleteFileW(candidate.c_str()) != FALSE, "test could not retire its preserved stage");

        // Successful publication moves exactly the object written by the
        // existing encoder handle, not a second file opened by pathname.
        fs::path stagePath;
        {
            ArchiveMutationStage stage;
            Require(stage.CreateForTarget(target.c_str()) == ERROR_SUCCESS, "generated stage create failed");
            stagePath = stage.Path();
            {
                Writer writer(stage);
                writer.WriteBytes("replacement");
                stagedId = Identity(writer.Value);
            }
            Require(stage.Complete() == ERROR_SUCCESS, "stage flush failed");
            Require(stage.Publish(target.c_str(), true) == ERROR_SUCCESS, "owned replacement failed");
            Require(stage.Close() == ERROR_SUCCESS, "published stage close failed");
        }
        Require(!fs::exists(stagePath) && Bytes(target) == "replacement" &&
            SameIdentity(stagedId, Identity(target)), "published object differs from written object");
        Require(Bytes(foreign) == "foreign" && SameIdentity(foreignId, Identity(foreign)),
            "unrelated object changed");
        Require(std::distance(fs::directory_iterator(fixture.Root), fs::directory_iterator{}) == 2,
            "unexpected final inventory");
        std::puts("PASS: owned archive staging, exclusive creation, duplicate writer identity, cleanup and publication.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
