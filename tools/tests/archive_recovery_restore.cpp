// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_recovery_restore.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>

namespace
{
namespace fs = std::filesystem;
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
            const auto candidate = parent / (L"OpenSal-RecoveryRestore-" +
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

std::wstring Identity(const fs::path& path)
{
    HANDLE handle = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(handle != INVALID_HANDLE_VALUE, "cannot inspect fixture identity");
    BY_HANDLE_FILE_INFORMATION info{};
    const BOOL success = GetFileInformationByHandle(handle, &info);
    CloseHandle(handle);
    Require(success != FALSE && (info.nFileIndexHigh || info.nFileIndexLow), "invalid fixture identity");
    return std::to_wstring(info.dwVolumeSerialNumber) + L":" +
        std::to_wstring(info.nFileIndexHigh) + L":" + std::to_wstring(info.nFileIndexLow);
}

std::map<std::wstring, std::string> Inventory(const fs::path& root)
{
    std::map<std::wstring, std::string> result;
    for (const auto& entry : fs::directory_iterator(root))
        result.emplace(entry.path().filename().wstring(), Bytes(entry.path()));
    return result;
}

void Move(const fs::path& from, const fs::path& to)
{
    Require(MoveFileW(from.c_str(), to.c_str()) != FALSE, "fixture rename failed");
}

std::wstring Extended(const fs::path& path)
{
    const auto value = path.wstring();
    Require(value.size() >= 3 && value[1] == L':' && value[2] == L'\\',
        "fixture requires local drive path");
    return L"\\\\?\\" + value;
}

void Run(unsigned scenario)
{
    Fixture fixture;
    const auto target = fixture.Root / Target;
    const auto stage = fixture.Root / Leaf;
    const auto backup = fs::path(stage.wstring() + L".previous");
    const auto record = fs::path(stage.wstring() + L".record");
    const auto guard = fixture.Root / L"guard.txt";
    Write(target, "old bytes");
    Write(stage, "new bytes");
    Write(guard, "guard bytes");
    const auto oldId = Identity(target);
    const auto newId = Identity(stage);
    Require(oldId != newId, "fixture identities must differ");
    const auto describedTarget = scenario == 7 ? fixture.Root / L"other.txt" : target;
    const std::wstring description =
        L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + Extended(describedTarget) + L"\r\nStaging: " + Extended(stage) +
        L"\r\nOriginal recovery: " + Extended(backup) +
        L"\r\nOriginal identity (volume:index-high:index-low): " + oldId +
        L"\r\nStaging identity (volume:index-high:index-low): " + newId + L"\r\n";
    Write(record, std::string(reinterpret_cast<const char*>(description.data()),
        description.size() * sizeof(wchar_t)));
    Move(target, backup);
    DWORD expected = ERROR_SUCCESS;
    unsigned expectedConfirmations = 0;
    switch (scenario)
    {
    case 0: expectedConfirmations = 1; break;
    case 1: expected = ERROR_CANCELLED; expectedConfirmations = 1; break;
    case 2: Write(target, "foreign target"); expected = ERROR_FILE_EXISTS; break;
    case 3: Require(DeleteFileW(stage.c_str()) != FALSE, "cannot remove stage"); expected = ERROR_FILE_NOT_FOUND; break;
    case 4: Write(record, "malformed"); expected = ERROR_INVALID_DATA; break;
    case 5: Move(backup, fixture.Root / L"held-original.txt"); Write(backup, "foreign original"); expected = ERROR_FILE_INVALID; break;
    case 6: expected = ERROR_FILE_EXISTS; expectedConfirmations = 1; break;
    case 7: expected = ERROR_INVALID_DATA; break;
    case 8: Require(CreateHardLinkW((fixture.Root / L"alias.txt").c_str(), backup.c_str(), nullptr) != FALSE,
                "cannot create hardlink"); expected = ERROR_FILE_INVALID; break;
    default: throw std::runtime_error("invalid scenario");
    }
    auto before = Inventory(fixture.Root);
    unsigned confirmations = 0;
    const DWORD result = Salamander::RestoreMissingArchiveOriginal(Extended(target), Extended(record),
        [&](const Salamander::ArchiveRecoveryRestorePlan& plan) {
            ++confirmations;
            Require(plan.Target == Extended(target) && plan.Record == Extended(record) &&
                plan.Original == Extended(backup) && plan.Staging == Extended(stage),
                "incorrect confirmation paths");
            Require(plan.VolumeTarget.compare(0, 11, L"\\\\?\\Volume{") == 0,
                "confirmation missing pinned volume target");
            if (scenario == 6)
                Write(target, "foreign target during consent");
            return scenario != 1;
        });
    Require(result == expected, "wrong restore result");
    Require(confirmations == expectedConfirmations, "wrong number of explicit confirmations");
    if (scenario == 0)
    {
        before.erase(backup.filename().wstring());
        before.emplace(target.filename().wstring(), "old bytes");
        Require(Identity(target) == oldId, "restored identity differs");
    }
    else if (scenario == 6)
        before.emplace(target.filename().wstring(), "foreign target during consent");
    Require(Inventory(fixture.Root) == before, "unexpected file mutation");
    if (fs::exists(stage))
        Require(Identity(stage) == newId, "staging identity changed");
    if (scenario != 0 && scenario != 5)
        Require(Identity(backup) == oldId, "original identity changed on refusal");
}
} // namespace

int main()
{
    try
    {
        for (unsigned i = 0; i != 9; ++i)
        {
            std::printf("Explicit recovery restore scenario %u\n", i);
            Run(i);
        }
        std::puts("PASS: explicit original restore, no replacement, retained record/staging and exact refusal inventory");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
