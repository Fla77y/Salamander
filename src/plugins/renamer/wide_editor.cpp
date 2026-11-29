// SPDX-License-Identifier: GPL-2.0-or-later
#include "precomp.h"

namespace RenamerWide
{
static std::wstring EditorPart(const std::wstring& full, const std::wstring& name, EditorField field)
{
    if (full.empty()) return std::wstring();
    size_t root = 2;
    if (full.compare(0, 2, L"\\\\") == 0)
    {
        const size_t server = full.find(L'\\', 2);
        root = server == std::wstring::npos ? full.size() : full.find(L'\\', server + 1);
        if (root == std::wstring::npos) root = full.size();
    }
    const size_t slash = full.find_last_of(L'\\');
    const size_t leaf = slash == std::wstring::npos ? 0 : slash + 1;
    const size_t dot = full.find_last_of(L'.');
    if (field == EditorField::Directory)
    {
        if (name == L"FullPath") return full;
        if (name == L"Path")
        {
            std::wstring path = full.substr(root);
            if (path.size() > 1 && path.back() == L'\\') path.pop_back();
            return path;
        }
    }
    if (name == L"FullName") return full;
    if (name == L"Drive") return full.substr(0, root);
    if (name == L"Path") return full.substr(root, leaf >= root ? leaf - root - (field == EditorField::Directory ? 1 : 0) : 0);
    if (name == L"FullPath") return full.substr(0, field == EditorField::Directory && leaf ? leaf - 1 : leaf);
    if (name == L"Name") return full.substr(leaf);
    if (name == L"NamePart") return full.substr(leaf, dot != std::wstring::npos && dot >= leaf ? dot - leaf : full.size() - leaf);
    if (name == L"ExtPart") return dot != std::wstring::npos && dot >= leaf ? full.substr(dot + 1) : std::wstring();
    return std::wstring();
}

BOOL ExpandEditorText(const std::wstring& text, EditorField field,
                      const std::wstring& fullName, const std::wstring& shortName,
                      std::wstring& result, BOOL (*ignoreMissingEnvironment)(const WCHAR*))
{
    std::wstring output;
    for (size_t at = 0; at < text.size();)
    {
        if (text[at] != L'$') { output += text[at++]; }
        else
        {
            if (++at == text.size()) return FALSE;
            if (text[at] == L'$') { output += L'$'; ++at; continue; }
            const bool environment = text[at] == L'[';
            if (!environment && text[at] != L'(') return FALSE;
            const size_t end = text.find(environment ? L']' : L')', at + 1);
            if (end == std::wstring::npos) return FALSE;
            std::wstring name = text.substr(at + 1, end - at - 1);
            std::wstring value;
            size_t width = 0;
            if (environment)
            {
                const DWORD count = GetEnvironmentVariableW(name.c_str(), NULL, 0);
                if (count && count < 32768)
                {
                    value.resize(count);
                    const DWORD read = GetEnvironmentVariableW(name.c_str(), &value[0], count);
                    if (!read || read >= count) return FALSE;
                    value.resize(read);
                }
                else if (!ignoreMissingEnvironment || !ignoreMissingEnvironment(name.c_str())) return FALSE;
            }
            else
            {
                const size_t colon = name.find(L':');
                if (colon != std::wstring::npos)
                {
                    const auto argument = name.substr(colon + 1);
                    name.resize(colon);
                    if (_wcsicmp(argument.c_str(), L"max") != 0)
                    {
                        if (argument.empty()) return FALSE;
                        for (WCHAR c : argument)
                        {
                            if (c < L'0' || c > L'9') return FALSE;
                            if (width > (9999 - static_cast<size_t>(c - L'0')) / 10) return FALSE;
                            width = width * 10 + c - L'0';
                        }
                        if (!width) return FALSE;
                    }
                }
                // The SDK compares variable names without case sensitivity.
                for (const WCHAR* known : {L"FullName", L"Drive", L"Path", L"Name", L"NamePart", L"ExtPart", L"FullPath",
                    L"WinDir", L"SysDir", L"SalDir", L"DOSFullName", L"DOSDrive", L"DOSPath", L"DOSName", L"DOSNamePart",
                    L"DOSExtPart", L"DOSFullPath", L"DOSWinDir", L"DOSSysDir"})
                    if (_wcsicmp(name.c_str(), known) == 0) { name = known; break; }
                const bool dosSystem = name == L"DOSWinDir" || name == L"DOSSysDir";
                if (name == L"WinDir" || name == L"SysDir" || name == L"SalDir" || dosSystem)
                {
                    if ((name == L"SalDir" && field != EditorField::Command) ||
                        (dosSystem && field != EditorField::Arguments)) return FALSE;
                    if (dosSystem) name.erase(0, 3);
                    WCHAR path[32768];
                    const DWORD count = name == L"WinDir" ? GetWindowsDirectoryW(path, _countof(path)) :
                        name == L"SysDir" ? GetSystemDirectoryW(path, _countof(path)) : GetModuleFileNameW(NULL, path, _countof(path));
                    if (!count || count >= _countof(path)) return FALSE;
                    value.assign(path, count);
                    if (name == L"SalDir") value.resize(value.find_last_of(L'\\'));
                    if (dosSystem)
                    {
                        const DWORD shortCount = GetShortPathNameW(value.c_str(), path, _countof(path));
                        if (shortCount >= _countof(path)) return FALSE;
                        value.assign(path, shortCount);
                    }
                    if (!value.empty() && field != EditorField::Directory && value.back() != L'\\') value += L'\\';
                }
                else
                {
                    if (field == EditorField::Command) return FALSE;
                    const bool dos = name.compare(0, 3, L"DOS") == 0;
                    if (dos && field == EditorField::Directory) return FALSE;
                    if (dos) name.erase(0, 3);
                    if (name != L"FullName" && name != L"Drive" && name != L"Path" && name != L"Name" &&
                        name != L"NamePart" && name != L"ExtPart" && name != L"FullPath") return FALSE;
                    if (field == EditorField::Directory && name != L"Drive" && name != L"Path" && name != L"FullPath") return FALSE;
                    value = EditorPart(dos ? shortName : fullName, name, field);
                }
            }
            if (width)
            {
                if (width < value.size() && value[width - 1] >= 0xd800 && value[width - 1] <= 0xdbff &&
                    value[width] >= 0xdc00 && value[width] <= 0xdfff) return FALSE;
                value.resize(width, L' ');
            }
            if (value.size() >= 32768 || output.size() + value.size() >= 32768) return FALSE;
            output += value;
            at = end + 1;
        }
        if (output.size() >= 32768) return FALSE;
    }
    if (field == EditorField::Command)
        for (size_t at = 2; at < output.size();)
            if (output[at] == L'\\' && output[at - 1] == L'\\') output.erase(at, 1); else ++at;
    result.swap(output);
    return TRUE;
}
}
