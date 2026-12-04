// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_original.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
using Salamander::ArchiveMutationOriginal;
using Salamander::ArchiveMutationStage;

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct Fixture
{
    fs::path Root;
    Fixture()
    {
        const auto parent = fs::temp_directory_path();
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-MutationParents-" +
                std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(i));
            if (fs::create_directory(candidate))
            {
                Root = candidate;
                return;
            }
        }
        throw std::runtime_error("cannot create private fixture");
    }
    ~Fixture()
    {
        std::error_code error;
        fs::remove_all(Root, error);
    }
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
};

struct DeleteAccess
{
    HANDLE Value;
    DWORD Error;
    explicit DeleteAccess(const fs::path& path)
        : Value(CreateFileW(path.c_str(), DELETE,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)),
          Error(Value == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS) {}
    ~DeleteAccess() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    DeleteAccess(const DeleteAccess&) = delete;
    DeleteAccess& operator=(const DeleteAccess&) = delete;
};

void CheckDirectory(const fs::path& path, bool pinned)
{
    DeleteAccess probe(path);
    if (pinned)
        Require(probe.Value == INVALID_HANDLE_VALUE && probe.Error == ERROR_SHARING_VIOLATION,
            "directory did not exclude an independent DELETE handle");
    else
        Require(probe.Value != INVALID_HANDLE_VALUE, "directory DELETE access not restored");
}
}

int main()
{
    try
    {
        Fixture fixture;
        const auto ancestor = fixture.Root / L"ancestor-\u4E2D";
        const auto parent = ancestor / L"parent-\u6587";
        fs::create_directories(parent);
        const auto target = parent / L"archive.7z";
        const auto fresh = parent / L"new.7z";
        {
            std::ofstream out(target, std::ios::binary);
            out << "original";
            out.close();
            Require(static_cast<bool>(out), "fixture write failed");
        }
        CheckDirectory(ancestor, false);
        CheckDirectory(parent, false);

        {
            DeleteAccess competing(ancestor);
            Require(competing.Value != INVALID_HANDLE_VALUE, "cannot obtain competing directory handle");
            ArchiveMutationOriginal original;
            ArchiveMutationStage stage;
            Require(original.Open(target.c_str()) == ERROR_SHARING_VIOLATION,
                "original accepted an unpinnable ancestor");
            Require(stage.CreateForTarget(fresh.c_str()) == ERROR_SHARING_VIOLATION,
                "stage accepted an unpinnable ancestor");
            Require(std::distance(fs::directory_iterator(parent), fs::directory_iterator{}) == 1,
                "failed parent pin created an object");
        }
        CheckDirectory(ancestor, false);
        CheckDirectory(parent, false);
        {
            ArchiveMutationOriginal original;
            Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
            CheckDirectory(ancestor, true);
            CheckDirectory(parent, true);
            {
                ArchiveMutationStage stage;
                Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage open failed");
                CheckDirectory(ancestor, true);
                CheckDirectory(parent, true);
                Require(stage.Close() == ERROR_SUCCESS, "stage cleanup failed");
            }
            CheckDirectory(ancestor, true);
            CheckDirectory(parent, true);
        }
        CheckDirectory(ancestor, false);
        CheckDirectory(parent, false);
        {
            ArchiveMutationStage stage;
            Require(stage.CreateForTarget(fresh.c_str()) == ERROR_SUCCESS, "new archive stage open failed");
            CheckDirectory(ancestor, true);
            CheckDirectory(parent, true);
            Require(stage.Close() == ERROR_SUCCESS, "new archive stage cleanup failed");
            CheckDirectory(ancestor, false);
            CheckDirectory(parent, false);
        }
        std::ifstream in(target, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Require(!in.bad() && bytes == "original", "original bytes changed");
        Require(std::distance(fs::directory_iterator(parent), fs::directory_iterator{}) == 1,
            "unexpected final inventory");
        std::puts("PASS: archive mutation parent-chain pins, competing handles, and cleanup.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
