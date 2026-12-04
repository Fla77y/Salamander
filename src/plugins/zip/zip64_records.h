// SPDX-FileCopyrightText: 2023, 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <string_view>
#include <type_traits>

#pragma pack(push, 1)
typedef struct
{
    unsigned __int32 Signature; // 0x06064b50
    unsigned __int64 Size;      // size of zip64 end of central
    // directory record, excluding Signature and Size,
    // possibly including CZip64EOCentrDirRecordVer2
    unsigned __int16 Version;          // version made by
    unsigned __int16 VersionExtr;      // version needed to extract
    unsigned __int32 DiskNum;          // number of this disk
    unsigned __int32 StartDisk;        // number of the disk with the
                               // start of the central directory
    unsigned __int64 DiskTotalEntries; // total number of entries in the
                               // central directory on this disk
    unsigned __int64 TotalEntries;     // total number of entries in the
                               // central directory
    unsigned __int64 CentrDirSize;     // size of the central directory
    unsigned __int64 CentrDirOffs;     // offset of start of central
    // directory with respect to
    // the starting disk number
    // [variable size] zip64 extensible data sector
} CZip64EOCentrDirRecord;

typedef struct // May immediatelly follow (actually be included in) CZip64EOCentrDirRecord
{
    unsigned __int16 Method;     // compression method
    unsigned __int64 CompSize;   // compressed size
    unsigned __int64 Size;       // uncompressed size
    unsigned __int16 AlgID;      // Encryption algorithm ID - see ALGID_xxx
    unsigned __int16 BitLen;     // Encryption key length
    unsigned __int16 Flags;      // Encryption flags - see SEH_FLAG_xxx
    unsigned __int16 HashID;     // Hash algorithm identifier
    unsigned __int16 HashLength; // Length of hash data
    //  __UINT8  HashData[0]; // Hash data
} CZip64EOCentrDirRecordVer2;

typedef struct
{
    unsigned __int32 Signature;      // 0x07064b50
    unsigned __int32 Zip64StartDisk; // number of the disk with the
                             // start of the zip64 end of
                             // central directory
    unsigned __int64 Zip64Offset;    // relative offset of the zip64
                             // end of central directory record
    unsigned __int32 TotalDisks;     // total number of disks
} CZip64EOCentrDirLocator;
#pragma pack(pop)

#define SIG_ZIP64EOCENTRDIR 0x06064b50

static_assert(sizeof(CZip64EOCentrDirRecord) == 56);
static_assert(sizeof(CZip64EOCentrDirRecordVer2) == 28);
static_assert(sizeof(CZip64EOCentrDirLocator) == 20);

namespace Zip64
{
enum class EndRecordResult
{
    Complete,
    Invalid,
    ReadFailed,
    UnsupportedDirectoryEncoding
};

// The typed reader must fill the entire record or return false.
template <class Reader>
EndRecordResult ReadEndRecord(Reader&& read, unsigned __int64 available, CZip64EOCentrDirRecord& record)
{
    if (available < sizeof(record))
        return EndRecordResult::Invalid;
    if (!read(record))
        return EndRecordResult::ReadFailed;
    constexpr unsigned prefixSize = sizeof(record.Signature) + sizeof(record.Size);
    constexpr unsigned fixedSize = sizeof(record) - prefixSize;
    if (record.Signature != SIG_ZIP64EOCENTRDIR || record.Size < fixedSize ||
        record.Size > available - prefixSize)
        return EndRecordResult::Invalid;

    // Keep the existing check for unsupported compressed or encrypted directories.
    CZip64EOCentrDirRecordVer2 extension;
    if (record.Size >= fixedSize + sizeof(extension))
    {
        if (!read(extension))
            return EndRecordResult::ReadFailed;
        if (extension.Method != 0 || extension.AlgID != 0)
            return EndRecordResult::UnsupportedDirectoryEncoding;
    }
    return EndRecordResult::Complete;
}

struct MemberFields
{
    unsigned __int64 UnpackedSize;
    unsigned __int64 PackedSize;
    unsigned __int64 HeaderOffset;
    unsigned __int32 StartDisk;
};

// APPNOTE 4.5.3: fields appear in order only when the corresponding
// central-directory field is saturated. Publish all resolved values together.
inline bool ResolveMemberFields(std::string_view extra, unsigned __int64 prefixSize, MemberFields& member)
{
    constexpr unsigned sizeMarker = 0xFFFFFFFF;
    constexpr unsigned diskMarker = 0xFFFF;
    constexpr unsigned zip64Tag = 0x0001;
    auto resolved = member;
    if (member.UnpackedSize == sizeMarker || member.PackedSize == sizeMarker ||
        member.HeaderOffset == sizeMarker || member.StartDisk == diskMarker)
    {
        const auto readWord = [](const char* bytes) {
            return static_cast<unsigned char>(bytes[0]) |
                   (static_cast<unsigned char>(bytes[1]) << 8);
        };
        bool found = false;
        while (extra.size() >= 4)
        {
            const unsigned tag = readWord(extra.data());
            const unsigned length = readWord(extra.data() + 2);
            extra.remove_prefix(4);
            if (length > extra.size())
                return false;
            if (tag == zip64Tag)
            {
                extra = extra.substr(0, length);
                found = true;
                break;
            }
            extra.remove_prefix(length);
        }
        if (!found)
            return false;

        const auto resolve = [&extra](auto& value, unsigned marker) {
            if (value != marker)
                return true;
            if (extra.size() < sizeof(value))
                return false;
            using Value = std::remove_reference_t<decltype(value)>;
            value = 0;
            for (unsigned index = 0; index < sizeof(Value); ++index)
                value |= static_cast<Value>(static_cast<unsigned char>(extra[index])) << (8 * index);
            extra.remove_prefix(sizeof(Value));
            return true;
        };
        if (!resolve(resolved.UnpackedSize, sizeMarker) || !resolve(resolved.PackedSize, sizeMarker) ||
            !resolve(resolved.HeaderOffset, sizeMarker) || !resolve(resolved.StartDisk, diskMarker))
            return false;
    }

    if (resolved.HeaderOffset > ~0ULL - prefixSize)
        return false;
    resolved.HeaderOffset += prefixSize;
    member = resolved;
    return true;
}
} // namespace Zip64
