// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_archive_recovery_restore.h"
#include <cstdio>
#include <map>
#include <stdexcept>

namespace
{
constexpr auto TargetName = L"original-\u4E2D\u6587-\U0001F680.txt";
constexpr auto StageName = L".opensal-7z-12345678-0000000000000001-0000000000000002.tmp";

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct File
{
    HANDLE Value;
    explicit File(HANDLE value) : Value(value) {}
    ~File() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    File(const File&) = delete;
    File& operator=(const File&) = delete;
};

struct Fixture
{
    std::vector<std::wstring> Directories;
    std::wstring Parent;
    ~Fixture()
    {
        if (!Parent.empty())
        {
            for (const auto& leaf : {std::wstring(TargetName), std::wstring(StageName),
                std::wstring(StageName) + L".previous", std::wstring(StageName) + L".record",
                std::wstring(L"guard.txt")})
                DeleteFileW((Parent + leaf).c_str());
        }
        for (auto it = Directories.rbegin(); it != Directories.rend(); ++it)
            RemoveDirectoryW(it->c_str());
    }

    void Create()
    {
        WCHAR temp[32767]{};
        const DWORD length = GetTempPathW(static_cast<DWORD>(sizeof(temp) / sizeof(temp[0])), temp);
        Require(length >= 3 && length < sizeof(temp) / sizeof(temp[0]) &&
            temp[1] == L':' && temp[2] == L'\\', "local temporary directory required");
        const std::wstring root = L"\\\\?\\" + std::wstring(temp, length) +
            L"OpenSal-RecoveryLong-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
            std::to_wstring(GetTickCount64());
        Directories.reserve(7);
        for (unsigned attempt = 0; attempt != 32; ++attempt)
        {
            const auto candidate = root + L"-" + std::to_wstring(attempt);
            if (CreateDirectoryW(candidate.c_str(), nullptr))
            {
                Directories.push_back(candidate);
                break;
            }
            Require(GetLastError() == ERROR_ALREADY_EXISTS, "cannot create private root");
        }
        Require(!Directories.empty(), "no unique fixture root");
        for (unsigned level = 0; level != 5; ++level)
        {
            const auto path = Directories.back() + L"\\level-" + std::to_wstring(level) +
                L"-\u4E2D\u6587-\U0001F680-" + std::wstring(80, L'x');
            Require(CreateDirectoryW(path.c_str(), nullptr) != FALSE, "cannot create long directory");
            Directories.push_back(path);
        }
        Parent = Directories.back() + L"\\";
        Require(Parent.size() - 4 > MAX_PATH, "fixture parent must exceed MAX_PATH without prefix");
    }
};

void Write(const std::wstring& path, const std::string& bytes)
{
    const File file(CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    Require(file.Value != INVALID_HANDLE_VALUE, "cannot create fixture file");
    DWORD written = 0;
    Require(WriteFile(file.Value, bytes.data(), static_cast<DWORD>(bytes.size()),
        &written, nullptr) != FALSE && written == bytes.size(), "fixture write failed");
}

struct Evidence
{
    std::wstring Identity;
    std::string Bytes;
    bool operator==(const Evidence& rhs) const
    {
        return Identity == rhs.Identity && Bytes == rhs.Bytes;
    }
};

Evidence Read(const std::wstring& path)
{
    const File file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    Require(file.Value != INVALID_HANDLE_VALUE, "cannot read fixture file");
    BY_HANDLE_FILE_INFORMATION info{};
    Require(GetFileInformationByHandle(file.Value, &info) != FALSE &&
        (info.nFileIndexHigh || info.nFileIndexLow) && info.nNumberOfLinks == 1 &&
        !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)),
        "unexpected fixture identity or type");
    Require(info.nFileSizeHigh == 0 && info.nFileSizeLow < 65536, "unexpected fixture size");
    Evidence value;
    value.Identity = std::to_wstring(info.dwVolumeSerialNumber) + L":" +
        std::to_wstring(info.nFileIndexHigh) + L":" + std::to_wstring(info.nFileIndexLow);
    value.Bytes.resize(info.nFileSizeLow);
    DWORD actual = 0;
    Require(ReadFile(file.Value, value.Bytes.data(), info.nFileSizeLow, &actual, nullptr) != FALSE &&
        actual == info.nFileSizeLow, "fixture read failed");
    return value;
}

struct Search
{
    HANDLE Value;
    ~Search() { if (Value != INVALID_HANDLE_VALUE) FindClose(Value); }
};

std::map<std::wstring, Evidence> Inventory(const std::wstring& parent)
{
    WIN32_FIND_DATAW data{};
    const Search search{FindFirstFileW((parent + L"*").c_str(), &data)};
    Require(search.Value != INVALID_HANDLE_VALUE, "cannot enumerate fixture");
    std::map<std::wstring, Evidence> entries;
    do
    {
        const std::wstring name = data.cFileName;
        if (name == L"." || name == L"..")
            continue;
        Require(entries.emplace(name, Read(parent + name)).second, "duplicate inventory name");
    } while (FindNextFileW(search.Value, &data));
    Require(GetLastError() == ERROR_NO_MORE_FILES, "fixture enumeration failed");
    return entries;
}

void Run(unsigned scenario)
{
    Fixture fixture;
    fixture.Create();
    const auto target = fixture.Parent + TargetName;
    const auto stage = fixture.Parent + StageName;
    const auto backup = stage + L".previous";
    const auto record = stage + L".record";
    Write(target, "original long-path bytes");
    Write(stage, "incoming long-path bytes");
    Write(fixture.Parent + L"guard.txt", "unrelated guard bytes");
    const auto original = Read(target);
    const auto incoming = Read(stage);
    Require(original.Identity != incoming.Identity, "fixture identities must differ");
    const std::wstring description =
        L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + target + L"\r\nStaging: " + stage + L"\r\nOriginal recovery: " + backup +
        L"\r\nOriginal identity (volume:index-high:index-low): " + original.Identity +
        L"\r\nStaging identity (volume:index-high:index-low): " + incoming.Identity + L"\r\n";
    Write(record, std::string(reinterpret_cast<const char*>(description.data()),
        description.size() * sizeof(wchar_t)));
    Require(MoveFileW(target.c_str(), backup.c_str()) != FALSE, "cannot seed interrupted rename");
    auto expected = Inventory(fixture.Parent);
    Require(expected.size() == 4 && expected.at(std::wstring(StageName) + L".previous") == original,
        "unexpected interrupted fixture");

    unsigned confirmations = 0;
    DWORD result = ERROR_SUCCESS;
    {
        const File lock(scenario == 3 ? CreateFileW(backup.c_str(), GENERIC_READ, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr) : INVALID_HANDLE_VALUE);
        if (scenario == 3)
            Require(lock.Value != INVALID_HANDLE_VALUE, "cannot lock original against rename");
        result = Salamander::RestoreMissingArchiveOriginal(target, record,
            [&](const Salamander::ArchiveRecoveryRestorePlan& plan) {
                ++confirmations;
                Require(plan.Target == target && plan.Record == record &&
                    plan.Original == backup && plan.Staging == stage &&
                    plan.VolumeTarget.compare(0, 11, L"\\\\?\\Volume{") == 0 &&
                    plan.VolumeTarget.substr(49) == target.substr(7), "wrong confirmation paths");
                if (scenario == 2)
                    Write(target, "foreign target during consent");
                return scenario != 1;
            });
    }
    const DWORD expectedError = scenario == 0 ? ERROR_SUCCESS :
        scenario == 1 ? ERROR_CANCELLED : scenario == 2 ? ERROR_FILE_EXISTS : ERROR_SHARING_VIOLATION;
    if (result != expectedError)
        std::fprintf(stderr, "Expected Win32 error %lu, actual %lu\n", expectedError, result);
    Require(result == expectedError, "unexpected restore result");
    Require(confirmations == (scenario == 3 ? 0u : 1u), "wrong confirmation count");
    if (scenario == 0)
    {
        expected.erase(std::wstring(StageName) + L".previous");
        expected.emplace(TargetName, original);
    }
    else if (scenario == 2)
    {
        const auto foreign = Read(target);
        Require(foreign.Bytes == "foreign target during consent" &&
            foreign.Identity != original.Identity && foreign.Identity != incoming.Identity,
            "foreign target changed");
        expected.emplace(TargetName, foreign);
    }
    Require(Inventory(fixture.Parent) == expected, "inventory, identities or bytes changed");
    if (scenario == 0)
    {
        unsigned retries = 0;
        const DWORD retry = Salamander::RestoreMissingArchiveOriginal(target, record,
            [&](const Salamander::ArchiveRecoveryRestorePlan&) { ++retries; return true; });
        Require(retry != ERROR_SUCCESS && retries == 0, "restored record must not cause another mutation");
        Require(Inventory(fixture.Parent) == expected, "repeat attempt changed inventory");
    }
    std::printf("PASS: long recovery scenario %u; parent=%zu UTF-16 units\n",
        scenario, fixture.Parent.size() - 4);
}
} // namespace

int main()
{
    try
    {
        for (unsigned scenario = 0; scenario != 4; ++scenario)
            Run(scenario);
        std::puts("PASS: explicit Unicode long-path recovery and fail-closed refusal");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s (GetLastError=%lu)\n", e.what(), GetLastError());
        return 1;
    }
}
