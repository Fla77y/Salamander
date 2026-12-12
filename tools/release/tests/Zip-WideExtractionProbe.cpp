// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include <windows.h>
#include "../../../src/plugins/shared/spl_unicode.h"
#include "../../../src/plugins/shared/spl_zlib.h"
#include "../../../src/plugins/shared/spl_crypt.h"
#include "../../../src/common/dep/crypt/fileenc.h"
#include <map>
#include "../../../src/common/dep/zlib/zlib.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace SalamanderSdk;

namespace
{
void Require(bool value, const char* message)
{
    if (!value)
        throw std::runtime_error(message);
}

template<class T> T Symbol(HMODULE module, const char* name)
{
    const FARPROC raw = GetProcAddress(module, name);
    Require(raw != nullptr, name);
    T typed{};
    static_assert(sizeof(typed) == sizeof(raw));
    std::memcpy(&typed, &raw, sizeof(typed));
    return typed;
}

struct Module
{
    HMODULE Handle;
    explicit Module(const WCHAR* path) : Handle(LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS))
    {
        Require(Handle != nullptr, "LoadLibraryExW failed");
    }
    ~Module() { FreeLibrary(Handle); }
    Module(const Module&) = delete;
    Module& operator=(const Module&) = delete;
};

// Test-side adapter using the same bundled zlib C sources as the host.
// The actual host object and its progress dialog are not instantiated.
class Decoder final : public CSalamanderZLIBAbstract
{
    z_stream Stream{};
    bool Active = false;

public:
    ~Decoder() { if (Active) inflateEnd(&Stream); }
    int WINAPI DeflateInit(CSalZLIB*, int) override { return SAL_Z_STREAM_ERROR; }
    int WINAPI Deflate(CSalZLIB*, int) override { return SAL_Z_STREAM_ERROR; }
    int WINAPI DeflateEnd(CSalZLIB*) override { return SAL_Z_STREAM_ERROR; }
    int WINAPI InflateInit(CSalZLIB* s) override { return InflateInit2(s, 15); }
    int WINAPI InflateInit2(CSalZLIB* s, int bits) override
    {
        if (Active) return SAL_Z_STREAM_ERROR;
        Stream = {};
        *s = {};
        const int result = inflateInit2(&Stream, bits);
        Active = result == Z_OK;
        return result;
    }
    int WINAPI Inflate(CSalZLIB* s, int flush) override
    {
        if (!Active) return SAL_Z_STREAM_ERROR;
        Stream.next_in = s->next_in; Stream.avail_in = s->avail_in;
        Stream.next_out = s->next_out; Stream.avail_out = s->avail_out;
        const int result = inflate(&Stream, flush);
        s->next_in = Stream.next_in; s->avail_in = Stream.avail_in;
        s->next_out = Stream.next_out; s->avail_out = Stream.avail_out;
        s->total_in = static_cast<ULONG>(Stream.total_in);
        s->total_out = static_cast<ULONG>(Stream.total_out);
        return result;
    }
    int WINAPI InflateEnd(CSalZLIB*) override
    {
        if (!Active) return SAL_Z_STREAM_ERROR;
        Active = false;
        return inflateEnd(&Stream);
    }
    bool Idle() const { return !Active; }
};

class Crypt final : public CSalamanderCryptAbstract
{
    std::map<CSalAES*, fcrypt_ctx> Contexts;

public:
    int WINAPI AESInit(CSalAES* aes, int mode, LPCSTR pwd, size_t length, LPBYTE salt, LPWORD verifier) override
    {
        if (length > SAL_AES_MAX_PWD_LENGTH) return SAL_AES_ERR_PASSWORD_TOO_LONG;
        auto inserted = Contexts.try_emplace(aes);
        if (!inserted.second) return SAL_AES_ERR_BAD_MODE;
        const int result = fcrypt_init(mode, reinterpret_cast<const unsigned char*>(pwd),
            static_cast<unsigned>(length), salt, reinterpret_cast<unsigned char*>(verifier), &inserted.first->second);
        if (result != GOOD_RETURN) Contexts.erase(inserted.first);
        return result;
    }
    void WINAPI AESEncrypt(CSalAES* aes, LPVOID data, size_t length) override
    {
        fcrypt_encrypt(static_cast<unsigned char*>(data), static_cast<unsigned>(length), &Contexts.at(aes));
    }
    void WINAPI AESDecrypt(CSalAES* aes, LPVOID data, size_t length) override
    {
        fcrypt_decrypt(static_cast<unsigned char*>(data), static_cast<unsigned>(length), &Contexts.at(aes));
    }
    void WINAPI AESEnd(CSalAES* aes, LPBYTE mac, LPDWORD length) override
    {
        auto& context = Contexts.at(aes);
        const int size = fcrypt_end(mac, &context);
        if (length) *length = static_cast<DWORD>(size);
        SecureZeroMemory(&context, sizeof(context));
        Contexts.erase(aes);
    }
    // Not used by ZIP AES; these operations are not part of this test.
    void WINAPI SHA1Init(CSalSHA1*) override { std::abort(); }
    void WINAPI SHA1Update(CSalSHA1*, const LPBYTE, size_t) override { std::abort(); }
    void WINAPI SHA1Final(CSalSHA1*, BYTE[20]) override { std::abort(); }
    bool Idle() const { return Contexts.empty(); }
};

void U16(std::string& bytes, unsigned value)
{
    bytes.push_back(static_cast<char>(value & 255u));
    bytes.push_back(static_cast<char>((value >> 8) & 255u));
}
void U32(std::string& bytes, unsigned value)
{
    U16(bytes, value); U16(bytes, value >> 16);
}
struct Entry
{
    std::string Name, Packed, Plain;
    unsigned Method, Crc, Offset = 0;
};

unsigned Checksum(const std::string& s)
{
    return static_cast<unsigned>(crc32(0, reinterpret_cast<const Bytef*>(s.data()), static_cast<uInt>(s.size())));
}

std::string MakeZip(std::vector<Entry> entries, bool wrongLocal, bool wrongCrc)
{
    std::string bytes;
    for (auto& e : entries)
    {
        e.Offset = static_cast<unsigned>(bytes.size());
        e.Crc = Checksum(e.Plain);
        if (wrongCrc && e.Method == 8) e.Crc ^= 1u;
        U32(bytes, 0x04034b50); U16(bytes, 20); U16(bytes, 0x0800); U16(bytes, e.Method);
        U16(bytes, 0); U16(bytes, 0x5821); U32(bytes, e.Crc);
        U32(bytes, static_cast<unsigned>(e.Packed.size())); U32(bytes, static_cast<unsigned>(e.Plain.size()));
        U16(bytes, static_cast<unsigned>(e.Name.size())); U16(bytes, 0);
        std::string local = e.Name;
        if (wrongLocal && e.Method == 8) local[0] = 'x';
        bytes += local; bytes += e.Packed;
    }
    const auto central = static_cast<unsigned>(bytes.size());
    for (const auto& e : entries)
    {
        U32(bytes, 0x02014b50); U16(bytes, 20); U16(bytes, 20); U16(bytes, 0x0800); U16(bytes, e.Method);
        U16(bytes, 0); U16(bytes, 0x5821); U32(bytes, e.Crc);
        U32(bytes, static_cast<unsigned>(e.Packed.size())); U32(bytes, static_cast<unsigned>(e.Plain.size()));
        U16(bytes, static_cast<unsigned>(e.Name.size())); U16(bytes, 0); U16(bytes, 0);
        U16(bytes, 0); U16(bytes, 0); U32(bytes, FILE_ATTRIBUTE_ARCHIVE); U32(bytes, e.Offset);
        bytes += e.Name;
    }
    const auto centralSize = static_cast<unsigned>(bytes.size()) - central;
    U32(bytes, 0x06054b50); U16(bytes, 0); U16(bytes, 0);
    U16(bytes, static_cast<unsigned>(entries.size())); U16(bytes, static_cast<unsigned>(entries.size()));
    U32(bytes, centralSize); U32(bytes, central); U16(bytes, 0);
    return "unrelated-prefix:" + bytes;
}

struct Listing
{
    std::vector<UnicodeArchiveMemberV1> Rows;
    std::vector<std::wstring> Names;
    static BOOL WINAPI Collect(void* context, const UnicodeArchiveMemberV1* row)
    {
        auto& self = *static_cast<Listing*>(context);
        try
        {
            if (!row || row->Size != sizeof(*row) || !row->Path || row->Index != self.Rows.size()) return FALSE;
            self.Names.emplace_back(row->Path);
            self.Rows.push_back(*row);
            return TRUE;
        }
        catch (...) { return FALSE; }
    }
};

struct Output
{
    std::vector<std::string> Data;
    std::vector<unsigned> Completions;
    unsigned Writes = 0;
    bool Reject = false, RejectComplete = false, Cancel = false;
    explicit Output(std::size_t count) : Data(count), Completions(count) {}
    static HRESULT WINAPI Write(void* context, DWORD index, const void* data, DWORD size)
    {
        auto& self = *static_cast<Output*>(context);
        ++self.Writes;
        if (self.Reject) return E_ABORT;
        if (index >= self.Data.size() || self.Completions[index] || !data || !size) return E_FAIL;
        try { self.Data[index].append(static_cast<const char*>(data), size); }
        catch (...) { return E_OUTOFMEMORY; }
        return S_OK;
    }
    static HRESULT WINAPI Complete(void* context, DWORD index)
    {
        auto& self = *static_cast<Output*>(context);
        if (index >= self.Data.size() || self.Completions[index]) return E_FAIL;
        if (self.RejectComplete) return E_ABORT;
        ++self.Completions[index];
        return S_OK;
    }
    static BOOL Progress(void* context, int)
    {
        return !static_cast<Output*>(context)->Cancel;
    }
};

using Probe = DWORD (WINAPI*)(const WCHAR*, const UnicodeArchiveMemberV1*, DWORD,
    const UnicodeArchiveOutputV1*, CSalamanderZLIBAbstract*, BOOL (*)(void*, int), void*);

void Verify(const WCHAR* archivePath, UnicodeArchiveListingV1& listing, Probe probe)
{
    const std::string stored(100000, 'S');
    const unsigned char raw[] = {0x33,0x34,0x32,0x36,0x31,0x35,0x33,0xb7,0xb0,0x04,0x00};
    const std::vector<Entry> entries{
        {"\xe6\x9d\xb1\xe4\xba\xac.txt", stored, stored, 0, 0},
        {"e\xcc\x81-\xf0\x9f\x98\x80.txt", std::string(reinterpret_cast<const char*>(raw), sizeof(raw)), "123456789", 8, 0},
        {"empty.txt", "", "", 0, 0}
    };
    const std::wstring extended = L"\\\\?\\" + std::wstring(archivePath);
    const std::filesystem::path file(extended);
    Decoder decoder;
    auto writeZip = [&](bool wrongLocal, bool wrongCrc) {
        const auto bytes = MakeZip(entries, wrongLocal, wrongCrc);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.close();
        Require(static_cast<bool>(out), "fixture write");
        return bytes;
    };
    auto readListing = [&]() {
        Listing result;
        Require(listing.ListMembersW(archivePath, Listing::Collect, &result) != FALSE, "actual SPL listing");
        Require(result.Names == std::vector<std::wstring>{L"\u6771\u4eac.txt", L"e\u0301-\U0001f600.txt", L"empty.txt"}, "exact UTF-16 names");
        return result;
    };
    auto run = [&](Listing& listed, Output& output, std::vector<UnicodeArchiveMemberV1> rows, DWORD error) {
        const UnicodeArchiveOutputV1 sink{sizeof(UnicodeArchiveOutputV1), &output, Output::Write, Output::Complete};
        const DWORD actual = probe(archivePath, rows.data(), static_cast<DWORD>(rows.size()), &sink, &decoder, Output::Progress, &output);
        if (actual != error) std::fprintf(stderr, "Expected Win32 %lu; got %lu\n", error, actual);
        Require(actual == error, "actual extraction result");
        Require(decoder.Idle(), "decoder released");
        (void)listed;
    };
    auto unchanged = [&](const std::string& original) {
        std::ifstream in(file, std::ios::binary);
        Require(static_cast<bool>(in), "source reopen");
        const std::string after((std::istreambuf_iterator<char>(in)), {});
        Require(after == original, "archive bytes unchanged");
    };
    auto prepareRows = [](Listing& listed) {
        for (std::size_t i = 0; i < listed.Rows.size(); ++i) listed.Rows[i].Path = listed.Names[i].c_str();
    };
    const auto original = writeZip(false, false);
    auto listed = readListing(); prepareRows(listed);
    Output good(3);
    auto reverse = listed.Rows; std::swap(reverse[0], reverse[2]);
    run(listed, good, reverse, ERROR_SUCCESS);
    Require(good.Data[0] == stored && good.Data[1] == "123456789" && good.Data[2].empty() &&
            good.Completions == std::vector<unsigned>{1,1,1} && good.Writes >= 5, "exact stored/deflate/empty output and completion");
    Output stale(3); auto staleRows = listed.Rows; staleRows[1].Path = L"other.txt";
    run(listed, stale, staleRows, ERROR_INVALID_DATA);
    Require(stale.Writes == 0, "stale name refused before output");
    Output duplicate(3); auto duplicateRows = listed.Rows; duplicateRows[2] = duplicateRows[0];
    run(listed, duplicate, duplicateRows, ERROR_INVALID_DATA);
    Require(duplicate.Writes == 0, "duplicate selection refused before output");
    Output rejected(3); rejected.Reject = true;
    run(listed, rejected, listed.Rows, ERROR_CANCELLED);
    Require(rejected.Completions == std::vector<unsigned>{0,0,0}, "sink rejection prevents completion");
    Output cancelled(3); cancelled.Cancel = true;
    run(listed, cancelled, listed.Rows, ERROR_CANCELLED);
    Require(cancelled.Writes == 0, "cancel before output");
    Output completion(3); completion.RejectComplete = true;
    run(listed, completion, {listed.Rows[1]}, ERROR_CANCELLED);
    Require(completion.Completions == std::vector<unsigned>{0,0,0}, "completion rejection propagated");
    unchanged(original);
    const auto badLocal = writeZip(true, false);
    listed = readListing(); prepareRows(listed);
    Output invalid(3);
    run(listed, invalid, listed.Rows, ERROR_BAD_FORMAT);
    Require(invalid.Writes == 0, "local name mismatch blocks entire selection before output");
    unchanged(badLocal);
    const auto badCrc = writeZip(false, true);
    listed = readListing(); prepareRows(listed);
    Output crcFailure(3);
    run(listed, crcFailure, {listed.Rows[1]}, ERROR_CRC);
    Require(crcFailure.Completions == std::vector<unsigned>{0,0,0}, "CRC failure prevents completion");
    unchanged(badCrc);
    std::puts("PASS: actual ZIP SPL wide extraction: stored/deflate/empty, exact identity and bytes, preflight, CRC, sink failure, cancellation, unchanged archive.");
}

enum class ExtendedFault { None, DescriptorCrc, DescriptorTruncated, MissingExtra, ExtraSize };

void U64(std::string& bytes, unsigned long long value)
{
    U32(bytes, static_cast<unsigned>(value));
    U32(bytes, static_cast<unsigned>(value >> 32));
}

// Independent records, including local ZIP64 extra with a small payload.
// These fixtures do not use the plugin's layout parser to construct headers.
std::string ExtendedZip(bool wide, bool descriptor, bool signature, ExtendedFault fault)
{
    const std::string name = "\xe6\x9d\xb1\xe4\xba\xac.txt";
    const std::string plain = "123456789";
    const unsigned char raw[] = {0x33,0x34,0x32,0x36,0x31,0x35,0x33,0xb7,0xb0,0x04,0x00};
    const std::string packed(reinterpret_cast<const char*>(raw), sizeof(raw));
    const auto crc = Checksum(plain);
    const auto packedSize = static_cast<unsigned>(packed.size());
    const auto plainSize = static_cast<unsigned>(plain.size());
    const unsigned flags = descriptor ? 0x0808u : 0x0800u;
    const unsigned version = wide ? 45u : 20u;
    const unsigned marker = 0xffffffffu;
    std::string localExtra, centralExtra;
    if (wide)
    {
        if (fault != ExtendedFault::MissingExtra)
        {
            U16(localExtra, 1); U16(localExtra, 16);
            U64(localExtra, fault == ExtendedFault::ExtraSize ? 1u : descriptor ? 0u : plainSize);
            U64(localExtra, descriptor ? 0u : packedSize);
        }
        U16(centralExtra, 1); U16(centralExtra, 16);
        U64(centralExtra, plainSize); U64(centralExtra, packedSize);
    }
    std::string bytes;
    U32(bytes, 0x04034b50); U16(bytes, version); U16(bytes, flags); U16(bytes, 8);
    U16(bytes, 0); U16(bytes, 0x5821); U32(bytes, descriptor ? 0u : crc);
    U32(bytes, wide ? marker : descriptor ? 0u : packedSize);
    U32(bytes, wide ? marker : descriptor ? 0u : plainSize);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(localExtra.size()));
    bytes += name; bytes += localExtra; bytes += packed;
    if (descriptor)
    {
        if (signature) U32(bytes, 0x08074b50);
        U32(bytes, fault == ExtendedFault::DescriptorCrc ? crc ^ 1u : crc);
        if (wide) { U64(bytes, packedSize); U64(bytes, plainSize); }
        else { U32(bytes, packedSize); U32(bytes, plainSize); }
        if (fault == ExtendedFault::DescriptorTruncated) bytes.pop_back();
    }
    const auto central = static_cast<unsigned>(bytes.size());
    U32(bytes, 0x02014b50); U16(bytes, version); U16(bytes, version); U16(bytes, flags); U16(bytes, 8);
    U16(bytes, 0); U16(bytes, 0x5821); U32(bytes, crc);
    U32(bytes, wide ? marker : packedSize); U32(bytes, wide ? marker : plainSize);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(centralExtra.size())); U16(bytes, 0);
    U16(bytes, 0); U16(bytes, 0); U32(bytes, FILE_ATTRIBUTE_ARCHIVE); U32(bytes, 0);
    bytes += name; bytes += centralExtra;
    const auto centralSize = static_cast<unsigned>(bytes.size()) - central;
    U32(bytes, 0x06054b50); U16(bytes, 0); U16(bytes, 0); U16(bytes, 1); U16(bytes, 1);
    U32(bytes, centralSize); U32(bytes, central); U16(bytes, 0);
    return "unrelated-prefix:" + bytes;
}

void VerifyExtendedLayouts(const WCHAR* archivePath, UnicodeArchiveListingV1& listing, Probe probe)
{
    const std::filesystem::path file(L"\\\\?\\" + std::wstring(archivePath));
    Decoder decoder;
    auto run = [&](bool wide, bool descriptor, bool signature, ExtendedFault fault) {
        const auto original = ExtendedZip(wide, descriptor, signature, fault);
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(original.data(), static_cast<std::streamsize>(original.size()));
            out.close();
            Require(static_cast<bool>(out), "extended fixture write");
        }
        Listing listed;
        Require(listing.ListMembersW(archivePath, Listing::Collect, &listed) != FALSE &&
                listed.Rows.size() == 1 && listed.Names == std::vector<std::wstring>{L"\u6771\u4eac.txt"},
                "extended layout exact listed identity");
        listed.Rows[0].Path = listed.Names[0].c_str();
        Output output(1);
        const UnicodeArchiveOutputV1 sink{sizeof(UnicodeArchiveOutputV1), &output, Output::Write, Output::Complete};
        const DWORD actual = probe(archivePath, listed.Rows.data(), 1, &sink, &decoder, Output::Progress, &output);
        const DWORD expected = fault == ExtendedFault::None ? ERROR_SUCCESS : ERROR_BAD_FORMAT;
        if (actual != expected)
            std::fprintf(stderr, "Extended layout wide=%d descriptor=%d signature=%d fault=%d: expected %lu got %lu\n",
                         static_cast<int>(wide), static_cast<int>(descriptor), static_cast<int>(signature),
                         static_cast<int>(fault), expected, actual);
        Require(actual == expected && decoder.Idle(), "extended layout result and decoder release");
        if (fault == ExtendedFault::None)
            Require(output.Data[0] == "123456789" && output.Completions[0] == 1, "extended layout exact output");
        else
            Require(output.Writes == 0 && output.Completions[0] == 0, "extended layout rejected before output");
        std::ifstream in(file, std::ios::binary);
        Require(static_cast<bool>(in), "extended source reopen");
        const std::string after((std::istreambuf_iterator<char>(in)), {});
        Require(after == original, "extended source unchanged");
    };
    for (const bool wide : {false, true})
        for (const bool signature : {false, true})
        {
            run(wide, true, signature, ExtendedFault::None);
            run(wide, true, signature, ExtendedFault::DescriptorCrc);
            run(wide, true, signature, ExtendedFault::DescriptorTruncated);
        }
    run(true, false, false, ExtendedFault::None);
    run(true, false, false, ExtendedFault::MissingExtra);
    run(true, false, false, ExtendedFault::ExtraSize);
    run(true, true, true, ExtendedFault::MissingExtra);
    run(true, true, true, ExtendedFault::ExtraSize);
    std::puts("PASS: actual ZIP SPL signed/unsigned 32/64-bit descriptors and ZIP64 local sizes, malformed layouts rejected before output.");
}

enum class TraditionalFault { None, Header, Payload, ShortHeader, StrongFlag };

std::string TraditionalZip(bool descriptor, TraditionalFault fault)
{
    const std::string name = "\xe6\x9d\xb1\xe4\xba\xac.txt";
    const std::string plain = "123456789";
    const unsigned char stored[] = {0x19,0x57,0x4e,0x4d,0x8e,0xbd,0x97,0x73,0x4c,0x7d,0x10,0x62,
                                    0x64,0x36,0x89,0x8a,0xa0,0x40,0xb1,0x74,0x65};
    const unsigned char deflated[] = {0x19,0x57,0x4e,0x4d,0x8e,0xbd,0x97,0x73,0x4c,0x7d,0x10,0xbb,
                                      0x92,0xc9,0x62,0x3d,0x71,0xff,0x2d,0x9a,0x1e,0xab,0x35};
    std::string packed = descriptor ? std::string(reinterpret_cast<const char*>(deflated), sizeof(deflated)) :
                                      std::string(reinterpret_cast<const char*>(stored), sizeof(stored));
    if (fault == TraditionalFault::Header) packed[11] ^= 1;
    if (fault == TraditionalFault::Payload) packed.back() ^= 1;
    if (fault == TraditionalFault::ShortHeader) packed.resize(11);
    const auto crc = Checksum(plain);
    const auto size = static_cast<unsigned>(packed.size());
    const unsigned flags = (descriptor ? 0x0809u : 0x0801u) | (fault == TraditionalFault::StrongFlag ? 0x40u : 0u);
    const unsigned method = descriptor ? 8u : 0u;
    std::string bytes;
    U32(bytes, 0x04034b50); U16(bytes, 20); U16(bytes, flags); U16(bytes, method);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, descriptor ? 0u : crc);
    U32(bytes, descriptor ? 0u : size); U32(bytes, descriptor ? 0u : 9u);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, 0);
    bytes += name; bytes += packed;
    if (descriptor)
    {
        U32(bytes, 0x08074b50); U32(bytes, crc); U32(bytes, size); U32(bytes, 9);
    }
    const auto central = static_cast<unsigned>(bytes.size());
    U32(bytes, 0x02014b50); U16(bytes, 20); U16(bytes, 20); U16(bytes, flags); U16(bytes, method);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, crc); U32(bytes, size); U32(bytes, 9);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, 0); U16(bytes, 0);
    U16(bytes, 0); U16(bytes, 0); U32(bytes, FILE_ATTRIBUTE_ARCHIVE); U32(bytes, 0);
    bytes += name;
    const auto centralSize = static_cast<unsigned>(bytes.size()) - central;
    U32(bytes, 0x06054b50); U16(bytes, 0); U16(bytes, 0); U16(bytes, 1); U16(bytes, 1);
    U32(bytes, centralSize); U32(bytes, central); U16(bytes, 0);
    return "unrelated-prefix:" + bytes;
}

using PasswordProbe = DWORD (WINAPI*)(const WCHAR*, const UnicodeArchiveMemberV1*, DWORD,
    const UnicodeArchiveOutputV1*, CSalamanderZLIBAbstract*, BOOL (*)(void*, int), void*, const char*, DWORD);

void VerifyTraditionalEncryption(const WCHAR* archivePath, UnicodeArchiveListingV1& listing, PasswordProbe probe)
{
    const std::filesystem::path file(L"\\\\?\\" + std::wstring(archivePath));
    Decoder decoder;
    auto run = [&](bool descriptor, TraditionalFault fault, const char* password, DWORD expected) {
        const auto original = TraditionalZip(descriptor, fault);
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(original.data(), static_cast<std::streamsize>(original.size()));
            out.close();
            Require(static_cast<bool>(out), "encrypted fixture write");
        }
        Listing listed;
        Require(listing.ListMembersW(archivePath, Listing::Collect, &listed) != FALSE &&
                listed.Rows.size() == 1 && listed.Names == std::vector<std::wstring>{L"\u6771\u4eac.txt"} &&
                listed.Rows[0].IsEncrypted, "encrypted exact listed identity");
        listed.Rows[0].Path = listed.Names[0].c_str();
        Output output(1);
        const UnicodeArchiveOutputV1 sink{sizeof(UnicodeArchiveOutputV1), &output, Output::Write, Output::Complete};
        const DWORD length = password ? static_cast<DWORD>(std::strlen(password)) : 0;
        const DWORD actual = probe(archivePath, listed.Rows.data(), 1, &sink, &decoder, Output::Progress, &output, password, length);
        if (actual != expected)
            std::fprintf(stderr, "Traditional layout descriptor=%d fault=%d: expected %lu got %lu\n",
                         static_cast<int>(descriptor), static_cast<int>(fault), expected, actual);
        Require(actual == expected && decoder.Idle(), "traditional encryption result and decoder release");
        if (expected == ERROR_SUCCESS)
            Require(output.Data[0] == "123456789" && output.Completions[0] == 1, "encrypted exact output");
        else
        {
            Require(output.Completions[0] == 0, "encrypted failure never completes");
            if (expected != ERROR_CRC)
                Require(output.Writes == 0, "encrypted preflight failure before output");
        }
        std::ifstream in(file, std::ios::binary);
        Require(static_cast<bool>(in), "encrypted source reopen");
        const std::string after((std::istreambuf_iterator<char>(in)), {});
        Require(after == original, "encrypted source unchanged");
    };
    for (const bool descriptor : {false, true})
    {
        run(descriptor, TraditionalFault::None, "fixture-password", ERROR_SUCCESS);
        run(descriptor, TraditionalFault::None, nullptr, ERROR_INVALID_PASSWORD);
        run(descriptor, TraditionalFault::Header, "fixture-password", ERROR_INVALID_PASSWORD);
        run(descriptor, TraditionalFault::ShortHeader, "fixture-password", ERROR_BAD_FORMAT);
        run(descriptor, TraditionalFault::StrongFlag, "fixture-password", ERROR_NOT_SUPPORTED);
    }
    run(false, TraditionalFault::None, "wrong", ERROR_INVALID_PASSWORD);
    run(false, TraditionalFault::Payload, "fixture-password", ERROR_CRC);
    std::puts("PASS: actual ZIP SPL ZipCrypto stored/deflate, password and header checks, CRC, exact bytes and unchanged archive.");
}
enum class AesFault { None, Verifier, Mac, Crc, ExtraMismatch, MissingExtra, Short, Ae2Crc };

std::string HexBytes(const char* hex)
{
    std::string bytes;
    const auto digit = [](char c) -> unsigned {
        return static_cast<unsigned>(c <= '9' ? c - '0' : c - 'a' + 10);
    };
    for (; *hex; hex += 2)
        bytes.push_back(static_cast<char>((digit(hex[0]) << 4) | digit(hex[1])));
    return bytes;
}

std::string AesZip(unsigned strength, unsigned version, unsigned method, AesFault fault)
{
    // Independent Python PBKDF2-HMAC-SHA1/AES-CTR/HMAC-SHA1 vectors.
    static const char* vectors[3][2] = {
        {"0001020304050607375bbe18fef9cfa1ec157ee31c29300429af919ffb",
         "0001020304050607375bbc1efffbcba2e89af7e002938a30ac34d43143a304"},
        {"000102030405060708090a0bd5e90c612db6989f6989eb106606255014d2856ddd",
         "000102030405060708090a0bd5e90e672cb49c9c6d066230e2da2a3ba1644a6750a5c7"},
        {"000102030405060708090a0b0c0d0e0f19647fc846c1a894b2a86b19efba83ade1b40c4ed2",
         "000102030405060708090a0b0c0d0e0f19647dce47c3ac97b627e2ef44a902abf3689fd11d408b"}
    };
    auto packed = HexBytes(vectors[strength - 1][method == 8 ? 1 : 0]);
    if (fault == AesFault::Verifier) packed[4u * strength + 4u] ^= 1;
    if (fault == AesFault::Mac) packed.back() ^= 1;
    if (fault == AesFault::Short) packed.resize(4);
    unsigned crc = version == 1 || fault == AesFault::Ae2Crc ? Checksum("123456789") : 0;
    if (fault == AesFault::Crc) crc ^= 1;
    const std::string name = "\xe6\x9d\xb1\xe4\xba\xac.txt";
    std::string extra;
    U16(extra, 0x9901); U16(extra, 7); U16(extra, version);
    extra += "AE"; extra.push_back(static_cast<char>(strength)); U16(extra, method);
    std::string localExtra = extra;
    if (fault == AesFault::ExtraMismatch) localExtra[8] = strength == 1 ? 2 : 1;
    if (fault == AesFault::MissingExtra) localExtra.clear();
    const auto size = static_cast<unsigned>(packed.size());
    std::string bytes;
    U32(bytes, 0x04034b50); U16(bytes, 51); U16(bytes, 0x0801); U16(bytes, 99);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, crc); U32(bytes, size); U32(bytes, 9);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(localExtra.size()));
    bytes += name; bytes += localExtra; bytes += packed;
    const auto central = static_cast<unsigned>(bytes.size());
    U32(bytes, 0x02014b50); U16(bytes, 51); U16(bytes, 51); U16(bytes, 0x0801); U16(bytes, 99);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, crc); U32(bytes, size); U32(bytes, 9);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(extra.size())); U16(bytes, 0);
    U16(bytes, 0); U16(bytes, 0); U32(bytes, FILE_ATTRIBUTE_ARCHIVE); U32(bytes, 0);
    bytes += name; bytes += extra;
    const auto centralSize = static_cast<unsigned>(bytes.size()) - central;
    U32(bytes, 0x06054b50); U16(bytes, 0); U16(bytes, 0); U16(bytes, 1); U16(bytes, 1);
    U32(bytes, centralSize); U32(bytes, central); U16(bytes, 0);
    return "unrelated-prefix:" + bytes;
}

using AesProbe = DWORD (WINAPI*)(const WCHAR*, const UnicodeArchiveMemberV1*, DWORD,
    const UnicodeArchiveOutputV1*, CSalamanderZLIBAbstract*, BOOL (*)(void*, int), void*,
    const char*, DWORD, CSalamanderCryptAbstract*);

void VerifyAesEncryption(const WCHAR* archivePath, UnicodeArchiveListingV1& listing, AesProbe probe)
{
    const std::filesystem::path file(L"\\\\?\\" + std::wstring(archivePath));
    Decoder decoder;
    Crypt crypt;
    auto run = [&](unsigned strength, unsigned version, unsigned method, AesFault fault,
                   const char* password, DWORD expected, bool reject = false) {
        const auto original = AesZip(strength, version, method, fault);
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(original.data(), static_cast<std::streamsize>(original.size()));
            out.close();
            Require(static_cast<bool>(out), "AES fixture write");
        }
        Listing listed;
        Require(listing.ListMembersW(archivePath, Listing::Collect, &listed) != FALSE &&
                listed.Rows.size() == 1 && listed.Names == std::vector<std::wstring>{L"\u6771\u4eac.txt"} &&
                listed.Rows[0].IsEncrypted, "AES exact listed identity");
        listed.Rows[0].Path = listed.Names[0].c_str();
        Output output(1);
        output.Reject = reject;
        const UnicodeArchiveOutputV1 sink{sizeof(UnicodeArchiveOutputV1), &output, Output::Write, Output::Complete};
        const DWORD length = password ? static_cast<DWORD>(std::strlen(password)) : 0;
        const DWORD actual = probe(archivePath, listed.Rows.data(), 1, &sink, &decoder, Output::Progress,
                                   &output, password, length, &crypt);
        if (actual != expected)
            std::fprintf(stderr, "AES strength=%u version=%u method=%u fault=%d: expected %lu got %lu\n",
                         strength, version, method, static_cast<int>(fault), expected, actual);
        Require(actual == expected && decoder.Idle() && crypt.Idle(), "AES result and context release");
        if (expected == ERROR_SUCCESS)
            Require(output.Data[0] == "123456789" && output.Completions[0] == 1, "AES exact output");
        else
        {
            Require(output.Completions[0] == 0, "AES failure never completes");
            if (expected != ERROR_CRC && !reject)
                Require(output.Writes == 0, "AES preflight failure before output");
        }
        std::ifstream in(file, std::ios::binary);
        Require(static_cast<bool>(in), "AES source reopen");
        const std::string after((std::istreambuf_iterator<char>(in)), {});
        Require(after == original, "AES source unchanged");
    };
    for (unsigned strength = 1; strength <= 3; ++strength)
        for (const unsigned version : {1u, 2u})
            for (const unsigned method : {0u, 8u})
                run(strength, version, method, AesFault::None, "fixture-password", ERROR_SUCCESS);
    run(3, 2, 8, AesFault::None, nullptr, ERROR_INVALID_PASSWORD);
    run(3, 2, 8, AesFault::None, "wrong", ERROR_INVALID_PASSWORD);
    run(3, 2, 8, AesFault::Verifier, "fixture-password", ERROR_INVALID_PASSWORD);
    run(3, 2, 8, AesFault::Mac, "fixture-password", ERROR_CRC);
    run(1, 1, 0, AesFault::Crc, "fixture-password", ERROR_CRC);
    run(2, 2, 8, AesFault::ExtraMismatch, "fixture-password", ERROR_BAD_FORMAT);
    run(2, 2, 8, AesFault::MissingExtra, "fixture-password", ERROR_BAD_FORMAT);
    run(2, 2, 8, AesFault::Short, "fixture-password", ERROR_BAD_FORMAT);
    run(2, 2, 8, AesFault::Ae2Crc, "fixture-password", ERROR_BAD_FORMAT);
    run(3, 2, 8, AesFault::None, "fixture-password", ERROR_CANCELLED, true);
    std::puts("PASS: actual ZIP SPL AES AE-1/AE-2, all strengths, stored/deflate, authentication, CRC, sink failure and unchanged archive.");
}

enum class AesLayoutFault { None, DescriptorSize, DescriptorCrc, DescriptorTruncated, Mac, Zip64LocalSize };

std::string AesExtendedZip(unsigned strength, unsigned version, unsigned method,
                           bool wide, bool descriptor, bool signature, AesLayoutFault fault)
{
    // Reuse only the independently generated encrypted payload from the
    // basic fixture. Construct the new record layout independently of the
    // production parser, including all encryption overhead in packed size.
    const std::string name = "\xe6\x9d\xb1\xe4\xba\xac.txt";
    const auto basic = AesZip(strength, version, method, AesFault::None);
    const auto prefix = std::string("unrelated-prefix:");
    const unsigned packedSize = 4u * strength + 16u + (method == 8 ? 11u : 9u);
    std::string packed = basic.substr(prefix.size() + 30u + name.size() + 11u, packedSize);
    Require(packed.size() == packedSize, "combined AES fixture payload");
    if (fault == AesLayoutFault::Mac) packed.back() ^= 1;
    const unsigned crc = version == 1 ? Checksum("123456789") : 0;
    const unsigned flags = descriptor ? 0x0809u : 0x0801u;
    const unsigned marker = 0xffffffffu;
    std::string extra;
    U16(extra, 0x9901); U16(extra, 7); U16(extra, version);
    extra += "AE"; extra.push_back(static_cast<char>(strength)); U16(extra, method);
    std::string localExtra = extra, centralExtra = extra;
    if (wide)
    {
        U16(localExtra, 1); U16(localExtra, 16);
        U64(localExtra, fault == AesLayoutFault::Zip64LocalSize ? 1u : descriptor ? 0u : 9u);
        U64(localExtra, descriptor ? 0u : packedSize);
        U16(centralExtra, 1); U16(centralExtra, 16);
        U64(centralExtra, 9); U64(centralExtra, packedSize);
    }
    std::string bytes;
    U32(bytes, 0x04034b50); U16(bytes, 51); U16(bytes, flags); U16(bytes, 99);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, descriptor ? 0u : crc);
    U32(bytes, wide ? marker : descriptor ? 0u : packedSize);
    U32(bytes, wide ? marker : descriptor ? 0u : 9u);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(localExtra.size()));
    bytes += name; bytes += localExtra; bytes += packed;
    if (descriptor)
    {
        if (signature) U32(bytes, 0x08074b50);
        U32(bytes, fault == AesLayoutFault::DescriptorCrc ? crc ^ 1u : crc);
        const unsigned described = fault == AesLayoutFault::DescriptorSize ? packedSize - 10u : packedSize;
        if (wide) { U64(bytes, described); U64(bytes, 9); }
        else { U32(bytes, described); U32(bytes, 9); }
        if (fault == AesLayoutFault::DescriptorTruncated) bytes.pop_back();
    }
    const auto central = static_cast<unsigned>(bytes.size());
    U32(bytes, 0x02014b50); U16(bytes, 51); U16(bytes, 51); U16(bytes, flags); U16(bytes, 99);
    U16(bytes, 0x1200); U16(bytes, 0x5821); U32(bytes, crc);
    U32(bytes, wide ? marker : packedSize); U32(bytes, wide ? marker : 9u);
    U16(bytes, static_cast<unsigned>(name.size())); U16(bytes, static_cast<unsigned>(centralExtra.size())); U16(bytes, 0);
    U16(bytes, 0); U16(bytes, 0); U32(bytes, FILE_ATTRIBUTE_ARCHIVE); U32(bytes, 0);
    bytes += name; bytes += centralExtra;
    const auto centralSize = static_cast<unsigned>(bytes.size()) - central;
    U32(bytes, 0x06054b50); U16(bytes, 0); U16(bytes, 0); U16(bytes, 1); U16(bytes, 1);
    U32(bytes, centralSize); U32(bytes, central); U16(bytes, 0);
    return prefix + bytes;
}

void VerifyAesExtendedLayouts(const WCHAR* archivePath, UnicodeArchiveListingV1& listing, AesProbe probe)
{
    const std::filesystem::path file(L"\\\\?\\" + std::wstring(archivePath));
    Decoder decoder;
    Crypt crypt;
    auto run = [&](unsigned strength, unsigned version, unsigned method, bool wide,
                   bool descriptor, bool signature, AesLayoutFault fault) {
        const auto original = AesExtendedZip(strength, version, method, wide, descriptor, signature, fault);
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(original.data(), static_cast<std::streamsize>(original.size()));
            out.close();
            Require(static_cast<bool>(out), "combined AES fixture write");
        }
        Listing listed;
        Require(listing.ListMembersW(archivePath, Listing::Collect, &listed) != FALSE &&
                listed.Rows.size() == 1 && listed.Names == std::vector<std::wstring>{L"\u6771\u4eac.txt"} &&
                listed.Rows[0].IsEncrypted, "combined AES exact listed identity");
        listed.Rows[0].Path = listed.Names[0].c_str();
        Output output(1);
        const UnicodeArchiveOutputV1 sink{sizeof(UnicodeArchiveOutputV1), &output, Output::Write, Output::Complete};
        constexpr char password[] = "fixture-password";
        const DWORD actual = probe(archivePath, listed.Rows.data(), 1, &sink, &decoder, Output::Progress,
                                   &output, password, static_cast<DWORD>(sizeof(password) - 1), &crypt);
        const DWORD expected = fault == AesLayoutFault::None ? ERROR_SUCCESS :
                               fault == AesLayoutFault::Mac ? ERROR_CRC : ERROR_BAD_FORMAT;
        if (actual != expected)
            std::fprintf(stderr, "AES combined strength=%u version=%u method=%u wide=%d descriptor=%d signature=%d fault=%d: expected %lu got %lu\n",
                         strength, version, method, static_cast<int>(wide), static_cast<int>(descriptor),
                         static_cast<int>(signature), static_cast<int>(fault), expected, actual);
        Require(actual == expected && decoder.Idle() && crypt.Idle(), "combined AES result and context release");
        if (expected == ERROR_SUCCESS)
            Require(output.Data[0] == "123456789" && output.Completions[0] == 1, "combined AES exact output");
        else
        {
            Require(output.Completions[0] == 0, "combined AES failure never completes");
            if (expected != ERROR_CRC)
                Require(output.Writes == 0, "combined AES layout failure before output");
        }
        std::ifstream in(file, std::ios::binary);
        Require(static_cast<bool>(in), "combined AES source reopen");
        const std::string after((std::istreambuf_iterator<char>(in)), {});
        Require(after == original, "combined AES source unchanged");
    };
    for (unsigned strength = 1; strength <= 3; ++strength)
        for (const unsigned version : {1u, 2u})
            for (const unsigned method : {0u, 8u})
            {
                run(strength, version, method, true, false, false, AesLayoutFault::None);
                for (const bool wide : {false, true})
                    for (const bool signature : {false, true})
                        run(strength, version, method, wide, true, signature, AesLayoutFault::None);
            }
    for (const bool wide : {false, true})
        for (const bool signature : {false, true})
        {
            run(3, 2, 8, wide, true, signature, AesLayoutFault::DescriptorSize);
            run(3, 2, 8, wide, true, signature, AesLayoutFault::DescriptorCrc);
            run(3, 2, 8, wide, true, signature, AesLayoutFault::DescriptorTruncated);
            run(3, 2, 8, wide, true, signature, AesLayoutFault::Mac);
        }
    run(1, 1, 0, true, false, false, AesLayoutFault::Zip64LocalSize);
    run(1, 1, 0, true, true, true, AesLayoutFault::Zip64LocalSize);
    std::puts("PASS: actual ZIP SPL AES combined ZIP64 local sizes and signed/unsigned descriptors, authentication and malformed layouts.");
}
} // namespace

int wmain(int argc, WCHAR** argv)
{
    try
    {
        Require(argc == 3 && wcslen(argv[2]) > 260, "plugin path and long archive path required");
        Module module(argv[1]);
        Require(!GetProcAddress(module.Handle, UnicodeArchiveExtractionExportName), "production extraction export must not be enabled");
        Require(!GetProcAddress(module.Handle, UnicodeArchivePanelListingExportName), "production panel export must not be enabled");
        UnicodeArchiveListingV1 listing{};
        Require(NegotiateUnicodeArchiveListingV1(Symbol<QueryUnicodeArchiveListing>(module.Handle, UnicodeArchiveListingExportName), listing), "listing negotiation");
        Verify(argv[2], listing, Symbol<Probe>(module.Handle, "OpenSalZipWideExtractionProbeV1"));
        VerifyExtendedLayouts(argv[2], listing, Symbol<Probe>(module.Handle, "OpenSalZipWideExtractionProbeV1"));
        VerifyTraditionalEncryption(argv[2], listing, Symbol<PasswordProbe>(module.Handle, "OpenSalZipWideExtractionPasswordProbeV1"));
        VerifyAesEncryption(argv[2], listing, Symbol<AesProbe>(module.Handle, "OpenSalZipWideExtractionAesProbeV1"));
        VerifyAesExtendedLayouts(argv[2], listing, Symbol<AesProbe>(module.Handle, "OpenSalZipWideExtractionAesProbeV1"));
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
