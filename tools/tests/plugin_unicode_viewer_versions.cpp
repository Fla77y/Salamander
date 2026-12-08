// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/shared/spl_unicode.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace {
using namespace SalamanderSdk;
static_assert(offsetof(UnicodeViewerServicesV3,V2)==0);
static_assert(offsetof(UnicodeViewerServicesV4,V3)==0);
static_assert(offsetof(UnicodeViewerServicesV5,V4)==0);
static_assert(offsetof(UnicodeViewerServicesV2,Context)==4);
static_assert(sizeof(UnicodeViewerV2)==8+2*sizeof(void*));
static_assert(sizeof(UnicodeViewerServicesV5)==4+5*sizeof(void*));
static_assert(offsetof(UnicodeViewerServicesV5,ProbeW)==sizeof(UnicodeViewerServicesV4));

enum class Mode { Good, Denied, BadSize, BadVersion, NoCan, NoView };
Mode mode=Mode::Good;
DWORD requested=0, offered=0;
BOOL WINAPI Can(const WCHAR*) { return TRUE; }
BOOL WINAPI View(const WCHAR*,int,int,int,int,UINT,BOOL,BOOL,HANDLE*,BOOL*,
                  CSalamanderPluginViewerData*,int,int,const UnicodeViewerServicesV2*) { return TRUE; }
BOOL WINAPI Query(DWORD version,DWORD capacity,UnicodeViewerV1* output) {
    requested=version; offered=capacity;
    if(mode==Mode::Denied || capacity!=sizeof(UnicodeViewerV2)) return FALSE;
    UnicodeViewerV2 table{};
    table.Size=static_cast<DWORD>(sizeof(table))-(mode==Mode::BadSize ? 1u : 0u);
    table.Version=version+(mode==Mode::BadVersion ? 1u : 0u);
    table.CanViewFileW=mode==Mode::NoCan ? nullptr : Can;
    table.ViewFileW=mode==Mode::NoView ? nullptr : View;
    std::memcpy(output,&table,sizeof(table));
    return TRUE;
}
using Negotiate=bool(*)(QueryUnicodeViewer,UnicodeViewerV2&);
}
int main() {
    const Negotiate functions[]{NegotiateUnicodeViewerV2,NegotiateUnicodeViewerV3,
                                NegotiateUnicodeViewerV4,NegotiateUnicodeViewerV5};
    bool ok=true;
    for(DWORD version=2;version<=5;++version) {
        auto call=functions[version-2];
        for(auto m : {Mode::Good,Mode::Denied,Mode::BadSize,Mode::BadVersion,Mode::NoCan,Mode::NoView}) {
            mode=m;
            UnicodeViewerV2 out{99,99,Can,View};
            const bool actual=call(Query,out);
            const bool pass=requested==version && offered==sizeof(out) &&
                (m==Mode::Good ? actual && out.Size==sizeof(out) && out.Version==version &&
                    out.CanViewFileW==Can && out.ViewFileW==View :
                    !actual && out.Size==0 && out.Version==0 && !out.CanViewFileW && !out.ViewFileW);
            std::printf("%s: Viewer V%lu mode %d\n",pass?"PASS":"FAIL",version,static_cast<int>(m));
            ok &= pass;
        }
        UnicodeViewerV2 out{99,99,Can,View};
        ok &= !call(nullptr,out) && out.Size==0 && out.Version==0 &&
            !out.CanViewFileW && !out.ViewFileW;
    }
    return ok ? 0 : 1;
}
