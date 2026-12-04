// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_publication.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
using Inventory = std::map<std::wstring, std::string>;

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
            auto candidate = parent / (L"OpenSal-MutationPublication-" +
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

struct ReadLock
{
    HANDLE Value;
    explicit ReadLock(const fs::path& path) : Value(CreateFileW(path.c_str(),
        GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr))
    {
        Require(Value != INVALID_HANDLE_VALUE, "cannot lock original");
    }
    ~ReadLock() { CloseHandle(Value); }
    ReadLock(const ReadLock&) = delete;
    ReadLock& operator=(const ReadLock&) = delete;
};

void Write(const fs::path& path, const std::string& bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    Require(static_cast<bool>(out), "fixture write failed");
}

Inventory ReadInventory(const fs::path& root)
{
    Inventory result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        Require(entry.is_regular_file(), "unexpected fixture object");
        std::ifstream in(entry.path(), std::ios::binary);
        Require(static_cast<bool>(in), "cannot read fixture object");
        const std::string bytes((std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        Require(!in.bad(), "fixture read failed");
        result.emplace(entry.path().filename().wstring(), bytes);
    }
    return result;
}
}

int main()
{
    try
    {
        Fixture fixture;
        const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
        const auto stage = fixture.Root / L"staging-\u4E2D\u6587.tmp";
        const auto guard = fixture.Root / L"guard.txt";
        const std::string original("old\0archive", 11);
        const std::string incoming("new\0archive!", 12);
        Write(target, original);
        Write(stage, incoming);
        Write(guard, "guard");
        const Inventory before = {
            {target.filename().wstring(), original},
            {stage.filename().wstring(), incoming},
            {guard.filename().wstring(), "guard"}
        };
        Require(ReadInventory(fixture.Root) == before, "invalid initial fixture inventory");

        // A newly created archive must never overwrite a target that appeared
        // after the initial existence check.
        Require(Salamander::PublishArchiveMutation(stage.c_str(), target.c_str(), false) != ERROR_SUCCESS,
            "new archive unexpectedly replaced an existing destination");
        Require(ReadInventory(fixture.Root) == before, "new archive collision changed files");

        // The real destination does not share DELETE access. An unsuccessful
        // publication must not remove either complete file.
        {
            ReadLock lock(target);
            Require(Salamander::PublishArchiveMutation(stage.c_str(), target.c_str(), true) != ERROR_SUCCESS,
                "locked archive unexpectedly replaced");
        }
        Require(ReadInventory(fixture.Root) == before, "locked destination changed files");

        const auto missing = fixture.Root / L"missing.tmp";
        Require(Salamander::PublishArchiveMutation(missing.c_str(), target.c_str(), true) != ERROR_SUCCESS,
            "missing stage unexpectedly published");
        Require(ReadInventory(fixture.Root) == before, "missing stage changed original");

        Require(Salamander::PublishArchiveMutation(stage.c_str(), target.c_str(), true) == ERROR_SUCCESS,
            "replacement failed after lock released");
        const Inventory replaced = {
            {target.filename().wstring(), incoming},
            {guard.filename().wstring(), "guard"}
        };
        Require(ReadInventory(fixture.Root) == replaced, "replacement inventory or bytes differ");

        const auto fresh = fixture.Root / L"new-\u4E2D.7z";
        Write(stage, original);
        Require(Salamander::PublishArchiveMutation(stage.c_str(), fresh.c_str(), false) == ERROR_SUCCESS,
            "new archive publication failed");
        auto expected = replaced;
        expected.emplace(fresh.filename().wstring(), original);
        Require(ReadInventory(fixture.Root) == expected, "new archive inventory or bytes differ");

        std::puts("PASS: archive mutation publication, collision, locked target, missing stage and exact Unicode inventories.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
