// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/legacy_find_ignore_rules.h"
#include "../../src/common/legacy_find_masks.h"
#include <cstdio>
#include <string>

int main()
{
    using namespace Salamander;
    bool ok=true;
    const auto report=[&](const char* name,bool pass) {
        std::printf("%s: %s\n",pass?"PASS":"FAIL",name);
        ok &= pass;
    };
    const std::wstring a=L"C:\\\u6771\u4EAC\\"+std::wstring(240,L'\u4EAC')+L"\\\U0001F600";
    const std::wstring b=L"C:\\\u6771\u4EAC\\"+std::wstring(240,L'\u4EAC')+L"\\\U0001F601";
    WideLegacyFindIgnoreRuleStore store({{false,a},{true,b}});
    auto snapshot=store.Snapshot();
    const auto same=[](const std::wstring& l,const std::wstring& r){return l==r;};
    store.EnableOrAppend(a,same);
    auto now=store.Snapshot();
    report("enable exact UTF-16 identity, no duplicate",now.size()==2 && now[0].Enabled &&
           now[0].Path==a && now[1].Path==b && snapshot.size()==2 && !snapshot[0].Enabled);
    store.Replace({{false,b}});
    report("owning snapshot survives replacement",now.size()==2 && now[0].Path==a && now[0].Enabled &&
           store.Snapshot().size()==1 && store.Snapshot()[0].Path==b && !store.Snapshot()[0].Enabled);
    store.EnableOrAppend(a,same);
    now=store.Snapshot();
    report("different supplementary identity appended",now.size()==2 && !now[0].Enabled &&
           now[1].Enabled && now[1].Path==a);
    LegacyFindMasks masks;
    size_t offset=0;
    report("transfer exact bare word (not Find substring)",
        masks.Prepare(L"\u6771\u4EAC",offset,false) && masks.Matches(L"\u6771\u4EAC") &&
        !masks.Matches(L"prefix-\u6771\u4EAC") && !masks.Matches(L"\u6771\u4EAC.txt"));
    report("Find bare word remains substring",
        masks.Prepare(L"\u6771\u4EAC",offset,true) && masks.Matches(L"prefix-\u6771\u4EAC.txt"));
    report("UTF-16 question mark consumes supplementary character",
        masks.Prepare(L"?.txt",offset,false) && masks.Matches(L"\U0001F600.txt") &&
        !masks.Matches(L"\U0001F600x.txt"));
    report("include/exclude exact masks",
        masks.Prepare(L"*.txt|\u6771\u4EAC*.txt",offset,false) &&
        masks.Matches(L"\U0001F600.txt") && !masks.Matches(L"\u6771\u4EAC.txt"));
    return ok?0:1;
}
