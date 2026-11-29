// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"

BOOL CRenamerDialog::ExportToTempFile()
{
    CALL_STACK_MESSAGE1("CRenamerDialog::ExportToTempFile()");

    std::string buffer;
    if (!RenamerWide::ReadManualBytes(ManualEdit.HWindow, TRUE, buffer, TempEncoding))
        return Error(IDS_WRITETEMP);
    const DWORD len = static_cast<DWORD>(buffer.size());

    // create the name of the tmp file
    if (!TempDirectory.Create())
        return Error(IDS_CREATETEMP);
    TempFile = TempDirectory.File(L"list.txt");

    // create/open the tmp file
    HANDLE file = CreateFileW(RenamerWide::ApiPath(TempFile.c_str()).c_str(), GENERIC_WRITE, FILE_SHARE_READ, NULL,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        TempDirectory.Reset();
        return Error(IDS_CREATETEMP);
    }

    DWORD written = 0;
    BOOL b = WriteFile(file, buffer.data(), len, &written, NULL) && written == len;

    CloseHandle(file);

    if (!b)
    {
        TempDirectory.Reset();
        Error(IDS_WRITETEMP);
    }

    return b;
}

BOOL CRenamerDialog::ImportFromTempFile()
{
    CALL_STACK_MESSAGE1("CRawEditValDialog::ImportFromTempFile()");
    // open the tmp file
    HANDLE file = CreateFileW(RenamerWide::ApiPath(TempFile.c_str()).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return Error(IDS_OPENTEMP);

    CQuadWord size;
    DWORD err;
    if (!SG->SalGetFileSize(file, size, err))
    {
        CloseHandle(file);
        return ErrorL(err, IDS_SIZEOFTEMP);
    }

    if (size.HiDWord > 0 || size.LoDWord >= INT_MAX / sizeof(WCHAR))
    {
        CloseHandle(file);
        return Error(IDS_LONGDATA);
    }

    TBuffer<char> buffer;
    if (!buffer.Reserve(size.LoDWord + 1))
    {
        CloseHandle(file);
        return Error(IDS_LOWMEM);
    }

    DWORD read = 0;
    BOOL b = ReadFile(file, buffer.Get(), size.LoDWord, &read, NULL) && read == size.LoDWord;

    CloseHandle(file);

    if (b)
    {
        buffer.Get()[size.LoDWord] = 0;
        b = RenamerWide::SetManualBytes(ManualEdit.HWindow, buffer.Get(),
                                        size.LoDWord, TempEncoding, FALSE);
    }
    if (!b)
        Error(IDS_READTEMP);

    return b;
}

BOOL EscapeQuotes(const char* string, char* escaped)
{
    CALL_STACK_MESSAGE2("EscapeQuotes(%s, )", string);
    int c = 0;
    while (*string)
    {
        if (c >= 4095)
            return FALSE;
        if (*string == '"')
        {
            *escaped++ = '\\';
            c++;
        }
        *escaped++ = *string++;
        c++;
    }
    if (c == 4096)
        return FALSE;
    *escaped++ = 0;
    return TRUE;
}

BOOL CRenamerDialog::ExecuteCommand(const WCHAR* command)
{
    CALL_STACK_MESSAGE1("CRenamerDialog::ExecuteCommand(W)");
    // create the command line
    WCHAR shell[32768];
    DWORD shellLength = GetEnvironmentVariableW(L"SHELL", shell, _countof(shell));
    if (!shellLength)
    {
        shellLength = GetEnvironmentVariableW(L"COMSPEC", shell, _countof(shell));
        if (!shellLength)
            return FALSE;
    }
    if (shellLength >= _countof(shell)) return Error(IDS_LONGDATA);

    BOOL sh = wcsstr(RenamerWide::FileName(shell), L"sh") != NULL;
    RenamerWide::ProcessPath processApplication;
    const BOOL absoluteShell = (shellLength > 2 && shell[1] == L':' && (shell[2] == L'\\' || shell[2] == L'/')) ||
        wcsncmp(shell, L"\\\\", 2) == 0;
    if (absoluteShell && !processApplication.Resolve(shell, FALSE)) return ErrorL(GetLastError(), IDS_PROCESS);
    std::wstring commandLine = L"\"" + (absoluteShell ? processApplication.Path() : std::wstring(shell)) +
        (sh ? L"\" -c \"" : L"\" /C ");
    if (sh)
    {
        for (const WCHAR* at = command; *at; ++at)
        {
            if (*at == L'"') commandLine += L'\\';
            commandLine += *at;
        }
        commandLine += L'"';
    }
    else
    {
        commandLine += command;
    }
    if (commandLine.size() >= 32767) return Error(IDS_LONGDATA);
    RenamerWide::TemporaryDirectory tempDir;
    std::wstring outName, errName;
    RenamerWide::ProcessPath processDirectory;
    if (!processDirectory.Resolve(RootW.c_str(), TRUE)) return ErrorL(GetLastError(), IDS_PROCESS);
    HANDLE inPipeWr = INVALID_HANDLE_VALUE;
    HANDLE inPipeWrDup = INVALID_HANDLE_VALUE;
    HANDLE inPipeRd = INVALID_HANDLE_VALUE;
    HANDLE outFile = INVALID_HANDLE_VALUE;
    HANDLE errFile = INVALID_HANDLE_VALUE;
    PROCESS_INFORMATION pi{};
    struct HandleScope
    {
        HANDLE* Handles[7];
        ~HandleScope()
        {
            const DWORD error = GetLastError();
            for (HANDLE* handle : Handles)
                if (*handle && *handle != INVALID_HANDLE_VALUE) CloseHandle(*handle);
            SetLastError(error);
        }
    } handles{{&inPipeWr, &inPipeWrDup, &inPipeRd, &outFile, &errFile, &pi.hProcess, &pi.hThread}};
    SECURITY_ATTRIBUTES saAttr;
    TBuffer<char> buffer;
    CQuadWord size;
    BOOL ret = TRUE;
    DWORD len = 0;
    std::string input;
    std::wstring stderrText;
    RenamerWide::TextEncoding encoding;
    if (!RenamerWide::ReadManualBytes(ManualEdit.HWindow, FALSE, input, encoding))
        return Error(IDS_WRITEPIPE);
    len = static_cast<DWORD>(input.size());

    // so the handles can be inherited
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.lpSecurityDescriptor = NULL;
    saAttr.bInheritHandle = TRUE;

    // create names for the tmp files
    if (!tempDir.Create())
        return Error(IDS_CREATETEMP);
    outName = tempDir.File(L"stdout");
    errName = tempDir.File(L"stderr");

    // create the pipe for input
    if (!CreatePipe(&inPipeRd, &inPipeWr, &saAttr, 0))
    {
        inPipeWr = INVALID_HANDLE_VALUE;
        inPipeRd = INVALID_HANDLE_VALUE;
        ret = Error(IDS_CREATEPIPE);
        goto LERROR;
    }
    if (!DuplicateHandle(GetCurrentProcess(), inPipeWr,
                         GetCurrentProcess(), &inPipeWrDup, 0,
                         FALSE,
                         DUPLICATE_SAME_ACCESS))
    {
        ret = Error(IDS_CREATEPIPE);
        goto LERROR;
    }
    CloseHandle(inPipeWr);
    inPipeWr = INVALID_HANDLE_VALUE;

    // create/open tmp files for output
    outFile = CreateFileW(RenamerWide::ApiPath(outName.c_str()).c_str(), GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, &saAttr, CREATE_NEW,
                         FILE_ATTRIBUTE_TEMPORARY, NULL);
    errFile = CreateFileW(RenamerWide::ApiPath(errName.c_str()).c_str(), GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, &saAttr, CREATE_NEW,
                         FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (outFile == INVALID_HANDLE_VALUE ||
        errFile == INVALID_HANDLE_VALUE)
    {
        ret = Error(IDS_CREATETEMP);
        goto LERROR;
    }

    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_SHOWMINIMIZED;
    si.hStdInput = inPipeRd;
    si.hStdOutput = outFile;
    si.hStdError = errFile;

    if (!CreateProcessW(absoluteShell ? processApplication.Path().c_str() : NULL, &commandLine[0], NULL, NULL, TRUE,
                       CREATE_DEFAULT_ERROR_MODE | NORMAL_PRIORITY_CLASS,
                       NULL, processDirectory.Path().empty() ? NULL : processDirectory.Path().c_str(), &si, &pi))
    {
        ret = Error(IDS_PROCESS);
        goto LERROR;
    }

    CloseHandle(inPipeRd);
    inPipeRd = INVALID_HANDLE_VALUE;

    DWORD written;
    if (!WriteFile(inPipeWrDup, input.data(), len, &written, NULL) || written != len)
    {
        if (GetLastError() != ERROR_BROKEN_PIPE)
            ret = Error(IDS_WRITEPIPE);
    }

    CloseHandle(inPipeWrDup);
    inPipeWrDup = INVALID_HANDLE_VALUE;

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    pi.hProcess = pi.hThread = NULL;

    // verify that no error occurred
    size.HiDWord = 0;
    size.LoDWord = SetFilePointer(errFile, 0, LPLONG(&size.HiDWord), FILE_END);
    if (exitCode || size.HiDWord || size.LoDWord)
    {
        if (size.HiDWord > 0 || size.LoDWord >= INT_MAX / sizeof(WCHAR))
        {
            ret = Error(IDS_LONGDATA);
            goto LERROR;
        }
        if (!buffer.Reserve(size.LoDWord + 1))
        {
            ret = Error(IDS_LOWMEM);
            goto LERROR;
        }

        LONG l;
        l = 0;
        SetFilePointer(errFile, 0, &l, FILE_BEGIN);

        DWORD read;
        if (ReadFile(errFile, buffer.Get(), size.LoDWord, &read, NULL) && read == size.LoDWord)
        {
            buffer.Get()[size.LoDWord] = 0;
            if (!RenamerWide::DecodeText(buffer.Get(), size.LoDWord, encoding, stderrText))
            {
                ret = Error(IDS_READTEMP);
                goto LERROR;
            }
            ret = CCommandErrorDialog(HWindow, commandLine.c_str(), exitCode, stderrText.c_str()).Execute() == IDOK;
            if (!ret)
                goto LERROR;
        }
        else
        {
            ret = Error(IDS_READTEMP);
            goto LERROR;
        }
    }

    if (!ret)
        goto LERROR;

    // read the text from the file
    size.HiDWord = 0;
    size.LoDWord = SetFilePointer(outFile, 0, LPLONG(&size.HiDWord), FILE_END);

    if (size.HiDWord > 0 || size.LoDWord >= INT_MAX / sizeof(WCHAR))
    {
        ret = Error(IDS_LONGDATA);
        goto LERROR;
    }

    if (!buffer.Reserve(size.LoDWord + 1))
    {
        ret = Error(IDS_LOWMEM);
        goto LERROR;
    }

    LONG l;
    l = 0;
    SetFilePointer(outFile, 0, &l, FILE_BEGIN);

    DWORD read;
    if (ReadFile(outFile, buffer.Get(), size.LoDWord, &read, NULL) && read == size.LoDWord)
    {
        buffer.Get()[size.LoDWord] = 0;
        if (!RenamerWide::SetManualBytes(ManualEdit.HWindow, buffer.Get(),
                                         size.LoDWord, encoding, TRUE))
        {
            ret = Error(IDS_READTEMP);
            goto LERROR;
        }
    }
    else
    {
        ret = Error(IDS_READTEMP);
        goto LERROR;
    }

LERROR:
    return ret;
}
