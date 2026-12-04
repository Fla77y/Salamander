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
            const auto candidate = parent / (L"OpenSal-OwnedOriginal-" +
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

BY_HANDLE_FILE_INFORMATION FillStage(ArchiveMutationStage& stage, const fs::path& target)
{
    Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
    BY_HANDLE_FILE_INFORMATION info{};
    {
        Handle writer;
        Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
        constexpr char bytes[] = "replacement";
        DWORD written = 0;
        Require(WriteFile(writer.Value, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
            written == sizeof(bytes) - 1, "stage write failed");
        info = Identity(writer.Value);
    }
    Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
    return info;
}

void Run(unsigned scenario)
{
    Fixture fixture;
    const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
    const auto guard = fixture.Root / L"guard.txt";
    const auto moved = fixture.Root / L"moved.7z";
    Write(target, "original");
    Write(guard, "guard");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    Inventory expected = {{target.filename().wstring(), "original"}, {guard.filename().wstring(), "guard"}};
    if (scenario == 0)
    {
        Handle reader;
        reader.Value = CreateFileW(target.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        Require(reader.Value != INVALID_HANDLE_VALUE, "external reader open failed");
        ArchiveMutationOriginal original;
        Require(original.Open(target.c_str()) != ERROR_SUCCESS, "unshareable original accepted");
        return;
    }
    fs::path stagePath;
    fs::path collision;
    BY_HANDLE_FILE_INFORMATION stagedId{};
    BY_HANDLE_FILE_INFORMATION collisionId{};
    {
        ArchiveMutationOriginal original;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
        {
            Handle reader;
            Require(original.DuplicateForReader(reader.Value) == ERROR_SUCCESS, "reader duplicate failed");
            Require(SameIdentity(originalId, Identity(reader.Value)), "decoder handle identity differs");
            char bytes[8]{};
            DWORD read = 0;
            Require(ReadFile(reader.Value, bytes, static_cast<DWORD>(sizeof(bytes)), &read, nullptr) &&
                read == sizeof(bytes) && std::string(bytes, sizeof(bytes)) == "original",
                "decoder input differs");
        }
        Require(MoveFileW(target.c_str(), moved.c_str()) == FALSE, "original rename was not excluded");
        Require(DeleteFileW(target.c_str()) == FALSE, "original delete was not excluded");
        {
            Handle writer;
            writer.Value = CreateFileW(target.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE,
                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            Require(writer.Value == INVALID_HANDLE_VALUE, "original write was not excluded");
        }

        ArchiveMutationStage stage;
        Require(original.Replace(stage) != ERROR_SUCCESS, "uncompleted stage accepted");
        stagedId = FillStage(stage, target);
        stagePath = stage.Path();
        if (scenario == 1 || scenario == 2)
        {
            collision = stage.Path() + (scenario == 1 ? L".previous" : L".record");
            Write(collision, "foreign");
            collisionId = Identity(collision);
            expected.emplace(collision.filename().wstring(), "foreign");
            expected.emplace(stagePath.filename().wstring(), "replacement");
            Require(original.Replace(stage) != ERROR_SUCCESS, "foreign recovery collision accepted");
            Require(!original.NeedsRecovery(), "collision incorrectly claimed recovery ownership");
        }
        else
        {
            Require(original.Replace(stage) == ERROR_SUCCESS, "original replacement failed");
            Require(!original.NeedsRecovery(), "successful replacement left recovery obligation");
            expected[target.filename().wstring()] = "replacement";
        }
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    if (scenario == 1 || scenario == 2)
    {
        Require(SameIdentity(originalId, Identity(target)), "original identity changed on collision");
        Require(SameIdentity(stagedId, Identity(stagePath)), "completed stage identity changed on collision");
        Require(SameIdentity(collisionId, Identity(collision)), "foreign recovery identity changed");
    }
    else
    {
        Require(SameIdentity(stagedId, Identity(target)), "replacement identity differs from encoded stage");
        Require(!fs::exists(stagePath), "stage name remained after publication");
    }
}
}

int main()
{
    try
    {
        for (unsigned scenario = 0; scenario != 4; ++scenario)
            Run(scenario);
        std::puts("PASS: pinned archive original, decoder identity, recovery collisions and no-replace publication.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
