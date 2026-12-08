// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "../../src/common/pack_spawn_command.h"
#include <cstdio>
#include <stdexcept>

namespace
{
using namespace Salamander::PackSpawnDetail;
void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void TestHelperPaths()
{
    std::wstring path = L"C:\\install \u6771\u4EAC\\salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_SUCCESS, "short helper path");
    Require(path == L"C:\\install \u6771\u4EAC\\utils\\salspawn.exe", "exact short Unicode helper path");

    const std::wstring deep = std::wstring(120, L'a') + L"\\" + std::wstring(120, L'b') +
        L"\\\u6771\u4EAC \U0001F600\\";
    path = L"C:\\" + deep + L"salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_SUCCESS, "long DOS path");
    Require(path == L"\\\\?\\C:\\" + deep + L"utils\\salspawn.exe", "exact extended DOS path");
    path = L"\\\\server\\share\\" + deep + L"salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_SUCCESS, "long UNC path");
    Require(path == L"\\\\?\\UNC\\server\\share\\" + deep + L"utils\\salspawn.exe", "exact extended UNC path");
    path = L"\\\\?\\C:\\" + deep + L"salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_SUCCESS, "already extended path");
    Require(path == L"\\\\?\\C:\\" + deep + L"utils\\salspawn.exe", "no duplicate extended prefix");
    path = L"salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_BAD_PATHNAME, "module without directory");
    path = L"C:\\" + std::wstring(32760, L'a') + L"\\salamand.exe";
    Require(BuildPackSpawnPath(path, "salspawn.exe") == ERROR_FILENAME_EXCED_RANGE, "overlong helper rejected");
}

void TestCommandContracts()
{
    const std::wstring helper = L"\\\\?\\C:\\path with spaces\\\u6771\u4EAC\\utils\\salspawn.exe";
    const char* command = "\"archiver with spaces.exe\" \"a b\" \"\"";
    std::wstring application, full, directory;
    Require(PreparePackSpawnCommand(helper, "-c10000", command, "C:\\archive dir",
        application, full, directory) == ERROR_SUCCESS, "prepare command");
    Require(application == helper, "application identity");
    Require(full == L"\"" + helper + L"\" -c10000 \"archiver with spaces.exe\" \"a b\" \"\"", "literal child command");
    Require(directory == L"C:\\archive dir", "exact working directory");
    Require(PreparePackSpawnCommand(helper, "-c10000", command, nullptr,
        application, full, directory) == ERROR_SUCCESS && directory.empty(), "null working directory");
    Require(PreparePackSpawnCommand(helper, "-c10000", nullptr, nullptr,
        application, full, directory) == ERROR_INVALID_PARAMETER, "missing child");
    Require(PreparePackSpawnCommand(L"", "-c10000", command, nullptr,
        application, full, directory) == ERROR_INVALID_PARAMETER, "missing helper");
    const std::size_t overhead = helper.size() + std::wstring(L"\"\" -c10000 ").size();
    const std::string largest(32766 - overhead, 'a');
    Require(PreparePackSpawnCommand(helper, "-c10000", largest.c_str(), nullptr,
        application, full, directory) == ERROR_SUCCESS && full.size() == 32766, "largest Win32 command");
    const std::string tooLong = largest + 'a';
    Require(PreparePackSpawnCommand(helper, "-c10000", tooLong.c_str(), nullptr,
        application, full, directory) == ERROR_FILENAME_EXCED_RANGE, "Win32 command overflow");
    Require(PackSpawnFitsDosLimit(std::wstring(127, L'a')), "127-byte DOS command");
    Require(!PackSpawnFitsDosLimit(std::wstring(128, L'a')), "128-byte DOS command rejected");

    // A non-ACP character must not become a substituted DOS command. If the
    // system ACP is UTF-8 (or otherwise represents it), exact text may fit.
    const std::wstring unicode = L"\u6771\u4EAC\U0001F600";
    char encoded[128]{};
    const int count = WideCharToMultiByte(CP_ACP, 0, unicode.c_str(), -1,
        encoded, static_cast<int>(sizeof(encoded)), nullptr, nullptr);
    wchar_t decoded[128]{};
    const bool exact = count > 0 && MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
        encoded, count, decoded, static_cast<int>(sizeof(decoded) / sizeof(decoded[0]))) > 0 &&
        unicode == decoded;
    Require(PackSpawnFitsDosLimit(unicode) == exact, "DOS code page round trip");

    std::string program;
    Require(ExtractPackProgramName(" \t\"C:\\program files\\archive.exe\" -a", program) &&
        program == "C:\\program files\\archive.exe", "quoted diagnostic name");
    Require(ExtractPackProgramName("archiver.exe\t-a", program) && program == "archiver.exe", "unquoted diagnostic name");
    const std::string longName = "C:\\" + std::string(400, 'a') + ".exe";
    const std::string longCommand = "\"" + longName + "\" -a";
    Require(ExtractPackProgramName(longCommand.c_str(), program) && program == longName, "complete over-MAX_PATH diagnostic");
}

void TestRealProcess()
{
    // Use this exact executable as the owned probe. The child independently
    // checks Windows/CRT argument parsing and returns a distinct exit code.
    std::wstring executable(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
    Require(length != 0 && length < executable.size(), "probe executable path");
    executable.resize(length);
    std::wstring application, full, directory;
    Require(PreparePackSpawnCommand(executable, "-c10000",
        "\"archiver with spaces\" \"a b\" \"\" tail", nullptr,
        application, full, directory) == ERROR_SUCCESS, "real probe preparation");
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    Require(CreateProcessW(application.c_str(), full.data(), nullptr, nullptr,
        FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process) != FALSE, "real probe start");
    CloseHandle(process.hThread);
    const DWORD wait = WaitForSingleObject(process.hProcess, 10000);
    DWORD code = 0;
    const bool received = wait == WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess, &code) != FALSE;
    if (wait != WAIT_OBJECT_0)
    {
        TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, 5000);
    }
    CloseHandle(process.hProcess);
    Require(received && code == 37, "exact independently parsed child arguments and exit code");
}
}

int wmain(int argc, wchar_t** argv)
{
    if (argc > 1)
    {
        return argc == 6 && std::wstring(argv[1]) == L"-c10000" &&
            std::wstring(argv[2]) == L"archiver with spaces" &&
            std::wstring(argv[3]) == L"a b" && std::wstring(argv[4]).empty() &&
            std::wstring(argv[5]) == L"tail" ? 37 : 1;
    }
    try
    {
        TestHelperPaths();
        TestCommandContracts();
        TestRealProcess();
        std::puts("PASS: external archiver helper path, exact command, bounds, diagnostics and real process");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
