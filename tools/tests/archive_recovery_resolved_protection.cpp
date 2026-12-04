// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_recovery.h"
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
            const auto candidate = parent / (L"OpenSal-RecoveryProtection-" +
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
    const auto active = fs::path(stage.wstring() + L".record");
    const auto archived = fs::path(active.wstring() + L".resolved");
    Write(target, "restored original");
    Write(stage, "retained incoming bytes");
    Write(fixture.Root / L"guard.txt", "guard bytes");
    // Record contents are not trusted, or even needed, to protect its names.
    Write(archived, "untrusted archived record bytes");
    const auto before = Inventory(fixture.Root);
    std::map<std::wstring, std::wstring> identities;
    for (const auto& entry : fs::directory_iterator(fixture.Root))
        identities.emplace(entry.path().filename().wstring(), Identity(entry.path()));

    auto selected = Extended(target);
    bool blocked = true;
    switch (scenario)
    {
    case 0: selected = Extended(stage); break;
    case 1: selected = Extended(archived); break;
    case 2: selected = Extended(backup); break;
    case 3: selected = Extended(active); break;
    case 4: blocked = false; break;
    case 5: selected = Extended(fixture.Root / L"unrelated.txt"); blocked = false; break;
    default: throw std::runtime_error("invalid scenario");
    }
    Salamander::ArchiveRecoveryInspection inspection;
    const DWORD result = Salamander::FindArchiveRecoveryConflict(
        Extended(fixture.Root) + L"\\",
        [&](const std::wstring& name) -> const std::wstring* {
            return name == selected ? &selected : nullptr;
        }, inspection);
    Require(result == ERROR_SUCCESS, "inspection failed");
    if (blocked)
    {
        Require(inspection.State == Salamander::ArchiveRecoveryState::Ambiguous,
            "archived recovery namespace must be protected");
        Require(inspection.Target == selected && inspection.RecordPath == Extended(archived),
            "wrong recovery conflict paths");
    }
    else
        Require(inspection.State == Salamander::ArchiveRecoveryState::None,
            "archived record blocked an ordinary destination");
    Require(Inventory(fixture.Root) == before, "inspection mutated inventory");
    for (const auto& entry : identities)
        Require(Identity(fixture.Root / entry.first) == entry.second, "inspection changed identity");
}
} // namespace

int main()
{
    try
    {
        for (unsigned i = 0; i != 6; ++i)
        {
            std::printf("Archived recovery protection scenario %u\n", i);
            Run(i);
        }
        std::puts("PASS: archived recovery names protected without blocking ordinary destinations");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
