// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/archive_publication.h"
#include <array>
#include <cstdio>
#include <map>
#include <string>

namespace
{
constexpr unsigned Ok = 0, Collision = 80, WriteFault = 29, AccessDenied = 5;
enum class Fault { None, SecondMove, SecondPublish, SecondRestore, Metadata, Retire };
struct Fixture
{
    std::map<std::string, std::string> Names{{"a", "old-a"}, {"b", "old-b"},
        {"a.tmp", "new-a"}, {"b.tmp", "new-b"}, {"guard", "guard-bytes"}};
    std::array<Salamander::ArchiveReplacementRecovery, 2> Recovery{};
    unsigned Published = 0, Retired = 0;

    unsigned Move(const std::string& from, const std::string& to)
    {
        const auto it = Names.find(from);
        if (it == Names.end() || Names.count(to))
            return Collision;
        Names.emplace(to, it->second);
        Names.erase(it);
        return Ok;
    }

    unsigned Run(Fault fault)
    {
        return Salamander::CompleteArchivePublication([&]() -> unsigned {
            for (std::size_t i = 0; i < Recovery.size(); ++i)
            {
                const std::string target = i ? "b" : "a";
                const std::string previous = target + ".previous";
                const auto error = Recovery[i].Publish(
                    [&]() -> unsigned {
                        if (i && fault == Fault::SecondMove) return AccessDenied;
                        return Move(target, previous);
                    },
                    [&]() -> unsigned {
                        if (i && fault == Fault::SecondRestore)
                            Names.emplace(target, "foreign-b");
                        if (i && (fault == Fault::SecondPublish || fault == Fault::SecondRestore))
                            return WriteFault;
                        return Move(target + ".tmp", target);
                    },
                    [&]() { return Move(previous, target); });
                if (error) return error;
                ++Published;
            }
            return Ok;
        }, [&]() { return fault == Fault::Metadata ? WriteFault : Ok; }, [&]() -> unsigned {
            for (std::size_t i = 0; i < Recovery.size(); ++i)
            {
                const auto error = Recovery[i].Retire([&]() -> unsigned {
                    if (fault == Fault::Retire) return AccessDenied;
                    if (Names.erase(i ? "b.previous" : "a.previous") != 1) return WriteFault;
                    ++Retired;
                    return Ok;
                });
                if (error) return error;
            }
            return Ok;
        });
    }
};

bool Check(Fault fault, unsigned expectedError, unsigned published, unsigned retired,
           bool recoverA, bool recoverB, const std::map<std::string, std::string>& expected)
{
    Fixture fixture;
    const auto error = fixture.Run(fault);
    // The map checks exact original/new/foreign bytes and every name,
    // including the unrelated guard and any unconsumed staging name.
    return error == expectedError && fixture.Published == published && fixture.Retired == retired &&
        fixture.Recovery[0].OriginalAtRecoveryPath == recoverA &&
        fixture.Recovery[1].OriginalAtRecoveryPath == recoverB && fixture.Names == expected;
}
} // namespace

int main()
{
    if (!Check(Fault::None, Ok, 2, 2, false, false,
               {{"a", "new-a"}, {"b", "new-b"}, {"guard", "guard-bytes"}})) return 1;
    if (!Check(Fault::SecondMove, AccessDenied, 1, 0, true, false,
               {{"a", "new-a"}, {"a.previous", "old-a"}, {"b", "old-b"}, {"b.tmp", "new-b"}, {"guard", "guard-bytes"}})) return 2;
    if (!Check(Fault::SecondPublish, WriteFault, 1, 0, true, false,
               {{"a", "new-a"}, {"a.previous", "old-a"}, {"b", "old-b"}, {"b.tmp", "new-b"}, {"guard", "guard-bytes"}})) return 3;
    if (!Check(Fault::SecondRestore, Collision, 1, 0, true, true,
               {{"a", "new-a"}, {"a.previous", "old-a"}, {"b", "foreign-b"}, {"b.previous", "old-b"}, {"b.tmp", "new-b"}, {"guard", "guard-bytes"}})) return 4;
    const std::map<std::string, std::string> bothPublished{{"a", "new-a"}, {"a.previous", "old-a"},
        {"b", "new-b"}, {"b.previous", "old-b"}, {"guard", "guard-bytes"}};
    if (!Check(Fault::Metadata, WriteFault, 2, 0, true, true, bothPublished)) return 5;
    if (!Check(Fault::Retire, AccessDenied, 2, 0, true, true, bothPublished)) return 6;
    std::puts("PASS: archive publication retains originals across later rename, rollback, metadata and retirement failures");
    return 0;
}
