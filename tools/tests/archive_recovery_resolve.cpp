// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_recovery_resolve.h"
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
            const auto candidate = parent / (L"OpenSal-RecoveryResolve-" +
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
    const auto resolved = fs::path(record.wstring() + L".resolved");
    Write(target, "old bytes");
    Write(stage, "new bytes");
    Write(fixture.Root / L"guard.txt", "guard bytes");
    const auto oldId = Identity(target), newId = Identity(stage);
    const std::wstring description =
        L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + Extended(target) + L"\r\nStaging: " + Extended(stage) +
        L"\r\nOriginal recovery: " + Extended(backup) +
        L"\r\nOriginal identity (volume:index-high:index-low): " + oldId +
        L"\r\nStaging identity (volume:index-high:index-low): " + newId + L"\r\n";
    Write(record, std::string(reinterpret_cast<const char*>(description.data()),
        description.size() * sizeof(wchar_t)));
    const auto recordId = Identity(record);
    DWORD expected = ERROR_SUCCESS;
    unsigned confirmations = 0;
    switch (scenario)
    {
    case 0: break;
    case 1: expected = ERROR_CANCELLED; break;
    case 2: Write(resolved, "foreign record"); expected = ERROR_FILE_EXISTS; break;
    case 3: Move(target, backup); expected = ERROR_FILE_INVALID; break;
    case 4: Move(stage, fixture.Root / L"retained-stage"); Write(stage, "foreign staging"); expected = ERROR_FILE_INVALID; break;
    case 5: expected = ERROR_FILE_EXISTS; break;
    case 6: Write(backup, "foreign backup"); expected = ERROR_FILE_EXISTS; break;
    default: throw std::runtime_error("invalid scenario");
    }
    auto before = Inventory(fixture.Root);
    const DWORD result = Salamander::ArchiveResolvedRecoveryRecord(
        Extended(target), Extended(record), Extended(resolved),
        [&](const std::wstring& t, const std::wstring& s, const std::wstring& r,
            const std::wstring& a, const std::wstring& volume) {
            ++confirmations;
            Require(t == Extended(target) && s == Extended(stage) &&
                r == Extended(record) && a == Extended(resolved) &&
                volume.compare(0, 11, L"\\\\?\\Volume{") == 0,
                "incorrect archival confirmation");
            if (scenario == 5) Write(resolved, "concurrent record");
            return scenario != 1;
        });
    Require(result == expected, "wrong archival result");
    Require(confirmations == ((scenario == 0 || scenario == 1 || scenario == 5) ? 1u : 0u),
        "wrong confirmation count");
    if (scenario == 0)
    {
        const auto bytes = before.at(record.filename().wstring());
        before.erase(record.filename().wstring());
        before.emplace(resolved.filename().wstring(), bytes);
        Require(Identity(resolved) == recordId, "archived record identity changed");
        Salamander::ArchiveRecoveryInspection inspection;
        const auto selected = Extended(target);
        Require(Salamander::FindArchiveRecoveryConflict(Extended(fixture.Root) + L"\\",
            [&](const std::wstring& path) -> const std::wstring* {
                return path == selected ? &selected : nullptr;
            }, inspection) == ERROR_SUCCESS &&
            inspection.State == Salamander::ArchiveRecoveryState::None,
            "resolved record still blocks original");
    }
    else
        Require(Identity(record) == recordId, "record identity changed on refusal");
    if (scenario == 5) before.emplace(resolved.filename().wstring(), "concurrent record");
    Require(Inventory(fixture.Root) == before, "unexpected file mutation");
    if (scenario != 3) Require(Identity(target) == oldId, "original identity changed");
    if (scenario != 4) Require(Identity(stage) == newId, "staging identity changed");
}
} // namespace

int main()
{
    try
    {
        for (unsigned i = 0; i != 7; ++i)
        {
            std::printf("Resolved recovery record scenario %u\n", i);
            Run(i);
        }
        std::puts("PASS: non-destructive recovery record archival and exact refusal inventory");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
