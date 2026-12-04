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
using Point = Salamander::ArchiveMutationCheckpoint;
using Inventory = std::map<std::wstring, std::string>;
constexpr auto Target = L"archive-\u4E2D\u6587-\U0001F680.7z";
constexpr auto Guard = L"guard.txt";
constexpr DWORD CrashCode = 41;

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct Handle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    Handle() = default;
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
};

struct Fixture
{
    fs::path Root;
    Fixture()
    {
        const auto parent = fs::temp_directory_path();
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-MutationRollback-" +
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
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
    ~Fixture()
    {
        std::error_code error;
        fs::remove_all(Root, error);
    }
};

DWORD Seed(const fs::path& path, const char* bytes, DWORD count) noexcept
{
    Handle file;
    file.Value = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file.Value == INVALID_HANDLE_VALUE)
        return GetLastError();
    DWORD written = 0;
    if (!WriteFile(file.Value, bytes, count, &written, nullptr))
        return GetLastError();
    if (written != count)
        return ERROR_WRITE_FAULT;
    return FlushFileBuffers(file.Value) ? ERROR_SUCCESS : GetLastError();
}

std::wstring Identity(HANDLE handle)
{
    BY_HANDLE_FILE_INFORMATION info{};
    Require(GetFileInformationByHandle(handle, &info) != FALSE, "identity query failed");
    return std::to_wstring(info.dwVolumeSerialNumber) + L":" +
        std::to_wstring(info.nFileIndexHigh) + L":" + std::to_wstring(info.nFileIndexLow);
}

std::wstring Identity(const fs::path& path)
{
    Handle file;
    file.Value = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(file.Value != INVALID_HANDLE_VALUE, "cannot open identity");
    return Identity(file.Value);
}

std::wstring Fill(ArchiveMutationStage& stage)
{
    std::wstring identity;
    {
        Handle writer;
        Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
        constexpr char bytes[] = "replacement";
        DWORD written = 0;
        Require(WriteFile(writer.Value, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
            written == sizeof(bytes) - 1, "stage write failed");
        identity = Identity(writer.Value);
    }
    Require(stage.Complete() == ERROR_SUCCESS, "stage completion failed");
    return identity;
}

Inventory ReadInventory(const fs::path& root)
{
    Inventory result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        Require(entry.is_regular_file(), "unexpected non-file");
        std::ifstream in(entry.path(), std::ios::binary);
        Require(static_cast<bool>(in), "cannot open result bytes");
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Require(!in.bad(), "result read failed");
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

std::string ExpectedRecord(const fs::path& target, const fs::path& stage,
                           const std::wstring& oldId, const std::wstring& newId)
{
    const std::wstring text = L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + Extended(target) + L"\r\nStaging: " + Extended(stage) +
        L"\r\nOriginal recovery: " + Extended(stage) + L".previous\r\n"
        L"Original identity (volume:index-high:index-low): " + oldId +
        L"\r\nStaging identity (volume:index-high:index-low): " + newId + L"\r\n";
    return std::string(reinterpret_cast<const char*>(text.data()), text.size() * sizeof(wchar_t));
}

void SeedFixture(const fs::path& root)
{
    Require(Seed(root / Target, "original", 8) == ERROR_SUCCESS, "cannot seed original");
    Require(Seed(root / Guard, "guard", 5) == ERROR_SUCCESS, "cannot seed guard");
}

void RunRollback(bool retainCollision)
{
    Fixture fixture;
    SeedFixture(fixture.Root);
    const auto target = fixture.Root / Target;
    const auto guardId = Identity(fixture.Root / Guard);
    const auto oldId = Identity(target);
    std::wstring newId;
    fs::path stagePath;
    {
        ArchiveMutationOriginal original;
        ArchiveMutationStage stage;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
        Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
        stagePath = stage.Path();
        newId = Fill(stage);
        DWORD collisionError = ERROR_INVALID_DATA, removalError = ERROR_SUCCESS;
        bool beforeRestore = false;
        const DWORD error = original.ReplaceWithCheckpoint(stage, [&](Point point) noexcept {
            if (point == Point::OriginalMoved)
                collisionError = Seed(target, "foreign", 7);
            else if (point == Point::BeforeRestore)
            {
                beforeRestore = true;
                if (!retainCollision && !DeleteFileW(target.c_str()))
                    removalError = GetLastError();
            }
        });
        Require(collisionError == ERROR_SUCCESS && beforeRestore && removalError == ERROR_SUCCESS,
            "actual rename collision or rollback checkpoint not reached");
        Require(error != ERROR_SUCCESS, "failed publication reported success");
        Require(original.NeedsRecovery() == retainCollision, "wrong recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }
    Inventory expected{{Guard, "guard"}, {stagePath.filename().wstring(), "replacement"}};
    Require(Identity(stagePath) == newId, "stage identity changed");
    Require(Identity(fixture.Root / Guard) == guardId, "guard identity changed");
    if (retainCollision)
    {
        const fs::path backup(stagePath.wstring() + L".previous");
        const fs::path record(stagePath.wstring() + L".record");
        expected.emplace(Target, "foreign");
        expected.emplace(backup.filename().wstring(), "original");
        expected.emplace(record.filename().wstring(), ExpectedRecord(target, stagePath, oldId, newId));
        Require(Identity(backup) == oldId, "retained original identity changed");
    }
    else
    {
        expected.emplace(Target, "original");
        Require(Identity(target) == oldId, "restored original identity changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "rollback inventory or record differs");
}

constexpr Point CrashPoints[] = {Point::RecordFlushed, Point::OriginalMoved,
    Point::ReplacementPublished, Point::OriginalRetired};

int Child(const fs::path& root, unsigned phase)
{
    const auto target = root / Target;
    ArchiveMutationOriginal original;
    ArchiveMutationStage stage;
    Require(original.Open(target.c_str()) == ERROR_SUCCESS, "child original open failed");
    Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "child stage create failed");
    Fill(stage);
    original.ReplaceWithCheckpoint(stage, [&](Point point) noexcept {
        if (point == CrashPoints[phase])
            TerminateProcess(GetCurrentProcess(), CrashCode);
    });
    return 2; // must never return from a reached crash checkpoint
}

void RunChild(const fs::path& root, unsigned phase)
{
    std::wstring executable(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
    Require(length != 0 && length < executable.size(), "cannot locate test executable");
    executable.resize(length);
    std::wstring command = L"\"" + executable + L"\" \"" + root.wstring() + L"\" " + std::to_wstring(phase);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    Require(CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
        0, nullptr, nullptr, &startup, &process), "cannot start owned child");
    Handle child, thread;
    child.Value = process.hProcess;
    thread.Value = process.hThread;
    if (WaitForSingleObject(child.Value, 15000) != WAIT_OBJECT_0)
    {
        TerminateProcess(child.Value, 2);
        WaitForSingleObject(child.Value, 5000);
        throw std::runtime_error("child did not finish");
    }
    DWORD code = 0;
    Require(GetExitCodeProcess(child.Value, &code) && code == CrashCode, "child missed crash checkpoint");
}

void RunCrash(unsigned phase)
{
    Fixture fixture;
    SeedFixture(fixture.Root);
    const auto target = fixture.Root / Target;
    const auto oldId = Identity(target);
    const auto guardId = Identity(fixture.Root / Guard);
    RunChild(fixture.Root, phase);
    const auto actual = ReadInventory(fixture.Root);
    fs::path stage;
    for (const auto& item : actual)
    {
        constexpr std::wstring_view suffix = L".tmp.record";
        const std::wstring_view name(item.first);
        if (name.size() >= suffix.size() && name.substr(name.size() - suffix.size()) == suffix)
        {
            Require(stage.empty(), "multiple recovery records after crash");
            stage = fixture.Root / item.first.substr(0, item.first.size() - 7);
        }
    }
    Require(!stage.empty(), "missing recovery record after crash");
    const fs::path backup(stage.wstring() + L".previous");
    const fs::path record(stage.wstring() + L".record");
    const auto newId = Identity(phase < 2 ? stage : target);
    Require(oldId != newId, "replacement identity equals original");
    Inventory expected{{Guard, "guard"},
        {record.filename().wstring(), ExpectedRecord(target, stage, oldId, newId)}};
    if (phase == 0)
    {
        expected.emplace(Target, "original");
        Require(Identity(target) == oldId, "original identity changed");
    }
    if (phase < 2)
        expected.emplace(stage.filename().wstring(), "replacement");
    else
        expected.emplace(Target, "replacement");
    if (phase == 1 || phase == 2)
    {
        expected.emplace(backup.filename().wstring(), "original");
        Require(Identity(backup) == oldId, "recovery identity changed");
    }
    Require(Identity(fixture.Root / Guard) == guardId, "guard identity changed");
    Require(actual == expected, "crash inventory or record differs");
}
}

int wmain(int argc, wchar_t** argv)
{
    try
    {
        if (argc == 3 && argv[2][0] >= L'0' && argv[2][0] <= L'3' && argv[2][1] == L'\0')
            return Child(fs::path(argv[1]), static_cast<unsigned>(argv[2][0] - L'0'));
        Require(argc == 1, "unexpected arguments");
        RunRollback(false);
        RunRollback(true);
        for (unsigned phase = 0; phase != 4; ++phase)
        {
            std::printf("Mutation crash checkpoint %u\n", phase);
            RunCrash(phase);
        }
        std::puts("PASS: actual archive mutation rollback, blocked restore and four process crash checkpoints.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
