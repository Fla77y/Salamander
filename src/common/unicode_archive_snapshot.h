// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../plugins/shared/spl_unicode.h"
#include <cstddef>
#include <map>
#include <new>
#include <string>
#include <vector>
#include <utility>

namespace Salamander
{
// The snapshot owns all strings and metadata. No plugin pointers or legacy
// CFileData name allocations survive the enumeration callback.
struct UnicodeArchiveMember
{
    std::wstring Path;
    SalamanderSdk::UnicodeArchiveMemberV1 Metadata{}; // Metadata.Path is always null
};

struct UnicodeArchiveDirectory
{
    std::size_t Parent = 0; // root is 0 and is its own parent
    std::wstring Name;
    // Exact ordinal names, NOT ACP aliases or case-folded identities.
    std::map<std::wstring, std::size_t> Children;
    // Preserve all records, including repeated exact names and explicit
    // directory records. An implicit directory has no explicit records.
    std::vector<std::size_t> Files;
    std::vector<std::size_t> ExplicitMembers;
};

// Read-only representation of a single successful enumeration. Member indices
// are valid only in this snapshot; never use them against a reopened archive
// without revalidating its identity. This is not a filesystem extraction plan.
class UnicodeArchiveSnapshot
{
public:
    void Clear()
    {
        archivePath_.clear();
        members_.clear();
        directories_.clear();
    }

    const std::wstring& ArchivePath() const { return archivePath_; }
    const std::vector<UnicodeArchiveMember>& Members() const { return members_; }
    const std::vector<UnicodeArchiveDirectory>& Directories() const { return directories_; }

    DWORD Load(const WCHAR* archivePath, const SalamanderSdk::UnicodeArchiveListingV1& listing)
    {
        Clear();
        if (!archivePath || !*archivePath || !listing.ListMembersW ||
            listing.Size != sizeof(listing) ||
            listing.Version != SalamanderSdk::UnicodeArchiveListingVersion1)
            return ERROR_INVALID_PARAMETER;

        try
        {
            UnicodeArchiveSnapshot candidate;
            candidate.archivePath_ = archivePath;
            candidate.directories_.emplace_back();
            SinkContext context{&candidate, ERROR_SUCCESS};
            SetLastError(ERROR_SUCCESS);
            const BOOL complete = listing.ListMembersW(candidate.archivePath_.c_str(), Collect, &context);
            const DWORD diagnostic = GetLastError();
            if (context.Error != ERROR_SUCCESS)
                return context.Error;
            if (!complete)
                return diagnostic != ERROR_SUCCESS ? diagnostic : ERROR_GEN_FAILURE;

            archivePath_.swap(candidate.archivePath_);
            members_.swap(candidate.members_);
            directories_.swap(candidate.directories_);
            return ERROR_SUCCESS;
        }
        catch (const std::bad_alloc&)
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            return ERROR_INVALID_DATA;
        }
    }

private:
    struct SinkContext
    {
        UnicodeArchiveSnapshot* Candidate;
        DWORD Error;
    };

    static BOOL WINAPI Collect(void* opaque, const SalamanderSdk::UnicodeArchiveMemberV1* item)
    {
        auto* context = static_cast<SinkContext*>(opaque);
        if (!context || context->Error != ERROR_SUCCESS)
            return FALSE;

        try
        {
            context->Error = context->Candidate->Append(item);
        }
        catch (const std::bad_alloc&)
        {
            context->Error = ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            context->Error = ERROR_INVALID_DATA;
        }
        return context->Error == ERROR_SUCCESS ? TRUE : FALSE;
    }

    std::size_t EnsureDirectory(std::size_t parent, const std::wstring& name)
    {
        const auto found = directories_[parent].Children.find(name);
        if (found != directories_[parent].Children.end())
            return found->second;

        const std::size_t index = directories_.size();
        UnicodeArchiveDirectory child;
        child.Parent = parent;
        child.Name = name;
        // The entire provisional snapshot is discarded if either allocation
        // throws. Access the parent by index after vector growth.
        directories_.push_back(std::move(child));
        directories_[parent].Children.emplace(name, index);
        return index;
    }

    DWORD Append(const SalamanderSdk::UnicodeArchiveMemberV1* item)
    {
        if (!item || item->Size != sizeof(*item) || !item->Path || !*item->Path ||
            static_cast<std::size_t>(item->Index) != members_.size())
            return ERROR_INVALID_DATA;

        UnicodeArchiveMember member;
        member.Path = item->Path;
        member.Metadata = *item;
        member.Metadata.Path = nullptr;
        const std::size_t memberIndex = members_.size();
        std::size_t parent = 0;
        std::size_t start = 0;

        for (;;)
        {
            const std::size_t end = member.Path.find(L'\\', start);
            const bool last = end == std::wstring::npos;
            const std::wstring name = member.Path.substr(start, last ? end : end - start);
            // Do not collapse absolute, empty, dot or traversal components.
            // A slash is not a literal Windows name component. Refuse an
            // unaddressable tree rather than silently changing the identity.
            // Other filesystem restrictions are checked at extraction time,
            // not by rewriting the original archive names here.
            if (name.empty() || name == L"." || name == L".." ||
                name.find(L'/') != std::wstring::npos)
                return ERROR_INVALID_NAME;

            if (!last || item->IsDirectory)
                parent = EnsureDirectory(parent, name);
            if (last)
                break;
            start = end + 1;
        }

        members_.push_back(std::move(member));
        if (item->IsDirectory)
            directories_[parent].ExplicitMembers.push_back(memberIndex);
        else
            directories_[parent].Files.push_back(memberIndex);
        return ERROR_SUCCESS;
    }

    std::wstring archivePath_;
    std::vector<UnicodeArchiveMember> members_;
    std::vector<UnicodeArchiveDirectory> directories_;
};
} // namespace Salamander
