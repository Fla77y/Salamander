// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// Real WIC viewer HWND, independent callback fixtures; no Salamander host or
// actual printer/clipboard modifications. Requires an interactive desktop.
#include "../../src/plugins/pictview/WicNativeViewer.h"
#include "../../src/plugins/pictview/WicImageDecoder.h"
#include <array>
#include <atomic>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <string>
#include <thread>

namespace {
using namespace pictview::wic;
using SalamanderSdk::UnicodeViewerProbeResult;
constexpr UINT kMenuInit=WM_APP+100, kToolbarZoom=WM_APP+101;
enum Id : UINT { SelectAll=1001,Deselect,Rotate180,Properties,Histogram,ZoomDialog,
                 ToggleSource,NextFile,About,Print,SelectTool,Status,Toolbar,Crop };
std::atomic<HWND> window{nullptr};
std::atomic<int> closed{0},probes{0},queries{0},toggles{0},navigates{0},
    properties{0},histograms{0},zoomDialogs{0},auxiliary{0},prints{0},
    printReleased{0},statusReleased{0},menuReleased{0},toolbarToggles{0},
    contextCalls{0},statusWrites{0};
std::atomic<bool> selected{false},valid{true},savedStatus{true},toolbarVisible{true};
enum class ProbeMode { Normal,Busy,Unavailable };
std::atomic<ProbeMode> probeMode{ProbeMode::Normal};
std::wstring firstPath,secondPath;
HWND menuWindow=nullptr; // viewer-thread only
std::mutex snapshotLock;
NativeViewerMenuState menuSnapshot{};
NativeViewerStatus statusSnapshot{};
std::array<std::uint8_t,8> propertyPixels{};
int token=0;

void Require(bool condition) noexcept { if(!condition) valid.store(false); }
void OnOpen(HWND w) { window.store(w); }
void OnClose(HWND w) { if(w==window.load()) ++closed; else Require(false); }
bool Exact(int uid,int index,const WCHAR* path) noexcept {
    return uid==42 && path &&
           ((index==3 && firstPath==path) || (index==4 && secondPath==path));
}
UnicodeViewerProbeResult WINAPI Probe(void* ctx,int uid,int index,const WCHAR* path,
                                      BOOL previous,BOOL onlySelected) {
    ++probes;
    Require(ctx==&token && Exact(uid,index,path));
    if(probeMode.load()==ProbeMode::Busy) return UnicodeViewerProbeResult::Busy;
    if(probeMode.load()==ProbeMode::Unavailable) return UnicodeViewerProbeResult::Unavailable;
    if(onlySelected) return UnicodeViewerProbeResult::End;
    return (index==3 ? !previous : previous) ? UnicodeViewerProbeResult::Found :
                                                UnicodeViewerProbeResult::End;
}
BOOL WINAPI Query(void* ctx,int uid,int* index,const WCHAR* path,BOOL* value) {
    ++queries;
    if(!index || !value || ctx!=&token || !Exact(uid,*index,path)) {
        Require(false); return FALSE;
    }
    *value=selected.load()?TRUE:FALSE;
    return TRUE;
}
BOOL WINAPI Toggle(void* ctx,int uid,int* index,const WCHAR* path) {
    ++toggles;
    if(!index || ctx!=&token || !Exact(uid,*index,path)) { Require(false); return FALSE; }
    selected.store(!selected.load());
    return TRUE;
}
BOOL WINAPI Navigate(void* ctx,int uid,int* index,const WCHAR* path,BOOL previous,
                     BOOL onlySelected,WCHAR* buffer,DWORD capacity) {
    ++navigates;
    if(ctx!=&token || !index || !Exact(uid,*index,path) || *index!=3 ||
       previous || onlySelected || !buffer || capacity<=secondPath.size()) {
        Require(false); return FALSE;
    }
    std::wmemcpy(buffer,secondPath.c_str(),secondPath.size()+1);
    *index=4;
    return TRUE;
}
HWND CreateStatus(HWND owner,void** context) noexcept {
    *context=&token;
    return CreateWindowExW(0,L"STATIC",L"",WS_CHILD,0,0,20,20,owner,nullptr,nullptr,nullptr);
}
void UpdateStatus(void* context,const NativeViewerStatus& status) noexcept {
    Require(context==&token);
    const std::lock_guard<std::mutex> guard(snapshotLock);
    statusSnapshot=status;
}
void ReleaseStatus(void* context) noexcept { Require(context==&token); ++statusReleased; }
void SaveStatus(bool visible) noexcept { savedStatus.store(visible); ++statusWrites; }
HWND CreateMenu(HWND owner,void** context) noexcept {
    *context=&token;
    menuWindow=CreateWindowExW(0,L"STATIC",L"",WS_CHILD,0,0,20,24,owner,nullptr,nullptr,nullptr);
    return menuWindow;
}
int LayoutMenu(void* context,int width,int height,bool visible) noexcept {
    Require(context==&token);
    if(!visible || height<=24) { ShowWindow(menuWindow,SW_HIDE); return 0; }
    return SetWindowPos(menuWindow,nullptr,0,0,width,24,
                        SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW)?24:0;
}
void ReleaseMenu(void* context) noexcept { Require(context==&token); ++menuReleased; }
bool MenuNotify(void* context,UINT message,WPARAM,LPARAM,
                const NativeViewerMenuState& state,LRESULT* result) noexcept {
    Require(context==&token && message==kMenuInit && result);
    const std::lock_guard<std::mutex> guard(snapshotLock);
    menuSnapshot=state;
    *result=123;
    return true;
}
bool ToggleToolbar(void* context) noexcept {
    Require(context==&token);
    ++toolbarToggles;
    toolbarVisible.store(!toolbarVisible.load());
    return true;
}
UINT ContextMenu(void* context,POINT,const NativeViewerMenuState& state) noexcept {
    Require(context==&token && state.image && !state.selection);
    ++contextCalls;
    // The nested popup must not dispatch another mutating command.
    SendMessageW(window.load(),WM_COMMAND,ToggleSource,0);
    return SelectAll;
}
NativeViewerCommand Map(UINT id) noexcept {
    using C=NativeViewerCommand;
    switch(id) {
    case SelectAll:return C::SelectAll; case Deselect:return C::Deselect;
    case Rotate180:return C::Rotate180; case Properties:return C::Properties;
    case Histogram:return C::Histogram; case ZoomDialog:return C::ChooseZoom;
    case ToggleSource:return C::ToggleSourceSelection; case NextFile:return C::NextFile;
    case About:return C::About; case Print:return C::Print;
    case SelectTool:return C::SelectTool; case Crop:return C::Crop;
    default:return C::None;
    }
}
void ShowProperties(HWND owner,const DecodedImage& image,UINT page,UINT pageCount,
                    bool animated,bool fileSource) noexcept {
    Require(owner==window.load() && image.width==2 && image.height==1 &&
            image.stride==8 && image.bgra.size()==8 && page==0 &&
            pageCount==1 && !animated && fileSource);
    if(image.bgra.size()==8) {
        const std::lock_guard<std::mutex> guard(snapshotLock);
        std::memcpy(propertyPixels.data(),image.bgra.data(),8);
    }
    ++properties;
}
void ShowHistogram(HWND owner,DWORD (*data)[256],HWND* active) noexcept {
    Require(owner==window.load() && active && data);
    // Exact independent bins for red and green; historical integer luma
    // and average of RGB channel counts, not a histogram of the mean color.
    DWORD expected[5][256]{};
    expected[0][76]=1; expected[0][149]=1;
    expected[1][0]=1; expected[1][255]=1;
    expected[2][0]=1; expected[2][255]=1;
    expected[3][0]=2; expected[4][0]=1;
    Require(data && std::memcmp(data,expected,sizeof(expected))==0);
    ++histograms;
}
bool ChooseZoom(HWND owner,int* value) noexcept {
    Require(owner==window.load() && value && *value==100000);
    ++zoomDialogs;
    // Real nested commands must be blocked by the modal adapter.
    SendMessageW(owner,WM_COMMAND,ToggleSource,0);
    SendMessageW(owner,WM_COMMAND,Rotate180,0);
    *value=200000;
    return true;
}
void Auxiliary(HWND owner,NativeViewerCommand command) noexcept {
    Require(owner==window.load() && command==NativeViewerCommand::About);
    ++auxiliary;
}
void PrintImage(HWND owner,const wchar_t* path,const DecodedImage& image,
                const RECT& selection,void** context) noexcept {
    Require(owner==window.load() && path && firstPath==path &&
            image.width==2 && image.height==1 && selection.left==0 &&
            selection.top==0 && selection.right==2 && selection.bottom==1 &&
            context && (*context==nullptr || *context==&token));
    *context=&token; ++prints;
}
void ReleasePrint(void* context) noexcept { Require(context==&token); ++printReleased; }
NativeViewerInputPolicy Policy() noexcept {
    NativeViewerInputPolicy p{};
    p.wheelLines=3; p.wheelChars=3; p.statusBarVisible=true;
    p.createStatusBar=CreateStatus; p.updateStatusBar=UpdateStatus; p.releaseStatusBar=ReleaseStatus;
    p.storeStatusBarVisible=SaveStatus; p.statusBarCommand=Status;
    p.createMenuBar=CreateMenu; p.layoutMenuBar=LayoutMenu; p.releaseMenuBar=ReleaseMenu;
    p.menuInitMessage=kMenuInit; p.menuNotification=MenuNotify; p.contextMenu=ContextMenu;
    p.toolbarCommand=Toolbar; p.toggleToolbar=ToggleToolbar; p.toolbarZoomMessage=kToolbarZoom;
    p.mapCommand=Map; p.chooseZoom=ChooseZoom; p.showProperties=ShowProperties;
    p.showHistogram=ShowHistogram; p.showAuxiliary=Auxiliary;
    p.printImage=PrintImage; p.releasePrintContext=ReleasePrint;
    return p;
}
bool Send(HWND w,UINT message,WPARAM wp=0,LPARAM lp=0,DWORD_PTR* response=nullptr) {
    DWORD_PTR out=0;
    const bool success=SendMessageTimeoutW(w,message,wp,lp,SMTO_BLOCK|SMTO_ABORTIFHUNG,3000,&out)!=0;
    if(response) *response=out;
    return success;
}
bool Menu(HWND w,NativeViewerMenuState& state) {
    DWORD_PTR result=0;
    if(!Send(w,kMenuInit,0,0,&result) || result!=123) return false;
    const std::lock_guard<std::mutex> guard(snapshotLock);
    state=menuSnapshot;
    return true;
}
bool Props(HWND w,const std::array<std::uint8_t,8>& expected) {
    const auto previous=properties.load();
    if(!Send(w,WM_COMMAND,Properties) || properties.load()!=previous+1) return false;
    const std::lock_guard<std::mutex> guard(snapshotLock);
    return propertyPixels==expected;
}
bool Report(const char* label,bool pass) {
    std::printf("%s: %s\n",pass?"PASS":"FAIL",label); return pass;
}
using Bmp=std::array<unsigned char,62>;
Bmp Fixture(bool second) {
    Bmp bytes={
        0x42,0x4D,62,0,0,0,0,0,0,0,54,0,0,0,
        40,0,0,0,2,0,0,0,1,0,0,0,1,0,24,0,
        0,0,0,0,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,255,0,255,0,0,0
    };
    if(second) { bytes[54]=255; bytes[56]=0; bytes[57]=255; bytes[59]=255; }
    return bytes;
}
bool File(const std::wstring& path,const Bmp& expected,bool create) {
    HANDLE h=CreateFileW(path.c_str(),create?GENERIC_WRITE:GENERIC_READ,0,nullptr,
                         create?CREATE_NEW:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD count=0; bool ok;
    if(create) ok=WriteFile(h,expected.data(),static_cast<DWORD>(expected.size()),&count,nullptr) &&
                  count==expected.size();
    else {
        std::array<unsigned char,63> actual{};
        ok=ReadFile(h,actual.data(),static_cast<DWORD>(actual.size()),&count,nullptr) &&
           count==expected.size() && std::memcmp(actual.data(),expected.data(),expected.size())==0;
    }
    CloseHandle(h);
    return ok;
}
}
int main() {
    wchar_t temp[MAX_PATH+1]{},dir[MAX_PATH+1]{};
    const DWORD n=GetTempPathW(MAX_PATH+1,temp);
    if(!n || n>MAX_PATH || !GetTempFileNameW(temp,L"pwc",0,dir) ||
       !DeleteFileW(dir) || !CreateDirectoryW(dir,nullptr)) return 1;
    firstPath=std::wstring(dir)+L"\\\u6771\u4EAC-\U0001F600.bmp";
    secondPath=std::wstring(dir)+L"\\\u6771\u4EAC-\U0001F601.bmp";
    if(!File(firstPath,Fixture(false),true) || !File(secondPath,Fixture(true),true)) {
        DeleteFileW(firstPath.c_str()); DeleteFileW(secondPath.c_str()); RemoveDirectoryW(dir);
        return 1;
    }
    HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr),lock=nullptr;
    if(!ready) { DeleteFileW(firstPath.c_str()); DeleteFileW(secondPath.c_str()); RemoveDirectoryW(dir); return 1; }
    BOOL created=FALSE,owner=FALSE;
    std::atomic<unsigned> result{UINT_MAX};
    NativeViewerNavigation nav{};
    nav.navigate=Navigate; nav.context=&token; nav.sourceUID=42; nav.index=3;
    nav.toggleSelection=Toggle; nav.querySelection=Query; nav.probe=Probe;
    std::thread thread([&]{
        result.store(RunNativeViewerW(firstPath.c_str(),GetModuleHandleW(nullptr),
            CW_USEDEFAULT,CW_USEDEFAULT,640,480,SW_SHOWNOACTIVATE,FALSE,TRUE,&lock,&owner,
            ready,&created,OnOpen,OnClose,false,nullptr,0,NativeViewerZoom::Original,nav,Policy));
    });
    const auto startup=WaitForSingleObject(ready,15000);
    HWND w=window.load();
    bool ok=Report("real native HWND and ready/lock contract",
        startup==WAIT_OBJECT_0 && created && owner && lock && w && IsWindow(w));
    if(ok) {
        NativeViewerMenuState state{};
        const std::array<std::uint8_t,8> rg{0,0,255,255,0,255,0,255};
        const std::array<std::uint8_t,8> gr{0,255,0,255,0,0,255,255};
        const std::array<std::uint8_t,8> bw{255,0,0,255,255,255,255,255};
        ok &= Report("source boundary enablers and initial selection",
            Menu(w,state) && state.image && state.file && state.navigation &&
            !state.previousFile && state.nextFile && !state.previousSelected &&
            !state.nextSelected && state.toggleSelection && state.sourceSelectionKnown &&
            !state.sourceSelected && state.zoomPercent==100 && state.statusVisible);
        const int before=probes.load(), q=queries.load();
        probeMode.store(ProbeMode::Busy);
        ok &= Report("Busy leaves retryable command and avoids further source requests",
            Menu(w,state) && probes.load()==before+1 && queries.load()==q &&
            state.navigation && state.previousFile && !state.sourceSelectionKnown);
        probeMode.store(ProbeMode::Unavailable);
        ok &= Report("unavailable source disables navigation and toggle",
            Menu(w,state) && !state.navigation && !state.toggleSelection && !state.sourceSelectionKnown);
        probeMode.store(ProbeMode::Normal);
        ok &= Report("normal source recovers and toggle exactly once",
            Send(w,WM_COMMAND,ToggleSource) && toggles.load()==1 &&
            Menu(w,state) && state.sourceSelectionKnown && state.sourceSelected);
        ok &= Report("properties and modal zoom adapter",
            Props(w,rg) && Send(w,WM_COMMAND,ZoomDialog) && zoomDialogs.load()==1 &&
            toggles.load()==1 && Props(w,rg) && Menu(w,state) && state.zoomPercent==200);
        ok &= Report("toolbar explicit zoom and original histogram bins",
            Send(w,kToolbarZoom,15000,0) && Menu(w,state) && state.zoomPercent==150 &&
            Send(w,WM_COMMAND,Histogram) && histograms.load()==1);
        ok &= Report("toolbar toggle and persistent status visibility",
            Send(w,WM_COMMAND,Toolbar) && toolbarToggles.load()==1 && !toolbarVisible.load() &&
            Send(w,WM_COMMAND,Status) && Menu(w,state) && !state.statusVisible && !savedStatus.load() &&
            Send(w,WM_COMMAND,Status) && Menu(w,state) && state.statusVisible &&
            savedStatus.load() && statusWrites.load()==2);
        ok &= Report("select tool command and status contract",
            Send(w,WM_COMMAND,SelectTool) && Menu(w,state) && state.tool==NativeViewerStatusTool::Select);
        {
            const std::lock_guard<std::mutex> guard(snapshotLock);
            ok &= Report("status unscaled image dimensions",
                statusSnapshot.tool==NativeViewerStatusTool::Select && statusSnapshot.imageWidth==2 &&
                statusSnapshot.imageHeight==1 && statusSnapshot.width==2 && statusSnapshot.height==1);
        }
        bool context=Send(w,WM_CONTEXTMENU,reinterpret_cast<WPARAM>(w),-1);
        const auto deadline=GetTickCount64()+3000;
        while(context && GetTickCount64()<deadline) {
            if(!Menu(w,state)) { context=false; break; }
            if(state.selection) break;
            Sleep(20);
        }
        ok &= Report("keyboard context menu posts deferred command, blocks nested toggle",
            context && state.selection && state.crop && contextCalls.load()==1 && toggles.load()==1);
        ok &= Report("print selection, retained context and About route",
            Send(w,WM_COMMAND,Print) && Send(w,WM_COMMAND,Print) && prints.load()==2 &&
            printReleased.load()==0 && Send(w,WM_COMMAND,About) && auxiliary.load()==1);
        ok &= Report("crop selected image, clears selection and preserves exact pixels",
            Send(w,WM_COMMAND,Crop) && Props(w,rg) && Menu(w,state) && !state.selection);
        ok &= Report("child notification cannot rotate, menu command can",
            Send(w,WM_COMMAND,Rotate180,reinterpret_cast<LPARAM>(w)) && Props(w,rg) &&
            Send(w,WM_COMMAND,Rotate180) && Props(w,gr));
        ok &= Report("navigate to exact second UTF-16 identity and release old lock",
            Send(w,WM_COMMAND,NextFile) && navigates.load()==1 &&
            WaitForSingleObject(lock,3000)==WAIT_OBJECT_0 && Props(w,bw) &&
            Menu(w,state) && state.previousFile && !state.nextFile && state.sourceSelectionKnown);
    }
    if(w && IsWindow(w)) PostMessageW(w,WM_CLOSE,0,0);
    if(WaitForSingleObject(thread.native_handle(),15000)!=WAIT_OBJECT_0) {
        std::fputs("FAIL: viewer thread did not terminate\n",stderr);
        std::exit(1);
    }
    thread.join();
    ok &= Report("one close and release of all adapter contexts",
        result.load()==0 && closed.load()==1 && printReleased.load()==1 &&
        statusReleased.load()==1 && menuReleased.load()==1 && valid.load());
    if(lock) CloseHandle(lock);
    CloseHandle(ready);
    ok &= Report("both source files preserved byte-for-byte",File(firstPath,Fixture(false),false) &&
        File(secondPath,Fixture(true),false));
    const bool removeFirst=DeleteFileW(firstPath.c_str())!=FALSE;
    const bool removeSecond=DeleteFileW(secondPath.c_str())!=FALSE;
    ok &= Report("fixture cleanup",removeFirst && removeSecond && RemoveDirectoryW(dir));
    return ok?0:1;
}
