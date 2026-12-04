// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_recovery.h"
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
using State = Salamander::ArchiveRecoveryState;
constexpr auto Leaf = L".opensal-7z-12345678-0000000000000001-0000000000000002.tmp";
constexpr auto Target = L"\u4E2D\u6587-\U0001F680.txt";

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
            const auto candidate = parent / (L"OpenSal-RecoveryInspection-" +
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
};

struct Handle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    explicit Handle(const fs::path& path)
    {
        Value = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        Require(Value != INVALID_HANDLE_VALUE, "cannot inspect seed");
    }
    ~Handle() { CloseHandle(Value); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
};

std::string Bytes(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    Require(static_cast<bool>(input), "cannot read fixture");
    std::string result((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    Require(!input.bad(), "fixture read failed");
    return result;
}

void Write(const fs::path& path, const std::string& data)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    output.close();
    Require(static_cast<bool>(output), "fixture write failed");
}

std::map<std::wstring, std::string> Inventory(const fs::path& root)
{
    std::map<std::wstring, std::string> result;
    for (const auto& entry : fs::directory_iterator(root))
        result.emplace(entry.path().filename().wstring(),
            entry.is_directory() ? "<directory>" : Bytes(entry.path()));
    return result;
}

void Move(const fs::path& from, const fs::path& to)
{
    Require(MoveFileW(from.c_str(), to.c_str()) != FALSE, "fixture rename failed");
}

void Run(unsigned scenario)
{
    Fixture fixture;
    const auto target = fixture.Root / Target;
    const auto stage = fixture.Root / Leaf;
    const auto backup = fs::path(stage.wstring() + L".previous");
    const auto record = fs::path(stage.wstring() + L".record");
    Write(target, "old bytes");
    Write(stage, "new bytes");
    Write(fixture.Root / L"guard.txt", "guard bytes");
    {
        Handle old(target), incoming(stage);
        HANDLE recordHandle = INVALID_HANDLE_VALUE;
        const DWORD error = Salamander::CreateArchiveRecoveryRecord(record.wstring(),
            target.wstring(), stage.wstring(), backup.wstring(), old.Value, incoming.Value, recordHandle);
        const DWORD closeError = Salamander::CloseArchiveRecoveryRecord(recordHandle, true);
        Require(error == ERROR_SUCCESS && closeError == ERROR_SUCCESS, "cannot seed record");
    }

    State expected = State::OriginalAtTarget;
    std::wstring selected = target.wstring();
    switch (scenario)
    {
    case 0: break;
    case 1:
        Move(target, backup);
        expected = State::OriginalMoved;
        break;
    case 2:
        Move(target, backup);
        Move(stage, target);
        expected = State::ReplacementWithOriginal;
        break;
    case 3:
        Move(target, backup);
        Move(stage, target);
        Require(DeleteFileW(backup.c_str()) != FALSE, "fixture retirement failed");
        expected = State::ReplacementWithoutOriginal;
        break;
    case 4:
        Move(target, backup);
        Write(target, "foreign target");
        expected = State::Ambiguous;
        break;
    case 5:
        Move(target, backup);
        Move(stage, target);
        Write(stage, "foreign stage");
        expected = State::Ambiguous;
        break;
    case 6:
        Require(CreateDirectoryW(backup.c_str(), nullptr) != FALSE, "fixture directory failed");
        expected = State::Ambiguous;
        break;
    case 7:
        Write(record, "truncated record");
        expected = State::None;
        break;
    case 8:
        // A valid record for another selected name must not block an
        // unrelated target, or cause a read of arbitrary record paths.
        selected = (fixture.Root / L"unrelated.txt").wstring();
        expected = State::None;
        break;
    case 9:
        // Even a malformed record must not be overwritten as an output.
        Write(record, "foreign bytes");
        selected = record.wstring();
        expected = State::Ambiguous;
        break;
    case 10:
        // Same-directory requirement: tamper with the staging path.
        {
            auto bytes = Bytes(record);
            const auto name = stage.wstring();
            const std::string needle(reinterpret_cast<const char*>(name.data()),
                name.size() * sizeof(wchar_t));
            const auto at = bytes.find(needle);
            Require(at != std::string::npos, "cannot locate staging field");
            bytes[at] = 'Z';
            Write(record, bytes);
        }
        expected = State::None;
        break;
    case 11:
        selected = backup.wstring();
        expected = State::Ambiguous;
        break;
    case 12:
        // Original still present but staging already removed by cleanup.
        Require(DeleteFileW(stage.c_str()) != FALSE, "fixture cleanup failed");
        break;
    default:
        throw std::runtime_error("invalid scenario");
    }

    const auto before = Inventory(fixture.Root);
    Salamander::ArchiveRecoveryInspection inspection;
    const DWORD error = Salamander::FindArchiveRecoveryConflict(
        fixture.Root.wstring() + L"\\",
        [&](const std::wstring& name) -> const std::wstring* {
            return name == selected ? &selected : nullptr;
        }, inspection);
    Require(error == ERROR_SUCCESS, "recovery inspection failed");
    Require(inspection.State == expected, "wrong recovery state");
    if (expected != State::None)
        Require(inspection.RecordPath == record.wstring() &&
            inspection.Target == selected, "wrong recovery paths");
    Require(Inventory(fixture.Root) == before, "read-only inspection modified file inventory");
}
} // namespace

int main()
{
    try
    {
        for (unsigned i = 0; i != 13; ++i)
        {
            std::printf("Recovery inspection scenario %u\n", i);
            Run(i);
        }
        std::puts("PASS: archive recovery inspection classifies retained originals, foreign objects and malformed records without mutation");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
