// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <windows.h>
#include <cstdarg>
#include <memory>

namespace Salamander
{
using PackErrorMessage = std::unique_ptr<char, decltype(&::LocalFree)>;

inline PackErrorMessage FormatPackErrorMessage(const char* format, std::va_list& arguments) noexcept
{
    char* text = nullptr;
    const DWORD length = FormatMessageA(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ALLOCATE_BUFFER,
                                        format, 0, 0, reinterpret_cast<LPSTR>(&text), 0, &arguments);
    PackErrorMessage message(text, ::LocalFree);
    if (length == 0)
        message.reset();
    return message;
}
} // namespace Salamander
