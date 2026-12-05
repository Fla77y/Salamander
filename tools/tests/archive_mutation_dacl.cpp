// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_original.h"
#include <sddl.h>
#include <vector>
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
            const auto candidate = parent / (L"OpenSal-MutationDacl-" +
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

struct LocalMemory
{
    HLOCAL Value = nullptr;
    LocalMemory() = default;
    ~LocalMemory() { if (Value) LocalFree(Value); }
    LocalMemory(const LocalMemory&) = delete;
    LocalMemory& operator=(const LocalMemory&) = delete;
};

std::wstring CurrentUserSid()
{
    Handle token;
    Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.Value) != FALSE,
        "cannot open process token");
    DWORD size = 0;
    Require(!GetTokenInformation(token.Value, TokenUser, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0,
        "cannot size token user");
    std::vector<BYTE> buffer(size);
    Require(GetTokenInformation(token.Value, TokenUser, buffer.data(), size, &size) != FALSE,
        "cannot query token user");
    const auto* user = reinterpret_cast<const TOKEN_USER*>(buffer.data());
    LPWSTR sid = nullptr;
    Require(ConvertSidToStringSidW(user->User.Sid, &sid) != FALSE, "cannot convert user SID");
    LocalMemory owner;
    owner.Value = sid;
    return sid;
}

std::wstring ReadDacl(const fs::path& path)
{
    DWORD size = 0;
    Require(!GetFileSecurityW(path.c_str(), DACL_SECURITY_INFORMATION, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0,
        "cannot size DACL");
    std::vector<BYTE> buffer(size);
    Require(GetFileSecurityW(path.c_str(), DACL_SECURITY_INFORMATION,
        buffer.data(), size, &size) != FALSE, "cannot read DACL");
    SECURITY_DESCRIPTOR_CONTROL control{};
    DWORD revision = 0;
    Require(GetSecurityDescriptorControl(buffer.data(), &control, &revision) != FALSE,
        "cannot read descriptor control");
    LPWSTR text = nullptr;
    Require(ConvertSecurityDescriptorToStringSecurityDescriptorW(buffer.data(),
        SDDL_REVISION_1, DACL_SECURITY_INFORMATION, &text, nullptr) != FALSE,
        "cannot convert DACL");
    LocalMemory owner;
    owner.Value = text;
    return std::wstring((control & SE_DACL_PROTECTED) ? L"protected:" : L"inherited:") + text;
}

void SetFixtureDacl(const fs::path& path)
{
    // Private fixture only: retain full access for the current process user
    // and SYSTEM, deny anonymous writes, and disable parent inheritance.
    const std::wstring sddl = L"D:P(D;;FW;;;AN)(A;;FA;;;" + CurrentUserSid() +
        L")(A;;FA;;;SY)";
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Require(ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),
        SDDL_REVISION_1, &descriptor, nullptr) != FALSE, "cannot build fixture DACL");
    LocalMemory owner;
    owner.Value = descriptor;
    Require(SetFileSecurityW(path.c_str(),
        DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
        descriptor) != FALSE, "cannot apply fixture DACL");
}

void Run(bool collision)
{
    Fixture fixture;
    WCHAR volume[MAX_PATH]{};
    DWORD flags = 0;
    Require(GetVolumePathNameW(fixture.Root.c_str(), volume, _countof(volume)) &&
        GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0),
        "cannot determine fixture filesystem");
    Require((flags & FILE_PERSISTENT_ACLS) != 0,
        "BLOCKED: fixture filesystem has no persistent ACLs");
    const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
    const auto guard = fixture.Root / L"guard.txt";
    Write(target, "original");
    Write(guard, "guard");
    const auto defaultDacl = ReadDacl(target);
    const auto guardDacl = ReadDacl(guard);
    SetFixtureDacl(target);
    const auto originalDacl = ReadDacl(target);
    Require(originalDacl != defaultDacl && originalDacl.find(L"protected:") == 0,
        "fixture DACL did not become distinct and protected");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    BY_HANDLE_FILE_INFORMATION stagedId{};
    fs::path stagePath, conflictPath;
    std::wstring conflictDacl;
    {
        ArchiveMutationOriginal original;
        ArchiveMutationStage stage;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
        Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
        stagePath = stage.Path();
        {
            Handle writer;
            Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
            constexpr char bytes[] = "replacement";
            DWORD written = 0;
            Require(WriteFile(writer.Value, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
                written == sizeof(bytes) - 1, "stage write failed");
            stagedId = Identity(writer.Value);
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
            conflictDacl = ReadDacl(conflictPath);
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? error != ERROR_SUCCESS : error == ERROR_SUCCESS, "unexpected publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }

    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(ReadDacl(guard) == guardDacl, "guard DACL changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
        Require(ReadDacl(conflictPath) == conflictDacl, "foreign DACL changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Require(ReadDacl(target) == originalDacl, "archive DACL or protection was not preserved");
}
}

int main()
{
    try
    {
        Run(true);
        Run(false);
        std::puts("PASS: archive protected DACL, ACEs, replacement identity and collision preservation.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
