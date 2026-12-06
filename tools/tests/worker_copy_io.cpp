// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "../../src/common/win32_worker_copy_io.h"
#include "../../src/common/win32_owned_directory.h"
#include "../../src/plugins/renamer/cross_root_move.h"
#include <objbase.h>
#include <cassert>
#include <cstdio>
#include <thread>
#include <cstdlib>
#ifdef _DEBUG
#include <crtdbg.h>
#endif

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")

namespace Io = Salamander::WorkerCopyIo;

namespace
{
std::wstring Extended(const std::wstring& path)
{
    std::wstring result;
    DWORD error;
    assert(Salamander::TryMakeExtendedLengthPath(path.c_str(), result, error));
    return result;
}

Salamander::Utf16DiskPath Owned(const std::wstring& path)
{
    Salamander::Utf16DiskPath result;
    Salamander::Utf16PathError error;
    assert(Salamander::Utf16DiskPath::TryCreateAbsolute(std::u16string(path.begin(), path.end()), result, error));
    return result;
}

struct Fixture
{
    std::vector<std::wstring> Directories;
    std::wstring Source, Target;
    Salamander::WorkerCopyPathStore Store;
    Salamander::WorkerCopyPaths* Paths;

    Fixture()
    {
        wchar_t module[32768];
        const DWORD length = GetModuleFileNameW(nullptr, module, _countof(module));
        assert(length > 0 && length < _countof(module));
        std::wstring root(module, length);
        root.resize(root.find_last_of(L'\\') + 1);
        GUID id;
        assert(SUCCEEDED(CoCreateGuid(&id)));
        wchar_t text[40];
        assert(StringFromGUID2(id, text, _countof(text)) > 0);
        root += L"worker-copy-" + std::wstring(text);
        for (int level = 0; level < 4; ++level)
        {
            assert(CreateDirectoryW(Extended(root).c_str(), nullptr));
            Directories.push_back(root);
            if (level != 3)
                root += L"\\東京_😀_" + std::wstring(80, L'a');
        }
        Source = root + L"\\元_😀.bin";
        Target = root + L"\\先_😀.bin";
        assert(Source.size() > MAX_PATH);
        HANDLE source = CreateFileW(Extended(Source).c_str(), GENERIC_WRITE, 0, nullptr,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        assert(source != INVALID_HANDLE_VALUE);
        DWORD written;
        assert(WriteFile(source, "data", 4, &written, nullptr) && written == 4);
        assert(CloseHandle(source));
        DWORD error;
        Paths = Store.Add(Owned(Source), Owned(Target), error);
        assert(Paths != nullptr);
    }

    ~Fixture()
    {
        DeleteFileW(Extended(Target).c_str());
        DeleteFileW(Extended(Source).c_str());
        for (auto directory = Directories.rbegin(); directory != Directories.rend(); ++directory)
            assert(RemoveDirectoryW(Extended(*directory).c_str()));
    }
};

bool MakeFixtureHardLink(const Fixture& fixture)
{
    const BOOL created = CreateHardLinkW(Extended(fixture.Target).c_str(), Extended(fixture.Source).c_str(), nullptr);
    const DWORD error = created ? ERROR_SUCCESS : GetLastError();
    if (!created)
        std::fprintf(stderr, "Hard-link fixture setup failed: Win32 %lu\n", error);
    return created != FALSE;
}

void Io_WhenTokensAreBound_UsesOriginalWidePathsAndMetadata()
{
    // Arrange
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    const char* sourceName = fixture.Paths->SourceToken.c_str();
    const char* targetName = fixture.Paths->TargetToken.c_str();
    HANDLE source = Io::OpenRaw(sourceName, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, 0, nullptr);
    assert(source != INVALID_HANDLE_VALUE && fixture.Paths->HasSourceIdentity);
    // Act
    HANDLE target = Io::OpenRaw(targetName, GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
    assert(target != INVALID_HANDLE_VALUE);
    char bytes[4];
    DWORD count;
    assert(ReadFile(source, bytes, sizeof(bytes), &count, nullptr) && count == sizeof(bytes));
    assert(WriteFile(target, bytes, sizeof(bytes), &count, nullptr) && count == sizeof(bytes));
    assert(Io::SetAttributes(targetName, FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_ARCHIVE));
    // Assert: metadata probes must also work while our target is open exclusively.
    assert((Io::Attributes(targetName) & FILE_ATTRIBUTE_HIDDEN) != 0);
    assert(CloseHandle(target) && CloseHandle(source));
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    PACL dacl = nullptr;
    assert(Io::GetSecurity(const_cast<char*>(sourceName), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
        nullptr, nullptr, &dacl, nullptr, &descriptor) == ERROR_SUCCESS);
    assert(Io::SetSecurity(const_cast<char*>(targetName), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
        nullptr, nullptr, dacl, nullptr) == ERROR_SUCCESS);
    LocalFree(descriptor);
}

void Io_WhenCreatingAnAlternateStream_RefusesToReplaceExistingData()
{
    // Arrange
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    const auto streamPath = Extended(fixture.Source) + L":識別_😀:$DATA";

    // Act: create a stream on a file whose main stream already exists.
    HANDLE stream = Io::CreateNewAlternateStream(streamPath.c_str());
    assert(stream != INVALID_HANDLE_VALUE);
    DWORD count;
    assert(WriteFile(stream, "ads", 3, &count, nullptr) && count == 3);
    assert(CloseHandle(stream));

    // Assert: a second create fails without changing the existing stream.
    assert(Io::CreateNewAlternateStream(streamPath.c_str()) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_FILE_EXISTS);
    stream = CreateFileW(streamPath.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(stream != INVALID_HANDLE_VALUE);
    char bytes[3];
    assert(ReadFile(stream, bytes, sizeof(bytes), &count, nullptr) && count == sizeof(bytes));
    assert(memcmp(bytes, "ads", sizeof(bytes)) == 0);
    assert(CloseHandle(stream));
}

void Io_WhenUnknownOrSourceMutation_RefusesWithoutChangingFiles()
{
    // Arrange
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    // Act / Assert
    assert(Io::OpenRaw("unknown", GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_INVALID_NAME);
    assert(Io::OpenRaw(fixture.Paths->SourceToken.c_str(), GENERIC_WRITE, 0,
        nullptr, CREATE_ALWAYS, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_ACCESS_DENIED);
    assert(!Io::Delete(fixture.Paths->SourceToken.c_str()) && GetLastError() == ERROR_ACCESS_DENIED);
    assert(GetFileAttributesW(Extended(fixture.Source).c_str()) != INVALID_FILE_ATTRIBUTES);
    std::thread other([] { assert(Io::Current == nullptr); });
    other.join();
    {
        Io::Scope nested(nullptr);
        assert(Io::Current == nullptr);
    }
    assert(Io::Current == fixture.Paths);
}

void Io_WhenTargetIsSourceHardLink_NeverTruncatesOrChangesSource()
{
    // Arrange
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    assert(MakeFixtureHardLink(fixture));
    HANDLE source = Io::OpenRaw(fixture.Paths->SourceToken.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(source != INVALID_HANDLE_VALUE);
    const DWORD attributes = Io::Attributes(fixture.Paths->SourceToken.c_str());
    // Act / Assert
    assert(Io::OpenRaw(fixture.Paths->TargetToken.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_ALWAYS, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_INVALID_PARAMETER);
    assert(!Io::SetAttributes(fixture.Paths->TargetToken.c_str(), FILE_ATTRIBUTE_READONLY));
    assert(!Io::Delete(fixture.Paths->TargetToken.c_str()));
    assert(Io::Attributes(fixture.Paths->SourceToken.c_str()) == attributes);
    LARGE_INTEGER size;
    assert(GetFileSizeEx(source, &size) && size.QuadPart == 4);
    assert(CloseHandle(source));
}

void Io_WhenSourceReplacedBetweenRetries_RejectsDifferentFileId()
{
    // Arrange
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    const char* token = fixture.Paths->SourceToken.c_str();
    // Keep the old identity alive before opening it without delete sharing.
    assert(MakeFixtureHardLink(fixture));
    HANDLE source = Io::OpenRaw(token, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, 0, nullptr);
    assert(source != INVALID_HANDLE_VALUE);
    assert(CloseHandle(source));
    assert(DeleteFileW(Extended(fixture.Source).c_str()));
    HANDLE replacement = CreateFileW(Extended(fixture.Source).c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(replacement != INVALID_HANDLE_VALUE && CloseHandle(replacement));
    // Act / Assert
    assert(Io::OpenRaw(token, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_FILE_INVALID);
}
void Io_WhenUnicodeMoveStarts_RejectsOccupiedTargetAndConcurrentSourceWriter()
{
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    fixture.Paths->CaptureTargetIdentity = true;
    const char* sourceToken = fixture.Paths->SourceToken.c_str();
    const char* targetToken = fixture.Paths->TargetToken.c_str();

    HANDLE pinnedSource = Io::OpenRaw(sourceToken, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(pinnedSource != INVALID_HANDLE_VALUE);
    // The worker must deny an external concurrent writer while F6 copies.
    HANDLE writer = CreateFileW(Extended(fixture.Source).c_str(), GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(writer == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_SHARING_VIOLATION);

    HANDLE foreignTarget = CreateFileW(Extended(fixture.Target).c_str(), GENERIC_WRITE,
        0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(foreignTarget != INVALID_HANDLE_VALUE);
    DWORD count = 0;
    assert(WriteFile(foreignTarget, "SAFE", 4, &count, nullptr) && count == 4);
    assert(CloseHandle(foreignTarget));

    // The legacy copy worker may ask OPEN_ALWAYS. Unicode F6 must turn
    // its first write into CREATE_NEW, never truncate this foreign file.
    assert(Io::OpenRaw(targetToken, GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_FILE_EXISTS);
    assert(!Io::SetAttributes(targetToken, FILE_ATTRIBUTE_HIDDEN));
    assert(GetLastError() == ERROR_FILE_EXISTS);
    assert((GetFileAttributesW(Extended(fixture.Target).c_str()) & FILE_ATTRIBUTE_HIDDEN) == 0);
    assert(!Io::Delete(targetToken));
    assert(GetLastError() == ERROR_FILE_EXISTS);
    HANDLE readTarget = CreateFileW(Extended(fixture.Target).c_str(), GENERIC_READ,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(readTarget != INVALID_HANDLE_VALUE);
    char protectedBytes[4]{};
    count = 0;
    assert(ReadFile(readTarget, protectedBytes, 4, &count, nullptr) &&
        count == 4 && std::memcmp(protectedBytes, "SAFE", 4) == 0);
    assert(CloseHandle(readTarget) && CloseHandle(pinnedSource));
}

void Io_WhenUnicodeMoveRetries_RequiresSameTargetIdentityAndNoRecreation()
{
    Fixture fixture;
    Io::Scope scope(fixture.Paths);
    fixture.Paths->CaptureTargetIdentity = true;
    const char* sourceToken = fixture.Paths->SourceToken.c_str();
    const char* targetToken = fixture.Paths->TargetToken.c_str();
    HANDLE source = Io::OpenRaw(sourceToken, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(source != INVALID_HANDLE_VALUE && CloseHandle(source));
    HANDLE target = Io::OpenRaw(targetToken, GENERIC_WRITE, 0,
        nullptr, OPEN_ALWAYS, 0, nullptr);
    assert(target != INVALID_HANDLE_VALUE && fixture.Paths->HasTargetIdentity);
    assert(CloseHandle(target));

    // A missing target can never be recreated by a retry.
    assert(DeleteFileW(Extended(fixture.Target).c_str()));
    assert(Io::OpenRaw(targetToken, GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetFileAttributesW(Extended(fixture.Target).c_str()) == INVALID_FILE_ATTRIBUTES);

    HANDLE replaced = CreateFileW(Extended(fixture.Target).c_str(), GENERIC_WRITE,
        0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(replaced != INVALID_HANDLE_VALUE && CloseHandle(replaced));
    // A new file with the original name must not receive ADS/ACL/attributes
    // or any future write, despite the worker's saved destination token.
    assert(Io::OpenRaw(targetToken, GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, 0, nullptr) == INVALID_HANDLE_VALUE);
    assert(GetLastError() == ERROR_FILE_INVALID);
    assert(!Io::SetAttributes(targetToken, FILE_ATTRIBUTE_HIDDEN));
    assert(GetLastError() == ERROR_FILE_INVALID);
    assert((GetFileAttributesW(Extended(fixture.Target).c_str()) &
        FILE_ATTRIBUTE_HIDDEN) == 0);
}

void Renamer_WhenCopyingToNewName_PreservesEmptyAndNonemptyStreams()
{
    Fixture fixture;
    const auto source = Extended(fixture.Source);
    const auto target = Extended(fixture.Target);
    HANDLE probe = CreateFileW(source.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, 0, nullptr);
    assert(probe != INVALID_HANDLE_VALUE);
    DWORD flags;
    assert(GetVolumeInformationByHandleW(probe, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0));
    assert(CloseHandle(probe));
    if ((flags & FILE_NAMED_STREAMS) == 0)
    {
        std::puts("Renamer named-stream probe unavailable on this test filesystem.");
        return;
    }

    HANDLE empty = CreateFileW((source + L":Empty").c_str(), GENERIC_WRITE, 0,
                               nullptr, CREATE_ALWAYS, 0, nullptr);
    assert(empty != INVALID_HANDLE_VALUE && CloseHandle(empty));
    HANDLE data = CreateFileW((source + L":Payload").c_str(), GENERIC_WRITE, 0,
                              nullptr, CREATE_ALWAYS, 0, nullptr);
    const char expected[] = "named";
    DWORD count;
    assert(data != INVALID_HANDLE_VALUE);
    assert(WriteFile(data, expected, sizeof(expected), &count, nullptr) && count == sizeof(expected));
    assert(CloseHandle(data));

    DWORD error;
    bool copied;
    const bool moved = RenamerWide::MoveAcrossRootsToNewFile(
        fixture.Source.c_str(), fixture.Target.c_str(), copied, error);
    if (!moved)
        std::fprintf(stderr, "Renamer verified move failed: Win32 %lu (copy published: %d)\n", error, copied);
    assert(moved);
    assert(copied && error == ERROR_SUCCESS);
    assert(GetFileAttributesW(source.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND);
    WIN32_FIND_STREAM_DATA stream{};
    HANDLE find = FindFirstStreamW(target.c_str(), FindStreamInfoStandard, &stream, 0);
    assert(find != INVALID_HANDLE_VALUE);
    FindClose(find);
    HANDLE movedEmpty = CreateFileW((target + L":Empty").c_str(), GENERIC_READ, FILE_SHARE_READ,
                                     nullptr, OPEN_EXISTING, 0, nullptr);
    LARGE_INTEGER size{};
    assert(movedEmpty != INVALID_HANDLE_VALUE && GetFileSizeEx(movedEmpty, &size) && size.QuadPart == 0);
    assert(CloseHandle(movedEmpty));
    HANDLE movedData = CreateFileW((target + L":Payload").c_str(), GENERIC_READ, FILE_SHARE_READ,
                                    nullptr, OPEN_EXISTING, 0, nullptr);
    char actual[sizeof(expected)];
    assert(movedData != INVALID_HANDLE_VALUE && ReadFile(movedData, actual, sizeof(actual), &count, nullptr));
    assert(count == sizeof(expected) && std::memcmp(actual, expected, sizeof(expected)) == 0);
    assert(CloseHandle(movedData));
    std::puts("PASS: Renamer verified copy-then-delete preserves empty and nonempty ADS");
}

void Archive_WhenMaterializingDirectory_OwnsOnlyTheNewObject()
{
    Fixture fixture;
    const auto directory = fixture.Directories.back() + L"\\archive-child";
    const auto emptyChild = directory + L"\\\u6771-empty";
    HANDLE created;
    assert(Salamander::CreateOwnedUnicodeDirectory(directory, created) == ERROR_SUCCESS);
    assert(created != INVALID_HANDLE_VALUE);
    HANDLE child;
    assert(Salamander::CreateOwnedUnicodeDirectory(emptyChild, child) == ERROR_SUCCESS);
    assert(child != INVALID_HANDLE_VALUE);
    HANDLE duplicate;
    const DWORD collision = Salamander::CreateOwnedUnicodeDirectory(directory, duplicate);
    assert((collision == ERROR_ALREADY_EXISTS || collision == ERROR_FILE_EXISTS) &&
           duplicate == INVALID_HANDLE_VALUE);
    const DWORD attrs = GetFileAttributesW(Extended(directory).c_str());
    assert(attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0);
    FILE_DISPOSITION_INFO removal{TRUE};
    assert(SetFileInformationByHandle(child, FileDispositionInfo, &removal, sizeof(removal)));
    assert(CloseHandle(child));
    assert(SetFileInformationByHandle(created, FileDispositionInfo, &removal, sizeof(removal)));
    assert(CloseHandle(created));
    assert(GetFileAttributesW(Extended(directory).c_str()) == INVALID_FILE_ATTRIBUTES &&
           GetLastError() == ERROR_FILE_NOT_FOUND);
    std::puts("PASS: Unicode archive staging owns nested directories and refuses occupied names");
}

} // namespace

int main()
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#ifdef _DEBUG
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    Io_WhenTokensAreBound_UsesOriginalWidePathsAndMetadata();
    Io_WhenCreatingAnAlternateStream_RefusesToReplaceExistingData();
    Io_WhenUnknownOrSourceMutation_RefusesWithoutChangingFiles();
    Io_WhenTargetIsSourceHardLink_NeverTruncatesOrChangesSource();
    Io_WhenSourceReplacedBetweenRetries_RejectsDifferentFileId();
    Io_WhenUnicodeMoveStarts_RejectsOccupiedTargetAndConcurrentSourceWriter();
    Io_WhenUnicodeMoveRetries_RequiresSameTargetIdentityAndNoRecreation();
    Renamer_WhenCopyingToNewName_PreservesEmptyAndNonemptyStreams();
    Archive_WhenMaterializingDirectory_OwnsOnlyTheNewObject();
    return std::puts("PASS: scoped W worker I/O, metadata, hard-link safety, pinned Unicode F6 identity and thread isolation"), 0;
}
