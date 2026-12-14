// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../plugins/shared/spl_unicode.h"
#include "utf16_disk_path.h"
#include <algorithm>
#include <cstddef>
#include <map>
#include <new>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace Salamander
{
// The snapshot owns all strings and metadata. No plugin pointers or legacy
// CFileData name allocations survive the enumeration callback.
struct UnicodeArchiveMember
{
    std::wstring Path; // exact provider spelling, including stored separators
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

// Owned, operation-local extraction candidate. An implicit directory has
// no member record. A real member retains the exact expected path and metadata
// for validation on the SAME reopened archive handle used for extraction.
struct UnicodeArchiveExtractionEntry
{
    std::wstring RelativePath;
    bool IsDirectory = false;
    bool HasMember = false;
    UnicodeArchiveMember Member;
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
                const auto slash = path.find_last_of(L"/\\");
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

    // Build the complete selection before any output is opened. Paths are
    // relative to the CURRENT directory, not the archive root. The caller
    // must supply rows from this snapshot and invalidate them on replacement.
    // This is lexical preflight, not authorization to overwrite or follow
    // filesystem links. The eventual writer must still check target identity,
    // reparse points, collisions with existing objects and overwrite policy.
    DWORD BuildExtractionPlan(std::size_t directory,
                              const std::vector<UnicodeArchivePanelRow>& selected,
                              const std::wstring& targetDirectory,
                              std::vector<UnicodeArchiveExtractionEntry>& plan) const
    {
        plan.clear();
        if (directory >= directories_.size() || selected.empty())
            return ERROR_INVALID_PARAMETER;

        try
        {
            Utf16DiskPath root;
            Utf16PathError pathError;
            if (!Utf16DiskPath::TryCreateAbsolute(
                    std::u16string(targetDirectory.begin(), targetDirectory.end()), root, pathError))
                return pathError == Utf16PathError::PathTooLong ? ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME;

            const auto& node = directories_[directory];
            std::vector<UnicodeArchiveExtractionEntry> candidate;
            std::map<std::wstring, bool, DestinationNameLess> destinations;

            struct Pending
            {
                bool IsDirectory;
                std::size_t Index;
                std::wstring RelativePath;
            };
            std::vector<Pending> pending;

            // Check every supplied row against its owning directory and
            // original name. Parent and ExitArchive are navigation only.
            for (auto it = selected.rbegin(); it != selected.rend(); ++it)
            {
                const auto& row = *it;
                if (row.OwnerDirectory != directory)
                    return ERROR_INVALID_DATA;

                if (row.Kind == UnicodeArchiveRowKind::Directory)
                {
                    const auto child = node.Children.find(row.Name);
                    if (child == node.Children.end() || child->second != row.Index)
                        return ERROR_INVALID_DATA;
                    pending.push_back({true, row.Index, row.Name});
                }
                else if (row.Kind == UnicodeArchiveRowKind::File)
                {
                    if (row.Index >= members_.size() ||
                        std::find(node.Files.begin(), node.Files.end(), row.Index) == node.Files.end())
                        return ERROR_INVALID_DATA;
                    const auto& path = members_[row.Index].Path;
                    const auto slash = path.find_last_of(L"/\\");
                    if (path.substr(slash == std::wstring::npos ? 0 : slash + 1) != row.Name)
                        return ERROR_INVALID_DATA;
                    pending.push_back({false, row.Index, row.Name});
                }
                else
                    return ERROR_INVALID_PARAMETER;
            }

            // Iterative traversal avoids recursion proportional to the
            // depth of untrusted archive paths. Directories precede children;
            // the writer must apply directory metadata after descendants.
            while (!pending.empty())
            {
                Pending item = std::move(pending.back());
                pending.pop_back();

                std::u16string fullPath(root.Value());
                if (fullPath.back() != u'\\')
                    fullPath += u'\\';
                fullPath.append(item.RelativePath.begin(), item.RelativePath.end());
                Utf16DiskPath checked;
                if (!Utf16DiskPath::TryCreateAbsolute(fullPath, checked, pathError))
                    return pathError == Utf16PathError::PathTooLong ||
                           pathError == Utf16PathError::ComponentTooLong ?
                               ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME;

                // Windows destinations can be case-insensitive even when
                // the source archive is ordinal. Refuse ambiguous output
                // names, duplicate selections and file/directory conflicts.
                if (!destinations.emplace(item.RelativePath, item.IsDirectory).second)
                    return ERROR_ALREADY_EXISTS;

                UnicodeArchiveExtractionEntry entry;
                entry.RelativePath = item.RelativePath;
                entry.IsDirectory = item.IsDirectory;
                if (item.IsDirectory)
                {
                    const auto& child = directories_[item.Index];
                    // Distinct explicit records cannot be collapsed into
                    // one directory metadata operation without a policy.
                    if (child.ExplicitMembers.size() > 1)
                        return ERROR_ALREADY_EXISTS;
                    if (!child.ExplicitMembers.empty())
                    {
                        entry.Member = members_[child.ExplicitMembers.front()];
                        entry.HasMember = true;
                    }

                    for (auto it = child.Files.rbegin(); it != child.Files.rend(); ++it)
                    {
                        const auto& path = members_[*it].Path;
                        const auto slash = path.find_last_of(L"/\\");
                        pending.push_back({false, *it, item.RelativePath + L'\\' +
                                           path.substr(slash == std::wstring::npos ? 0 : slash + 1)});
                    }
                    for (auto it = child.Children.rbegin(); it != child.Children.rend(); ++it)
                        pending.push_back({true, it->second, item.RelativePath + L'\\' + it->first});
                }
                else
                {
                    entry.Member = members_[item.Index];
                    entry.HasMember = true;
                }

                if (entry.HasMember)
                {
                    const auto& metadata = entry.Member.Metadata;
                    if ((metadata.IsDirectory != FALSE) != entry.IsDirectory || metadata.IsAnti)
                        return ERROR_INVALID_DATA;
                    // Do not materialize reparse points or archived POSIX
                    // symbolic links as ordinary output files/directories.
                    if (metadata.AttributesDefined &&
                        ((metadata.Attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
                         ((metadata.Attributes & 0x8000u) != 0 &&
                          ((metadata.Attributes >> 16) & 0170000u) == 0120000u)))
                        return ERROR_NOT_SUPPORTED;
                }
                candidate.push_back(std::move(entry));
            }

            plan.swap(candidate);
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
        return LoadWithEnumerator(archivePath, listing.ListMembersW);
    }

    // Both listing contracts build the same owned tree, atomically. The
    // caller may wrap the enumerator to collect associated native row data;
    // no second archive opening is needed to bind identity to metadata.
    template<class Enumerator>
    DWORD LoadWithEnumerator(const WCHAR* archivePath, Enumerator&& enumerate)
    {
        Clear();
        if (!archivePath || !*archivePath)
            return ERROR_INVALID_PARAMETER;
        try
        {
            UnicodeArchiveSnapshot candidate;
            candidate.archivePath_ = archivePath;
            candidate.directories_.emplace_back();
            SinkContext context{&candidate, ERROR_SUCCESS};
            SetLastError(ERROR_SUCCESS);
            const BOOL complete = enumerate(candidate.archivePath_.c_str(), Collect, &context);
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
    struct DestinationNameLess
    {
        bool operator()(const std::wstring& a, const std::wstring& b) const
        {
            const int result = CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE);
            if (result == 0)
                throw ERROR_INVALID_DATA;
            return result == CSTR_LESS_THAN;
        }
    };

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

        // ZIP stores '/' separators and may end explicit directory names
        // with a separator. Interpret these only for the panel tree; retain
        // the original provider spelling for extraction and mutation checks.
        std::wstring_view panelPath(member.Path);
        if (item->IsDirectory && (panelPath.back() == L'/' || panelPath.back() == L'\\'))
            panelPath.remove_suffix(1);

        for (;;)
        {
            const std::size_t end = panelPath.find_first_of(L"/\\", start);
            const bool last = end == std::wstring_view::npos;
            const std::wstring name(panelPath.substr(start, last ? end : end - start));
            // Reject absolute, empty, dot and traversal components, including
            // repeated separators. Only one explicit directory marker above
            // may be ignored. Other filesystem restrictions remain checked
            // at extraction time without rewriting the stored member name.
            if (name.empty() || name == L"." || name == L"..")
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
