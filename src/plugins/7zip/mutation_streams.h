// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace Salamander
{
namespace MutationStreamsDetail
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
        std::memcpy(&info, buffer.data() + offset, prefix);
        if (info.StreamNameLength > remaining - prefix ||
            info.StreamNameLength % sizeof(WCHAR) != 0 || info.StreamSize.QuadPart < 0)
            return ERROR_INVALID_DATA;
        std::wstring name(info.StreamNameLength / sizeof(WCHAR), L'\0');
        if (!name.empty())
            std::memcpy(name.data(), buffer.data() + offset + prefix, info.StreamNameLength);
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
            std::memcpy(out + received, Buffer + Position, count);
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

class BackupOutput
{
    HANDLE File;
    LPVOID Context = nullptr;

public:
    explicit BackupOutput(HANDLE file) noexcept : File(file) {}
    BackupOutput(const BackupOutput&) = delete;
    BackupOutput& operator=(const BackupOutput&) = delete;
    ~BackupOutput() { Finish(); }

    DWORD Finish() noexcept
    {
        if (!Context)
            return ERROR_SUCCESS;
        DWORD ignored = 0;
        const BOOL ok = BackupWrite(File, nullptr, 0, &ignored, TRUE, FALSE, &Context);
        Context = nullptr;
        return ok ? ERROR_SUCCESS : GetLastError();
    }

    DWORD Write(BYTE* bytes, DWORD count) noexcept
    {
        DWORD written = 0;
        if (!BackupWrite(File, bytes, count, &written, FALSE, FALSE, &Context))
            return GetLastError();
        return written == count ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
    }
};

inline DWORD Copy(HANDLE original, HANDLE staging, const Inventory& expected)
{
    constexpr DWORD prefix = static_cast<DWORD>(offsetof(WIN32_STREAM_ID, cStreamName));
    static_assert(prefix == 20, "Unexpected Win32 backup stream header layout");
    BackupInput input(original);
    BackupOutput output(staging);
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
        std::memcpy(&info, header.data(), prefix);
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
            // In particular, do NOT restore BACKUP_DATA (new archive bytes),
            // security descriptors, links, or any other backup stream type.
            error = input.Skip(left);
            if (error != ERROR_SUCCESS)
                return error;
            continue;
        }

        std::wstring name(info.dwStreamNameSize / sizeof(WCHAR), L'\0');
        if (!name.empty())
            std::memcpy(name.data(), header.data() + prefix, info.dwStreamNameSize);
        const auto found = expected.find(name);
        if (found == expected.end() || found->second != info.Size.QuadPart ||
            info.dwStreamAttributes != 0 ||
            !copied.emplace(name, info.Size.QuadPart).second)
            return ERROR_NOT_SUPPORTED;

        // Supply header and name together, even for an empty named stream.
        // No BACKUP_DATA header is ever passed to the output context.
        error = output.Write(header.data(), static_cast<DWORD>(header.size()));
        if (error != ERROR_SUCCESS)
            return error;
        while (left)
        {
            const DWORD count = left < sizeof(data) ? static_cast<DWORD>(left) :
                static_cast<DWORD>(sizeof(data));
            error = input.Exact(data, count);
            if (error != ERROR_SUCCESS)
                return error;
            error = output.Write(data, count);
            if (error != ERROR_SUCCESS)
                return error;
            left -= count;
        }
    }
    const DWORD readError = input.Finish();
    const DWORD writeError = output.Finish();
    if (readError != ERROR_SUCCESS)
        return readError;
    if (writeError != ERROR_SUCCESS)
        return writeError;
    return copied == expected ? ERROR_SUCCESS : ERROR_INVALID_DATA;
}
} // namespace MutationStreamsDetail

// Called only after encoding and before any recovery intent or rename.
// Do not weaken the main handles' sharing or replace either object by name.
inline DWORD PreserveArchiveNamedStreams(HANDLE original, HANDLE staging)
{
    using namespace MutationStreamsDetail;
    DWORD flags = 0;
    if (!GetVolumeInformationByHandleW(original, nullptr, 0, nullptr, nullptr,
        &flags, nullptr, 0))
        return GetLastError();
    if (!(flags & FILE_NAMED_STREAMS))
        return ERROR_SUCCESS;

    Inventory expected;
    DWORD error = Query(original, expected);
    if (error != ERROR_SUCCESS)
        return error;
    Inventory before;
    error = Query(staging, before);
    if (error != ERROR_SUCCESS)
        return error;
    if (!before.empty())
        return ERROR_ALREADY_EXISTS;
    if (expected.empty())
        return ERROR_SUCCESS;

    FILETIME writeTime{};
    LARGE_INTEGER size{}, zero{};
    if (!GetFileTime(staging, nullptr, nullptr, &writeTime) ||
        !GetFileSizeEx(staging, &size) ||
        !SetFilePointerEx(original, zero, nullptr, FILE_BEGIN))
        return GetLastError();

    error = Copy(original, staging, expected);
    if (error != ERROR_SUCCESS)
        return error;
    Inventory sourceAfter, stagedAfter;
    error = Query(original, sourceAfter);
    if (error != ERROR_SUCCESS)
        return error;
    error = Query(staging, stagedAfter);
    if (error != ERROR_SUCCESS)
        return error;
    LARGE_INTEGER actualSize{};
    if (!GetFileSizeEx(staging, &actualSize))
        return GetLastError();
    if (sourceAfter != expected || stagedAfter != expected ||
        actualSize.QuadPart != size.QuadPart)
        return ERROR_INVALID_DATA;

    // ADS writes can change the file-wide write time. Keep the timestamp
    // of the encoded archive, then let the existing metadata step flush.
    return SetFileTime(staging, nullptr, nullptr, &writeTime) ?
        ERROR_SUCCESS : GetLastError();
}
} // namespace Salamander
