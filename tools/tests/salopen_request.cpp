// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdio>
#include <iterator>
#include <memory>
#include <string>
#include "../../src/common/salopen_request.h"

using namespace Salamander;

namespace
{
using Handle = std::unique_ptr<void, decltype(&::CloseHandle)>;
constexpr char FirstName[] = "C:\\Fixture\\first choice.txt";
constexpr char SecondName[] = "C:\\Fixture\\second choice.txt";

bool StartReader(const wchar_t* executable, const char* name, unsigned index,
                 PROCESS_INFORMATION& reader)
{
    const Handle request(CreateSalOpenLegacyRequest(name), ::CloseHandle);
    if (!request)
        return false;
    std::wstring command = L"\"" + std::wstring(executable) + L"\" --read " +
        std::to_wstring(reinterpret_cast<UINT_PTR>(request.get())) + L" " + std::to_wstring(index);
    return StartSalOpenLegacyProcess(executable, command.data(), request.get(),
                                     CREATE_SUSPENDED | CREATE_NO_WINDOW, reader) != FALSE;
}

bool VerifyReader(PROCESS_INFORMATION& reader)
{
    if (!reader.hProcess)
        return false;
    const Handle process(reader.hProcess, ::CloseHandle);
    const Handle thread(reader.hThread, ::CloseHandle);
    if (ResumeThread(thread.get()) == MAXDWORD || WaitForSingleObject(process.get(), 10000) != WAIT_OBJECT_0)
    {
        // This fixture owns the process and launched it suspended.
        TerminateProcess(process.get(), 1);
        return false;
    }
    DWORD exitCode = 1;
    return GetExitCodeProcess(process.get(), &exitCode) && exitCode == 0;
}

bool IndependentReadersKeepTheirOriginalRequests()
{
    wchar_t executable[32768];
    const auto length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
    if (!length || length >= std::size(executable))
        return false;
    PROCESS_INFORMATION first = {}, second = {};
    const bool firstStarted = StartReader(executable, FirstName, 1, first);
    const bool secondStarted = StartReader(executable, SecondName, 2, second);

    // Both producer handles have closed and neither child has read yet.
    const bool secondRead = VerifyReader(second);
    const bool firstRead = VerifyReader(first);
    return firstStarted && secondStarted && firstRead && secondRead;
}

bool RequestPreservesBoundaryBytesAndRejectsOversize()
{
    const std::string input(SalOpenLegacyNameCapacity - 1, static_cast<char>(0xe9));
    const Handle accepted(CreateSalOpenLegacyRequest(input.c_str()), ::CloseHandle);
    const Handle rejected(CreateSalOpenLegacyRequest((input + 'a').c_str()), ::CloseHandle);
    char name[SalOpenLegacyNameCapacity];
    return accepted && !rejected && ReadSalOpenLegacyRequest(accepted.get(), name) && input == name;
}

bool RequestWithMissingTerminatorIsRejected()
{
    const Handle request(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                            0, sizeof(SalOpenLegacyRequest), nullptr), ::CloseHandle);
    if (!request)
        return false;
    auto* view = static_cast<SalOpenLegacyRequest*>(MapViewOfFile(
        request.get(), FILE_MAP_WRITE, 0, 0, sizeof(SalOpenLegacyRequest)));
    if (!view)
        return false;
    view->Version = 1;
    view->NameLength = 1;
    view->Name[0] = 'a';
    view->Name[1] = 'b';
    UnmapViewOfFile(view);

    char name[SalOpenLegacyNameCapacity];
    return !ReadSalOpenLegacyRequest(request.get(), name);
}

bool FailedLaunchReportsTheOriginalError()
{
    wchar_t executable[32768];
    const auto length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
    if (!length || length >= std::size(executable))
        return false;
    const std::wstring missing = std::wstring(executable) + L".missing";
    if (GetFileAttributesW(missing.c_str()) != INVALID_FILE_ATTRIBUTES || GetLastError() != ERROR_FILE_NOT_FOUND)
        return false;
    const Handle request(CreateSalOpenLegacyRequest(FirstName), ::CloseHandle);
    if (!request)
        return false;
    std::wstring command = L"\"" + missing + L"\"";
    PROCESS_INFORMATION process = {};

    const bool started = StartSalOpenLegacyProcess(missing.c_str(), command.data(),
                                                   request.get(), CREATE_SUSPENDED, process) != FALSE;
    const DWORD error = GetLastError();
    if (started)
    {
        TerminateProcess(process.hProcess, 1);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    return !started && error == ERROR_FILE_NOT_FOUND && !process.hProcess && !process.hThread;
}

int ReadFixtureRequest(const wchar_t* handleArgument, const wchar_t* indexArgument)
{
    UINT_PTR handle = 0;
    DWORD index = 0;
    if (!ParseSalOpenNumber(handleArgument, handle) || !handle ||
        !ParseSalOpenNumber(indexArgument, index) || index < 1 || index > 2)
        return 2;
    const Handle request(reinterpret_cast<HANDLE>(handle), ::CloseHandle);
    void* writable = MapViewOfFile(request.get(), FILE_MAP_WRITE, 0, 0, sizeof(SalOpenLegacyRequest));
    if (writable)
    {
        UnmapViewOfFile(writable);
        return 3;
    }
    char name[SalOpenLegacyNameCapacity];
    return ReadSalOpenLegacyRequest(request.get(), name) &&
                   std::string(name) == (index == 1 ? FirstName : SecondName)
               ? 0 : 4;
}
} // namespace

int wmain(int argc, wchar_t** argv)
{
    if (argc == 4 && std::wstring(argv[1]) == L"--read")
        return ReadFixtureRequest(argv[2], argv[3]);
    if (argc != 1)
        return 2;

    const bool independent = IndependentReadersKeepTheirOriginalRequests();
    const bool boundary = RequestPreservesBoundaryBytesAndRejectsOversize();
    const bool malformed = RequestWithMissingTerminatorIsRejected();
    const bool missingExecutable = FailedLaunchReportsTheOriginalError();
    std::puts(independent ? "PASS: delayed children received their own read-only selections"
                          : "FAIL: child request delivery did not preserve both selections");
    std::puts(boundary ? "PASS: exact legacy bytes and length boundary"
                       : "FAIL: legacy byte or length contract changed");
    std::puts(malformed ? "PASS: missing terminator rejected" : "FAIL: missing terminator accepted");
    std::puts(missingExecutable ? "PASS: failed launch retains the OS error"
                                : "FAIL: failed launch produced the wrong result");
    return independent && boundary && malformed && missingExecutable ? 0 : 1;
}
