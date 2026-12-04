// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/archive_publication.h"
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
enum class Fault { LateRename, Metadata, StagingCollision, RestoreCollision, Exception, Retirement };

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
        for (unsigned i = 0; i < 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-ArchiveRollback-" +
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
    fs::path Path(const wchar_t* name) const { return Root / name; }
};

void Create(Handle& handle, const fs::path& path, const std::string& bytes)
{
    handle.Value = CreateFileW(path.c_str(), GENERIC_WRITE | DELETE | FILE_READ_ATTRIBUTES,
        0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle.Value == INVALID_HANDLE_VALUE)
        throw std::runtime_error("CREATE_NEW failed");
    DWORD written = 0;
    const auto size = static_cast<DWORD>(bytes.size());
    if (!WriteFile(handle.Value, bytes.data(), size, &written, nullptr) ||
        written != size || !FlushFileBuffers(handle.Value))
        throw std::runtime_error("fixture write failed");
}

void CreateClosed(const fs::path& path, const std::string& bytes)
{
    Handle handle;
    Create(handle, path, bytes);
}

void Discard(Handle& handle)
{
    FILE_DISPOSITION_INFO remove{TRUE};
    if (!SetFileInformationByHandle(handle.Value, FileDispositionInfo, &remove, sizeof(remove)))
        throw std::runtime_error("owned staging cleanup failed");
    handle.Close();
}

std::map<std::wstring, std::string> Inventory(const fs::path& root)
{
    std::map<std::wstring, std::string> result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        if (!entry.is_regular_file())
            throw std::runtime_error("unexpected non-file");
        std::ifstream input(entry.path(), std::ios::binary);
        if (!input)
            throw std::runtime_error("cannot read fixture result");
        result.emplace(entry.path().filename().wstring(),
            std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()));
        if (input.bad())
            throw std::runtime_error("fixture read failed");
    }
    return result;
}

bool Run(Fault fault)
{
    Fixture fixture;
    constexpr auto target = L"\u4E2D\u6587-\U0001F680.txt";
    constexpr auto stage = L"stage.tmp";
    constexpr auto previous = L"stage.tmp.previous";
    constexpr auto fresh = L"fresh.txt";
    constexpr auto freshStage = L"fresh.tmp";
    Handle old, incoming, newFile, blocked;
    Create(old, fixture.Path(target), "original-bytes");
    Create(incoming, fixture.Path(stage), "replacement-bytes");
    Create(newFile, fixture.Path(freshStage), "fresh-bytes");
    Create(blocked, fixture.Path(L"blocked.tmp"), "unpublished-bytes");
    CreateClosed(fixture.Path(L"guard.txt"), "foreign-guard");

    auto targetRename = Salamander::MakeArchiveNoReplaceRename(fixture.Path(target).wstring());
    auto stageRename = Salamander::MakeArchiveNoReplaceRename(fixture.Path(stage).wstring());
    auto backupRename = Salamander::MakeArchiveNoReplaceRename(fixture.Path(previous).wstring());
    auto freshRename = Salamander::MakeArchiveNoReplaceRename(fixture.Path(fresh).wstring());
    auto freshBack = Salamander::MakeArchiveNoReplaceRename(fixture.Path(freshStage).wstring());
    auto blockedRename = Salamander::MakeArchiveNoReplaceRename(fixture.Path(L"guard.txt").wstring());
    Salamander::ArchiveReplacementRecovery recovery, noOriginal;
    bool published = false, freshPublished = false;
    DWORD count = 0, rollbackError = ERROR_SUCCESS;
    unsigned rollbackCalls = 0, retirementCalls = 0;
    DWORD failure = ERROR_SUCCESS;
    bool exceptionCaught = false;
    try
    {
        failure = Salamander::CompleteArchivePublicationWithRollback(
            [&]() -> DWORD {
                const DWORD error = recovery.Publish(
                    [&]() { return Salamander::RenameArchiveObject(old.Value, backupRename); },
                    [&]() { return Salamander::RenameArchiveObject(incoming.Value, targetRename); },
                    [&]() { return Salamander::RenameArchiveObject(old.Value, targetRename); });
                if (error != ERROR_SUCCESS) return error;
                published = true;
                ++count;
                const DWORD freshError = Salamander::RenameArchiveObject(newFile.Value, freshRename);
                if (freshError != ERROR_SUCCESS) return freshError;
                freshPublished = true;
                ++count;
                if (fault == Fault::StagingCollision)
                    CreateClosed(fixture.Path(stage), "foreign-stage");
                if (fault == Fault::Exception)
                    throw std::runtime_error("injected before retirement");
                if (fault == Fault::LateRename || fault == Fault::StagingCollision || fault == Fault::RestoreCollision)
                    return Salamander::RenameArchiveObject(blocked.Value, blockedRename);
                return ERROR_SUCCESS;
            },
            [&]() -> DWORD { return fault == Fault::Metadata ? ERROR_WRITE_FAULT : ERROR_SUCCESS; },
            [&]() -> DWORD { ++retirementCalls; return ERROR_ACCESS_DENIED; },
            [&]() {
                ++rollbackCalls;
                rollbackError = Salamander::RollbackPublishedArchiveFile(freshPublished, count, noOriginal,
                    [&]() { return Salamander::RenameArchiveObject(newFile.Value, freshBack); },
                    []() -> DWORD { return ERROR_INVALID_FUNCTION; });
                const DWORD error = Salamander::RollbackPublishedArchiveFile(published, count, recovery,
                    [&]() { return Salamander::RenameArchiveObject(incoming.Value, stageRename); },
                    [&]() -> DWORD {
                        // A real foreign file wins the vacated target name.
                        // Restoration must fail without replacing that file.
                        if (fault == Fault::RestoreCollision)
                            CreateClosed(fixture.Path(target), "foreign-target");
                        return Salamander::RenameArchiveObject(old.Value, targetRename);
                    });
                if (rollbackError == ERROR_SUCCESS)
                    rollbackError = error;
            });
    }
    catch (const std::runtime_error& error)
    {
        if (std::string(error.what()) != "injected before retirement") throw;
        exceptionCaught = true;
    }
    if (!exceptionCaught && failure == ERROR_SUCCESS)
        return false;
    if (exceptionCaught != (fault == Fault::Exception))
        return false;
    const bool retirement = fault == Fault::Retirement;
    const bool stagingCollision = fault == Fault::StagingCollision;
    const bool restoreCollision = fault == Fault::RestoreCollision;
    if (rollbackCalls != (retirement ? 0u : 1u) || retirementCalls != (retirement ? 1u : 0u) ||
        count != (retirement ? 2u : stagingCollision ? 1u : 0u) ||
        published != (retirement || stagingCollision) || freshPublished != retirement ||
        recovery.OriginalAtRecoveryPath != (retirement || stagingCollision || restoreCollision) ||
        (rollbackError != ERROR_SUCCESS) != (stagingCollision || restoreCollision))
        return false;

    // Mirror host cleanup: discard only retained unpublished staging handles.
    if (!published) Discard(incoming);
    if (!freshPublished) Discard(newFile);
    Discard(blocked);
    incoming.Close();
    newFile.Close();
    old.Close();

    std::map<std::wstring, std::string> expected{{L"guard.txt", "foreign-guard"}};
    expected.emplace(target, retirement || stagingCollision ? "replacement-bytes" :
                             restoreCollision ? "foreign-target" : "original-bytes");
    if (retirement || stagingCollision || restoreCollision)
        expected.emplace(previous, "original-bytes");
    if (retirement)
        expected.emplace(fresh, "fresh-bytes");
    if (stagingCollision)
        expected.emplace(stage, "foreign-stage");
    return Inventory(fixture.Root) == expected;
}
} // namespace

int main()
{
    try
    {
        for (const auto fault : {Fault::LateRename, Fault::Metadata, Fault::StagingCollision,
                                Fault::RestoreCollision, Fault::Exception, Fault::Retirement})
        {
            if (!Run(fault))
            {
                std::fprintf(stderr, "FAIL: archive rollback case %d\n", static_cast<int>(fault));
                return 1;
            }
        }
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 2;
    }
    std::puts("PASS: real Win32 archive rollback, foreign-name collisions, exception and retirement boundary");
    return 0;
}
