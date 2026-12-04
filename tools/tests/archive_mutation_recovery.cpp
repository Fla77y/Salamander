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
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = fs::temp_directory_path() / (L"OpenSal-MutationRecovery-" +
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

std::wstring Extended(const fs::path& path)
{
    std::wstring result;
    DWORD error = ERROR_SUCCESS;
    Require(Salamander::TryMakeExtendedLengthPath(path.c_str(), result, error), "invalid fixture path");
    return result;
}

std::string RecordBytes(const fs::path& record, const fs::path& target)
{
    const auto name = Extended(record);
    const auto stage = name.substr(0, name.size() - 7);
    const auto text = L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + Extended(target) + L"\r\nStaging: " + stage + L"\r\nOriginal recovery: " +
        stage + L".previous\r\nOriginal identity (volume:index-high:index-low): 1:0:1\r\n"
        L"Staging identity (volume:index-high:index-low): 1:0:2\r\n";
    return std::string(reinterpret_cast<const char*>(text.data()), text.size() * sizeof(wchar_t));
}

void Fill(ArchiveMutationStage& stage)
{
    HANDLE writer = INVALID_HANDLE_VALUE;
    Require(stage.DuplicateForWriter(writer) == ERROR_SUCCESS, "writer duplicate failed");
    constexpr char bytes[] = "replacement";
    DWORD written = 0;
    const BOOL success = WriteFile(writer, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr);
    CloseHandle(writer);
    Require(success && written == sizeof(bytes) - 1, "stage write failed");
    Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
}
}

int main()
{
    try
    {
        Fixture fixture;
        const auto target = fixture.Root / L"archive-\u4E2D.7z";
        const auto fresh = fixture.Root / L"new-\u6587.7z";
        const auto record = fixture.Root / L".opensal-7z-12345678-0000000000000001-0000000000000002.tmp.record";
        const auto resolved = fs::path(record.wstring() + L".resolved");
        const auto artifact = fs::path(record.wstring().substr(0, record.wstring().size() - 7));
        const auto guard = fixture.Root / L"guard.txt";
        Write(target, "original");
        Write(guard, "guard");
        const Inventory baseline = {{target.filename().wstring(), "original"}, {guard.filename().wstring(), "guard"}};
        const auto oldRecord = RecordBytes(record, target);
        Write(record, oldRecord);
        auto expected = baseline;
        expected.emplace(record.filename().wstring(), oldRecord);
        {
            ArchiveMutationOriginal original;
            ArchiveMutationStage stage;
            Require(original.Open(target.c_str()) == ERROR_BUSY, "unresolved original target accepted");
            Require(stage.CreateForTarget(target.c_str(), true) == ERROR_BUSY, "unresolved replacement target accepted");
            Require(stage.CreateForTarget(artifact.c_str()) == ERROR_BUSY, "reserved artifact target accepted");
            Require(stage.CreateForTarget(fresh.c_str()) == ERROR_SUCCESS, "unrelated target blocked");
            Require(stage.Close() == ERROR_SUCCESS, "stage cleanup failed");
        }
        Require(ReadInventory(fixture.Root) == expected, "initial conflict changed inventory");
        fs::rename(record, resolved);
        expected.erase(record.filename().wstring());
        expected.emplace(resolved.filename().wstring(), oldRecord);
        {
            ArchiveMutationOriginal original;
            ArchiveMutationStage stage;
            Require(original.Open(target.c_str()) == ERROR_SUCCESS, "resolved record blocked normal target");
            Require(stage.CreateForTarget(artifact.c_str()) == ERROR_BUSY, "archived record artifact accepted");
        }
        Require(ReadInventory(fixture.Root) == expected, "archived record changed inventory");
        fs::remove(resolved);

        // A recovery record appearing after encoding must also block replacement.
        fs::path stagePath;
        {
            ArchiveMutationOriginal original;
            ArchiveMutationStage stage;
            Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
            Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
            Fill(stage);
            stagePath = stage.Path();
            Write(record, oldRecord);
            Require(original.Replace(stage) == ERROR_BUSY, "late replacement record accepted");
            Require(!original.NeedsRecovery(), "foreign record claimed as owned");
            Require(stage.Close() == ERROR_SUCCESS, "preserved stage close failed");
        }
        expected = baseline;
        expected.emplace(record.filename().wstring(), oldRecord);
        expected.emplace(stagePath.filename().wstring(), "replacement");
        Require(ReadInventory(fixture.Root) == expected, "late replacement conflict changed inventory");
        fs::remove(stagePath);
        fs::remove(record);

        // A new archive can have a missing target with an outstanding record.
        const auto newRecord = RecordBytes(record, fresh);
        Write(record, newRecord);
        {
            ArchiveMutationStage stage;
            Require(stage.CreateForTarget(fresh.c_str()) == ERROR_BUSY, "missing recovery target accepted");
        }
        fs::remove(record);
        {
            ArchiveMutationStage stage;
            Require(stage.CreateForTarget(fresh.c_str()) == ERROR_SUCCESS, "new stage create failed");
            Fill(stage);
            stagePath = stage.Path();
            Write(record, newRecord);
            Require(stage.Publish(fresh.c_str(), false) == ERROR_BUSY, "late new archive record accepted");
            Require(stage.Close() == ERROR_SUCCESS, "preserved new stage close failed");
        }
        expected = baseline;
        expected.emplace(record.filename().wstring(), newRecord);
        expected.emplace(stagePath.filename().wstring(), "replacement");
        Require(ReadInventory(fixture.Root) == expected, "late new archive conflict changed inventory");
        std::puts("PASS: mutation recovery conflicts, reserved artifacts, resolved records, and late publication guards.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
