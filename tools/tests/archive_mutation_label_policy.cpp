// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_original.h"
#include <sddl.h>
#include <aclapi.h>
#include <initializer_list>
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
            const auto candidate = parent / (L"OpenSal-MutationLabelPolicy-" +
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

using Label = std::vector<std::vector<BYTE>>;

Label ReadLabelFromDescriptor(PSECURITY_DESCRIPTOR descriptor)
{
    BOOL present = FALSE, defaulted = FALSE;
    PACL acl = nullptr;
    Require(GetSecurityDescriptorSacl(descriptor, &present, &acl, &defaulted) != FALSE,
        "cannot extract label ACL");
    Label result;
    if (!present || !acl)
        return result;
    Require(IsValidAcl(acl) != FALSE, "invalid label ACL");
    for (DWORD i = 0; i < acl->AceCount; ++i)
    {
        LPVOID raw = nullptr;
        Require(GetAce(acl, i, &raw) != FALSE, "cannot read label ACE");
        const auto* header = static_cast<const ACE_HEADER*>(raw);
        if (header->AceType != SYSTEM_MANDATORY_LABEL_ACE_TYPE)
            continue;
        const auto* bytes = static_cast<const BYTE*>(raw);
        result.emplace_back(bytes, bytes + header->AceSize);
    }
    return result;
}

Label ReadLabel(const fs::path& path)
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    auto name = path.wstring();
    const DWORD error = GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
        LABEL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &descriptor);
    LocalMemory memory;
    memory.Value = descriptor;
    Require(error == ERROR_SUCCESS && descriptor, "cannot query file integrity label");
    return ReadLabelFromDescriptor(descriptor);
}

Label ReadLabel(HANDLE file)
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    const DWORD error = GetSecurityInfo(file, SE_FILE_OBJECT,
        LABEL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &descriptor);
    LocalMemory memory;
    memory.Value = descriptor;
    Require(error == ERROR_SUCCESS && descriptor, "cannot query stage integrity label");
    return ReadLabelFromDescriptor(descriptor);
}

Label SetFixtureLabel(HANDLE file, const wchar_t* sddl)
{
    // Private disposable fixture only. An explicit low-integrity label
    // can be assigned by a normal medium/high-integrity owner.
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Require(ConvertStringSecurityDescriptorToSecurityDescriptorW(
        sddl, SDDL_REVISION_1, &descriptor, nullptr) != FALSE,
        "cannot build fixture label");
    LocalMemory memory;
    memory.Value = descriptor;
    BOOL present = FALSE, defaulted = FALSE;
    PACL acl = nullptr;
    Require(GetSecurityDescriptorSacl(descriptor, &present, &acl, &defaulted) &&
        present && acl && IsValidAcl(acl), "invalid fixture label ACL");
    const auto expected = ReadLabelFromDescriptor(descriptor);
    Require(expected.size() == 1, "fixture must have one mandatory label ACE");
    const DWORD error = SetSecurityInfo(file, SE_FILE_OBJECT,
        LABEL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, acl);
    Require(error != ERROR_ACCESS_DENIED && error != ERROR_PRIVILEGE_NOT_HELD &&
        error != ERROR_NOT_SUPPORTED, "BLOCKED: fixture label cannot be assigned");
    Require(error == ERROR_SUCCESS, "cannot apply fixture label");
    return expected;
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
    const auto guardLabel = ReadLabel(guard);
    Label originalLabel;
    {
        Handle labelWriter;
        labelWriter.Value = CreateFileW(target.c_str(), WRITE_OWNER | READ_CONTROL,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        Require(labelWriter.Value != INVALID_HANDLE_VALUE,
            "BLOCKED: cannot open original fixture to assign label");
        originalLabel = SetFixtureLabel(labelWriter.Value, L"S:(ML;;NWNRNX;;;LW)");
    }
    Require(ReadLabel(target) == originalLabel, "original policy label did not match requested ACE");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    BY_HANDLE_FILE_INFORMATION stagedId{};
    fs::path stagePath, conflictPath;
    Label conflictLabel;
    BY_HANDLE_FILE_INFORMATION conflictId{};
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
            // Deliberately give the retained staging object an explicit
            // low label; no pathname reopening or changes to the parent.
            const auto stageLabel = SetFixtureLabel(writer.Value, L"S:(ML;;NW;;;LW)");
            Require(!stageLabel.empty() && ReadLabel(writer.Value) == stageLabel,
                "fixture stage label did not match requested ACE");
            Require(stageLabel != originalLabel,
                "BLOCKED: original and stage integrity policies are not distinct");
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
            conflictLabel = ReadLabel(conflictPath);
            conflictId = Identity(conflictPath);
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) :
            error == ERROR_SUCCESS, "unexpected publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }

    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(ReadLabel(guard) == guardLabel, "guard integrity label changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
        Require(ReadLabel(stagePath) == originalLabel, "stage integrity policy was not preserved before collision");
        Require(SameIdentity(conflictId, Identity(conflictPath)), "foreign identity changed");
        Require(ReadLabel(conflictPath) == conflictLabel, "foreign integrity label changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Require(ReadLabel(target) == originalLabel, "archive integrity policy was not preserved");
}
}

int main()
{
    bool passed = true;
    for (const bool collision : {true, false})
    {
        try
        {
            Run(collision);
            std::printf("PASS: archive integrity label policy (%s).\n", collision ? "collision" : "replacement");
        }
        catch (const std::exception& error)
        {
            std::fprintf(stderr, "integrity label policy (%s): %s\n",
                collision ? "collision" : "replacement", error.what());
            passed = false;
        }
    }
    return passed ? 0 : 1;
}
