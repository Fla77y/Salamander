// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Salamander
{
template <class String>
struct BasicLegacyFindIgnoreRule
{
    bool Enabled;
    String Path;
};

using LegacyFindIgnoreRule = BasicLegacyFindIgnoreRule<std::string>;
using LegacyFindIgnoreRules = std::vector<LegacyFindIgnoreRule>;
using WideLegacyFindIgnoreRule = BasicLegacyFindIgnoreRule<std::wstring>;
using WideLegacyFindIgnoreRules = std::vector<WideLegacyFindIgnoreRule>;

// Only owning copies leave the store. A writer prepares a complete replacement
// before taking the lock, so readers see one valid list at a time.
template <class String>
class BasicLegacyFindIgnoreRuleStore
{
    using RuleList = std::vector<BasicLegacyFindIgnoreRule<String>>;

public:
    explicit BasicLegacyFindIgnoreRuleStore(RuleList initial)
        : Rules(std::move(initial))
    {
    }

    RuleList Snapshot() const
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        return Rules;
    }

    void Replace(RuleList replacement)
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        Rules.swap(replacement);
    }

    template <class SamePath>
    void EnableOrAppend(String path, SamePath samePath)
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        for (auto& rule : Rules)
        {
            if (samePath(path, rule.Path))
            {
                rule.Enabled = true;
                return;
            }
        }
        Rules.push_back({true, std::move(path)});
    }

private:
    mutable std::mutex Mutex;
    RuleList Rules;
};

// Keep the narrow store contract for existing callers; the Find editor and
// worker use the owning UTF-16 specialization of the same synchronized store.
using LegacyFindIgnoreRuleStore = BasicLegacyFindIgnoreRuleStore<std::string>;
using WideLegacyFindIgnoreRuleStore = BasicLegacyFindIgnoreRuleStore<std::wstring>;
inline constexpr int kFindIgnoreTextLimit = 32767; // UTF-16 units excluding NUL
} // namespace Salamander
