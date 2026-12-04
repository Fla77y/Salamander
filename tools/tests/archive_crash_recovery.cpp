// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_publication.h"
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
constexpr auto Target = L"\u4E2D\u6587-\U0001F680.txt";
constexpr auto Stage = L".opensal-7z-test.tmp";
constexpr auto Backup = L".opensal-7z-test.tmp.previous";
constexpr auto Record = L".opensal-7z-test.tmp.record";
constexpr DWORD Checkpoint = 41;

struct Handle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    Handle() = default;
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { Close(); }
    void Close()
    {
        if (Value != INVALID_HANDLE_VALUE)
        {
            CloseHandle(Value);
            Value = INVALID_HANDLE_VALUE;
        }
    }
};

struct Fixture
{
    fs::path Root;
    Fixture()
    {
        const auto parent = fs::temp_directory_path();
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-ArchiveCrash-" +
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

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void Seed(const fs::path& path, const std::string& bytes)
{
    Handle handle;
    handle.Value = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    Require(handle.Value != INVALID_HANDLE_VALUE, "cannot create seed");
    DWORD written = 0;
    const auto size = static_cast<DWORD>(bytes.size());
    Require(WriteFile(handle.Value, bytes.data(), size, &written, nullptr) &&
        written == size && FlushFileBuffers(handle.Value), "cannot flush seed");
}

std::wstring Identity(const fs::path& path)
{
    Handle handle;
    handle.Value = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    BY_HANDLE_FILE_INFORMATION info{};
    Require(handle.Value != INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(handle.Value, &info), "cannot read seed identity");
    return std::to_wstring(info.dwVolumeSerialNumber) + L":" +
        std::to_wstring(info.nFileIndexHigh) + L":" + std::to_wstring(info.nFileIndexLow);
}

std::map<std::wstring, std::string> Inventory(const fs::path& root)
{
    std::map<std::wstring, std::string> result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        Require(entry.is_regular_file(), "unexpected non-file");
        std::ifstream input(entry.path(), std::ios::binary);
        Require(static_cast<bool>(input), "cannot read result");
        result.emplace(entry.path().filename().wstring(),
            std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()));
        Require(!input.bad(), "result read failed");
    }
    return result;
}

int Child(const fs::path& root, unsigned phase)
{
    Handle old, incoming, record;
    old.Value = CreateFileW((root / Target).c_str(), GENERIC_READ | DELETE, 0, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    incoming.Value = CreateFileW((root / Stage).c_str(), GENERIC_WRITE | DELETE | FILE_READ_ATTRIBUTES,
        0, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(old.Value != INVALID_HANDLE_VALUE && incoming.Value != INVALID_HANDLE_VALUE,
        "cannot lock fixture files");
    const DWORD createError = Salamander::CreateArchiveRecoveryRecord(
        (root / Record).wstring(), (root / Target).wstring(), (root / Stage).wstring(),
        (root / Backup).wstring(), old.Value, incoming.Value, record.Value);
    if (phase == 5)
    {
        Require((createError == ERROR_FILE_EXISTS || createError == ERROR_ALREADY_EXISTS) &&
            record.Value == INVALID_HANDLE_VALUE, "foreign record was opened");
        return static_cast<int>(Checkpoint);
    }
    Require(createError == ERROR_SUCCESS, "cannot create recovery record");
    auto backup = Salamander::MakeArchiveNoReplaceRename((root / Backup).wstring());
    auto target = Salamander::MakeArchiveNoReplaceRename((root / Target).wstring());
    if (phase >= 1)
        Require(Salamander::RenameArchiveObject(old.Value, backup) == ERROR_SUCCESS,
            "cannot move original");
    if (phase >= 2)
        Require(Salamander::RenameArchiveObject(incoming.Value, target) == ERROR_SUCCESS,
            "cannot publish replacement");
    if (phase == 3 || phase == 4)
    {
        FILE_DISPOSITION_INFO remove{TRUE};
        Require(SetFileInformationByHandle(old.Value, FileDispositionInfo, &remove, sizeof(remove)),
            "cannot retire original");
        old.Close();
    }
    if (phase == 4)
    {
        Require(Salamander::CloseArchiveRecoveryRecord(record.Value, false) == ERROR_SUCCESS,
            "cannot clean resolved record");
        return static_cast<int>(Checkpoint);
    }
    if (phase == 6)
    {
        Require(Salamander::CloseArchiveRecoveryRecord(record.Value, true) == ERROR_SUCCESS,
            "cannot preserve unresolved record");
        return static_cast<int>(Checkpoint);
    }
    // Abrupt termination: no C++ destructors or orderly recovery/cleanup.
    TerminateProcess(GetCurrentProcess(), Checkpoint);
    return 2;
}

void RunChild(const fs::path& root, unsigned phase)
{
    std::wstring executable(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
        static_cast<DWORD>(executable.size()));
    Require(length != 0 && length < executable.size(), "cannot locate test executable");
    executable.resize(length);
    std::wstring command = L"\"" + executable + L"\" \"" + root.wstring() + L"\" " +
        std::to_wstring(phase);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    Require(CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
        0, nullptr, nullptr, &startup, &process), "cannot start owned child");
    Handle child, thread;
    child.Value = process.hProcess;
    thread.Value = process.hThread;
    const DWORD wait = WaitForSingleObject(child.Value, 15000);
    if (wait != WAIT_OBJECT_0)
    {
        TerminateProcess(child.Value, 2);
        WaitForSingleObject(child.Value, 5000);
        throw std::runtime_error("child did not finish");
    }
    DWORD code = 0;
    Require(GetExitCodeProcess(child.Value, &code) && code == Checkpoint,
        "child failed before checkpoint");
}

void Run(unsigned phase)
{
    Fixture fixture;
    const auto& root = fixture.Root;
    Seed(root / Target, "original-bytes");
    Seed(root / Stage, "incoming-bytes");
    Seed(root / L"guard.txt", "foreign-guard");
    if (phase == 5)
        Seed(root / Record, "foreign-record");
    // Independent expected bytes: identities are collected before the child
    // starts and the record format is not generated with the product helper.
    const std::wstring expectedText = L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + (root / Target).wstring() + L"\r\nStaging: " +
        (root / Stage).wstring() + L"\r\nOriginal recovery: " + (root / Backup).wstring() +
        L"\r\nOriginal identity (volume:index-high:index-low): " + Identity(root / Target) +
        L"\r\nStaging identity (volume:index-high:index-low): " + Identity(root / Stage) + L"\r\n";
    const std::string expectedRecord(reinterpret_cast<const char*>(expectedText.data()),
        expectedText.size() * sizeof(wchar_t));
    RunChild(root, phase);
    std::map<std::wstring, std::string> expected{{L"guard.txt", "foreign-guard"}};
    if (phase == 0 || phase == 5)
        expected.emplace(Target, "original-bytes");
    if (phase == 0 || phase == 1 || phase == 5)
        expected.emplace(Stage, "incoming-bytes");
    if (phase == 1 || phase == 2 || phase == 6)
        expected.emplace(Backup, "original-bytes");
    if (phase == 2 || phase == 3 || phase == 4 || phase == 6)
        expected.emplace(Target, "incoming-bytes");
    if (phase != 4)
        expected.emplace(Record, phase == 5 ? "foreign-record" : expectedRecord);
    Require(Inventory(root) == expected, "exact post-process inventory or recovery record differs");
}
} // namespace

int wmain(int argc, wchar_t** argv)
{
    try
    {
        if (argc == 3 && argv[2][0] >= L'0' && argv[2][0] <= L'6' && argv[2][1] == L'\0')
            return Child(fs::path(argv[1]), static_cast<unsigned>(argv[2][0] - L'0'));
        Require(argc == 1, "unexpected arguments");
        for (unsigned phase = 0; phase <= 6; ++phase)
        {
            std::printf("Archive recovery checkpoint %u\n", phase);
            Run(phase);
        }
        std::puts("PASS: persistent Win32 archive recovery intent across abrupt termination, retirement and foreign collision");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
