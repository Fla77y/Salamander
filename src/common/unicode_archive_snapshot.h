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

// A row is owned by a particular directory in a particular snapshot.
// The numeric index is a directory index for Parent/Directory and a member
// index for File. ExitArchive deliberately has no archive member identity.
enum class UnicodeArchiveRowKind { ExitArchive, Parent, Directory, File };

struct UnicodeArchivePanelRow
{
    UnicodeArchiveRowKind Kind;
    std::size_t OwnerDirectory;
    std::size_t Index;
    std::wstring Name;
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

    // Resolve a canonical relative archive path, using exact ordinal names.
    // The empty string denotes the root. No ACP conversion, case folding,
    // implicit normalization or best-effort shorter-path fallback.
    DWORD FindDirectory(const std::wstring& path, std::size_t& directory) const
    {
        directory = 0;
        if (directories_.empty())
            return ERROR_INVALID_STATE;
        try
        {
            std::size_t current = 0;
            std::size_t start = 0;
            while (start < path.size())
            {
                const auto end = path.find(L'\\', start);
                const auto component = path.substr(start, end == std::wstring::npos ? end : end - start);
                const auto found = directories_[current].Children.find(component);
                if (found == directories_[current].Children.end())
                    return ERROR_PATH_NOT_FOUND;
                current = found->second;
                if (end == std::wstring::npos)
                    break;
                start = end + 1;
                if (start == path.size())
                    return ERROR_INVALID_NAME;
            }
            directory = current;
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

    // Reconstruct the exact relative path from an existing directory index.
    // Outputs are committed only after all allocations have succeeded.
    DWORD GetDirectoryPath(std::size_t directory, std::wstring& path) const
    {
        path.clear();
        if (directory >= directories_.size())
            return ERROR_INVALID_PARAMETER;
        try
        {
            std::vector<std::size_t> ancestors;
            for (std::size_t current = directory; current != 0; current = directories_[current].Parent)
                ancestors.push_back(current);
            std::wstring candidate;
            for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it)
            {
                if (!candidate.empty())
                    candidate += L'\\';
                candidate += directories_[*it].Name;
            }
            path.swap(candidate);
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

    // Prepare independent rows for the host panel. No CFileData/ANSI alias
    // is manufactured. Duplicate file records retain their separate member
    // indices. Implicit directories are not assigned fabricated member IDs.
    // The caller must invalidate all rows when replacing the snapshot.
    DWORD BuildPanelRows(std::size_t directory, std::vector<UnicodeArchivePanelRow>& rows) const
    {
        rows.clear();
        if (directory >= directories_.size())
            return ERROR_INVALID_PARAMETER;
        try
        {
            const auto& node = directories_[directory];
            std::vector<UnicodeArchivePanelRow> candidate;
            candidate.push_back({directory == 0 ? UnicodeArchiveRowKind::ExitArchive : UnicodeArchiveRowKind::Parent,
                                 directory, node.Parent, L".."});
            for (const auto& child : node.Children)
                candidate.push_back({UnicodeArchiveRowKind::Directory, directory, child.second, child.first});
            for (const auto index : node.Files)
            {
                const auto& path = members_[index].Path;
                const auto slash = path.find_last_of(L'\\');
                candidate.push_back({UnicodeArchiveRowKind::File, directory, index,
                                     path.substr(slash == std::wstring::npos ? 0 : slash + 1)});
            }
            rows.swap(candidate);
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
