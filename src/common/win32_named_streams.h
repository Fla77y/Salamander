// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <winternl.h>
#include <climits>
#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#ifdef SALAMANDER_MUTATION_DACL_DIAGNOSTICS
#include <cstdio>
#endif

namespace Salamander
{
namespace NamedStreamsDetail
{
using Inventory = std::map<std::wstring, LONGLONG>;

// Enumerate through the retained object, not a second pathname lookup.
// Non-stream filesystems are handled by the caller's volume capability check.
inline DWORD Query(HANDLE file, Inventory& result)
{
    std::vector<BYTE> buffer(4096);
    while (!GetFileInformationByHandleEx(file, FileStreamInfo, buffer.data(),
        static_cast<DWORD>(buffer.size())))
    {
        const DWORD error = GetLastError();
        if (error == ERROR_HANDLE_EOF)
            return ERROR_SUCCESS;
        if (error != ERROR_MORE_DATA && error != ERROR_INSUFFICIENT_BUFFER)
            return error;
        if (buffer.size() >= 16u * 1024u * 1024u)
            return ERROR_BUFFER_OVERFLOW;
        buffer.resize(buffer.size() * 2);
    }

    constexpr size_t prefix = offsetof(FILE_STREAM_INFO, StreamName);
    size_t offset = 0;
    for (;;)
    {
        const size_t remaining = buffer.size() - offset;
        if (remaining < prefix)
            return ERROR_INVALID_DATA;
        FILE_STREAM_INFO info{};
        memcpy(&info, buffer.data() + offset, prefix);
        if (info.StreamNameLength > remaining - prefix ||
            info.StreamNameLength % sizeof(WCHAR) != 0 || info.StreamSize.QuadPart < 0)
            return ERROR_INVALID_DATA;
        std::wstring name(info.StreamNameLength / sizeof(WCHAR), L'\0');
        if (!name.empty())
            memcpy(name.data(), buffer.data() + offset + prefix, info.StreamNameLength);
        if (!name.empty() && name != L"::$DATA")
        {
            // Only named $DATA streams are supported here, not other NTFS
            // metadata or stream types. Never feed an ambiguous name to restore.
            constexpr size_t suffix = 6; // :$DATA
            if (name.size() <= suffix + 1 || name.front() != L':' ||
                name.compare(name.size() - suffix, suffix, L":$DATA") != 0 ||
                name.find(L':', 1) != name.size() - suffix ||
                name.find(L'\0') != std::wstring::npos ||
                name.find_first_of(L"\\/") != std::wstring::npos)
                return ERROR_NOT_SUPPORTED;
            if (!result.emplace(name, info.StreamSize.QuadPart).second)
                return ERROR_INVALID_DATA;
        }
        if (!info.NextEntryOffset)
            return ERROR_SUCCESS;
        if (info.NextEntryOffset < prefix + info.StreamNameLength ||
            info.NextEntryOffset >= remaining || info.NextEntryOffset % 8 != 0)
            return ERROR_INVALID_DATA;
        offset += info.NextEntryOffset;
    }
}

// Backup APIs use synchronous retained handles and an opaque context.
// Their buffers describe the stream headers and data, not pathname opens
// performed by this code. Abort releases the context on every exit.
class BackupInput
{
    HANDLE File;
    LPVOID Context = nullptr;
    BYTE Buffer[64 * 1024]{};
    DWORD Position = 0;
    DWORD Available = 0;

public:
    explicit BackupInput(HANDLE file) noexcept : File(file) {}
    BackupInput(const BackupInput&) = delete;
    BackupInput& operator=(const BackupInput&) = delete;
    ~BackupInput() { Finish(); }

    DWORD Finish() noexcept
    {
        if (!Context)
            return ERROR_SUCCESS;
        DWORD ignored = 0;
        const BOOL ok = BackupRead(File, nullptr, 0, &ignored, TRUE, FALSE, &Context);
        Context = nullptr;
        return ok ? ERROR_SUCCESS : GetLastError();
    }

    DWORD Read(BYTE* out, DWORD requested, DWORD& received) noexcept
    {
        received = 0;
        while (received < requested)
        {
            if (Position == Available)
            {
                Position = Available = 0;
                if (!BackupRead(File, Buffer, static_cast<DWORD>(sizeof(Buffer)),
                    &Available, FALSE, FALSE, &Context))
                    return GetLastError();
                if (!Available)
                    break;
            }
            const DWORD left = requested - received;
            const DWORD ready = Available - Position;
            const DWORD count = left < ready ? left : ready;
            memcpy(out + received, Buffer + Position, count);
            Position += count;
            received += count;
        }
        return ERROR_SUCCESS;
    }

    DWORD Exact(BYTE* out, DWORD count) noexcept
    {
        DWORD received = 0;
        const DWORD error = Read(out, count, received);
        return error != ERROR_SUCCESS ? error :
            (received == count ? ERROR_SUCCESS : ERROR_HANDLE_EOF);
    }

    DWORD Skip(ULONGLONG bytes) noexcept
    {
        const DWORD ready = Available - Position;
        const DWORD consume = bytes < ready ? static_cast<DWORD>(bytes) : ready;
        Position += consume;
        bytes -= consume;
        if (!bytes)
            return ERROR_SUCCESS;
        // Buffered bytes are exhausted; the OS cursor is in this substream.
        // Never seek across a header or interpret a short seek as success.
        DWORD low = 0, high = 0;
        if (!BackupSeek(File, static_cast<DWORD>(bytes), static_cast<DWORD>(bytes >> 32),
            &low, &high, &Context))
            return GetLastError();
        return ((static_cast<ULONGLONG>(high) << 32) | low) == bytes ?
            ERROR_SUCCESS : ERROR_INVALID_DATA;
    }
};

inline DWORD CreateAlternateStream(HANDLE directory, std::wstring& streamName, HANDLE& stream,
    bool shareDelete = false)
{
    UNICODE_STRING name{};
    if (streamName.size() > USHRT_MAX / sizeof(wchar_t))
        return ERROR_FILENAME_EXCED_RANGE;
    name.Buffer = streamName.data();
    name.Length = name.MaximumLength = static_cast<USHORT>(streamName.size() * sizeof(wchar_t));
    OBJECT_ATTRIBUTES object{};
    object.Length = sizeof(object);
    object.RootDirectory = directory;
    object.ObjectName = &name;
    object.Attributes = OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE;

    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto open = reinterpret_cast<decltype(&NtCreateFile)>(GetProcAddress(ntdll, "NtCreateFile"));
    const auto winError = reinterpret_cast<decltype(&RtlNtStatusToDosError)>(
        GetProcAddress(ntdll, "RtlNtStatusToDosError"));
    if (!open || !winError)
        return ERROR_PROC_NOT_FOUND;

    // FILE_CREATE can report a collision with the base directory even for
    // an absent stream. FILE_OPEN_IF never truncates an existing stream and
    // the same operation tells us whether we created it.
    IO_STATUS_BLOCK status{};
    HANDLE opened = nullptr;
    // A base-file handle with DELETE access requires delete sharing on all
    // named streams. Keep read/write sharing denied on this stream; the
    // caller's retained base handle continues to prevent external deletion.
    const DWORD sharing = shareDelete ? FILE_SHARE_DELETE : 0u;
    const NTSTATUS result = open(&opened, FILE_WRITE_DATA | SYNCHRONIZE, &object, &status,
        nullptr, FILE_ATTRIBUTE_NORMAL, sharing, FILE_OPEN_IF, FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
#ifdef SALAMANDER_MUTATION_DACL_DIAGNOSTICS
    std::fprintf(stderr, "ADS: NtCreateFile status=0x%08lX information=%llu\n",
        static_cast<unsigned long>(static_cast<ULONG>(result)),
        static_cast<unsigned long long>(status.Information));
#endif
    if (result != 0)
        return winError(result);
    if (status.Information != FILE_CREATED)
    {
        CloseHandle(opened);
        return ERROR_ALREADY_EXISTS;
    }
    stream = opened;
    return ERROR_SUCCESS;
}

inline DWORD Copy(HANDLE original, HANDLE staging, const Inventory& expected,
    bool shareDelete = false)
{
    constexpr DWORD prefix = static_cast<DWORD>(offsetof(WIN32_STREAM_ID, cStreamName));
    static_assert(prefix == 20, "Unexpected Win32 backup stream header layout");
    BackupInput input(original);
    Inventory copied;
    std::vector<BYTE> header(prefix);
    BYTE data[64 * 1024];
    for (;;)
    {
        header.resize(prefix);
        DWORD received = 0;
        DWORD error = input.Read(header.data(), prefix, received);
        if (error != ERROR_SUCCESS)
            return error;
        if (!received)
            break;
        if (received != prefix)
            return ERROR_INVALID_DATA;
        WIN32_STREAM_ID info{};
        memcpy(&info, header.data(), prefix);
        if (info.Size.QuadPart < 0 || info.dwStreamNameSize % sizeof(WCHAR) != 0 ||
            info.dwStreamNameSize > 65536u)
            return ERROR_INVALID_DATA;
        header.resize(prefix + info.dwStreamNameSize);
        error = input.Exact(header.data() + prefix, info.dwStreamNameSize);
        if (error != ERROR_SUCCESS)
            return error;

        ULONGLONG left = static_cast<ULONGLONG>(info.Size.QuadPart);
        if (info.dwStreamId != BACKUP_ALTERNATE_DATA)
        {
            // In particular, do NOT restore BACKUP_DATA (the primary data stream),
            // security descriptors, links, or any other backup stream type.
            error = input.Skip(left);
            if (error != ERROR_SUCCESS)
                return error;
            continue;
        }

        std::wstring name(info.dwStreamNameSize / sizeof(WCHAR), L'\0');
        if (!name.empty())
            memcpy(name.data(), header.data() + prefix, info.dwStreamNameSize);
        const auto found = expected.find(name);
        if (found == expected.end() || found->second != info.Size.QuadPart ||
            info.dwStreamAttributes != 0 ||
            !copied.emplace(name, info.Size.QuadPart).second)
            return ERROR_NOT_SUPPORTED;

        // The inventory has already validated this as a single named $DATA
        // stream. Create it from the pinned directory, even if it is empty.
        HANDLE stream = INVALID_HANDLE_VALUE;
        error = CreateAlternateStream(staging, name, stream, shareDelete);
        if (error != ERROR_SUCCESS)
            return error;
        struct CloseStream
        {
            HANDLE handle;
            ~CloseStream() { CloseHandle(handle); }
        } closeStream{stream};
        while (left)
        {
            const DWORD count = left < sizeof(data) ? static_cast<DWORD>(left) :
                static_cast<DWORD>(sizeof(data));
            error = input.Exact(data, count);
            if (error != ERROR_SUCCESS)
                return error;
            DWORD written = 0;
            if (!WriteFile(stream, data, count, &written, nullptr))
                return GetLastError();
            if (written != count)
                return ERROR_WRITE_FAULT;
            left -= count;
        }
    }
    const DWORD readError = input.Finish();
    if (readError != ERROR_SUCCESS)
        return readError;
    return copied == expected ? ERROR_SUCCESS : ERROR_INVALID_DATA;
}
} // namespace NamedStreamsDetail
} // namespace Salamander
