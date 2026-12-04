// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Salamander
{
struct LegacyFindIgnoreRule
{
    bool Enabled;
    std::string Path;
};

using LegacyFindIgnoreRules = std::vector<LegacyFindIgnoreRule>;

// Only owning copies leave the store. A writer prepares a complete replacement
// before taking the lock, so readers see one valid list at a time.
class LegacyFindIgnoreRuleStore
{
public:
    explicit LegacyFindIgnoreRuleStore(LegacyFindIgnoreRules initial)
        : Rules(std::move(initial))
    {
    }

    LegacyFindIgnoreRules Snapshot() const
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        return Rules;
    }

    void Replace(LegacyFindIgnoreRules replacement)
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        Rules.swap(replacement);
    }

    template <class SamePath>
    void EnableOrAppend(std::string path, SamePath samePath)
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
    LegacyFindIgnoreRules Rules;
};
} // namespace Salamander
