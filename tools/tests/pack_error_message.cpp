// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdio>
#include <string>
#include "../../src/common/pack_error_message.h"

static Salamander::PackErrorMessage FormatDiagnostic(const char* format, ...)
{
    std::va_list arguments;
    va_start(arguments, format);
    auto message = Salamander::FormatPackErrorMessage(format, arguments);
    va_end(arguments);
    return message;
}

static bool LongCommand_WhenFormatted_PreservesCompleteDiagnostic()
{
    const std::string command = "archiver --output=\"" + std::string(1000, 'a') + "\"";
    const std::string expected = "Too long: " + command;

    const auto message = FormatDiagnostic("Too long: %1", command.c_str());

    return message && expected == message.get();
}

static bool ShortCommand_WhenFormatted_TreatsPercentAsArgumentText()
{
    const auto message = FormatDiagnostic("The command %1 returned %2", "archive %1.zip", "error");
    return message && std::string("The command archive %1.zip returned error") == message.get();
}

int main()
{
    const bool shortCommand = ShortCommand_WhenFormatted_TreatsPercentAsArgumentText();
    const bool longCommand = LongCommand_WhenFormatted_PreservesCompleteDiagnostic();
    std::puts(shortCommand ? "PASS: exact short command and literal percent" : "FAIL: short command format changed");
    std::puts(longCommand ? "PASS: complete long command diagnostic" : "FAIL: long command diagnostic is incomplete");
    return shortCommand && longCommand ? 0 : 1;
}
