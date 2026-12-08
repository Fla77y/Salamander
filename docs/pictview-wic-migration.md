# PictView replacement with Windows Imaging Component (WIC)

Status (16 November 2026): **native WIC viewer, manual multi-frame viewing,
in-memory transformations, safe export, clipboard copy and thumbnails are
implemented. One real Salamander x64 F3-to-WIC one-BMP host smoke has passed.**
Multi-format interactive acceptance, full legacy feature parity and clean-VM
release tests remain outstanding. Work is stacked as PR #10 on PR #9 and
integrated into the 5.2 acceptance branch in PR #11. Keep release PRs Draft
until the release gates are satisfied.

## Licensing and rationale

The original PVW32Cnv import library was removed in November 2023
(`src/plugins/pictview/lib/readme.txt`) because its source is unavailable and
distribution would breach the project's GPL licensing obligations. The previous
x64 PictView depended on 32-bit `SalPVEnv.exe` and `PVW32Cnv.dll`; neither
runtime file is included in the user's tested x64 build. Do not restore or
package proprietary converter binaries.

WIC uses the codecs available in Windows. Unrelated formats previously handled
by PVW32 may have no WIC codec and must not be advertised as working.

## Production integration on the stacked branch

- `WicImageDecoder.h/.cpp`: open the original UTF-16 filename, decode the
  **selected frame**, convert to straight-alpha BGRA, bound decoded image to
  256 MiB and return HRESULTs without leaking COM objects. The viewer can
  apply the stored JPEG and TIFF orientation through the existing AutoRotate setting.
  The decoder checks EXIF dimensions for stale orientation data before applying
  the transform. [Windows Imaging Component metadata queries](https://learn.microsoft.com/en-us/windows/win32/wic/-wic-native-image-format-metadata-queries)
- `WicBitmapPresenter.h/.cpp`: validate pixel layout and destination,
  composite alpha over white, compute aspect-preserving fit, and draw
  top-down GDI BGRA. The native window caches composited pixels rather
  than allocating on every paint.
- `WicNativeViewer.h/.cpp`: independently owned Win32 viewer in the
  existing Salamander viewer thread. Creates/destroys HWND and COM objects
  on that thread, posts the ready event once, preserves the viewer lock
  contract and registers/unregisters with `ViewerWindowQueue`. Supports
  fit-to-window (0), zoom +/- or mouse wheel, PageUp/PageDown for
  multipage WIC formats; R/Shift+R rotate clockwise/counterclockwise, H/V
  mirror the current in-memory frame, Ctrl+C copies a composited bitmap,
  Ctrl+Shift+S exports a new image; Ctrl+V loads an uncompressed 24/32-bit
  Windows DIB from the clipboard as an unsaved in-memory image; Escape/close exits.
  File-backed pictures with non-square pixels use the original DPI-based
  vertical correction in the display layout. Selection coordinates stay in
  source pixels. The native HWND regression covers both DPI cases and rotation.
- `pictview.cpp`: `InitViewer` no longer calls `LoadPictViewDll` or
  `PVSetParam`; the existing viewer entry point delegates to
  `RunNativeViewer`. The old PVW32 renderer is **not reached by the
  advertised viewer operation**.
- `WicImageTransforms`: atomic pixel-perfect rotation and mirroring of the
  in-memory, straight-alpha BGRA frame; input files are never changed.
- `WicImageWriter`: independent WIC PNG/BMP/JPEG/TIFF encoder. The Save Copy
  action encodes before creating a destination with CREATE_NEW, protecting
  existing files; JPEG/BMP alpha is flattened over white. The encoder receives
  the current raster's horizontal and vertical DPI when both are available.
  The existing native writer regression checks both axes in saved files.
  This is not
  an in-place overwrite/save function.
- `WicImageClipboard`: validates and creates a top-down CF_DIB bitmap
  for Ctrl+C; Ctrl+V parses supported bottom-up/top-down 24/32-bit BI_RGB
  clipboard data with checked row alignment, size and ownership. Unsupported
  clipboard formats are rejected without changing the current picture.
- `thumbs.cpp`: the plugin thumbnail callback decodes through WIC,
  respects cancellation, reports dimensions and streams composited rows
  to the Salamander thumbnail maker.
- `Connect`: advertises only WIC-oriented file suffixes, rather than
  the old expansive PVW32-format list. Old menu extensions are not
  exposed: they would invoke PVW32 callbacks.
- The VCXPROJ compiles the new viewer for x86/x64 and no longer references
  the unavailable `salpvenv.vcxproj`. Obsolete source may remain in the
  project temporarily for compatibility until safe removal is reviewed.

## Critical compatibility boundary

The existing plug-in SDK supplies **ANSI** filename pointers. The boundary
converts with the active Windows ANSI code page using strict round-trip checks
and rejects unsafe aliases. This is not arbitrary UTF-16 filename support:
nonrepresentable Unicode names and unrestricted extended-length paths need
a separate SDK-compatible design and acceptance tests.

A functioning basic image viewer is not equivalent to the old PictView
product. The following old capabilities are **not migrated**:

- Timed animated GIF playback; multipage WIC images support manual
  frame navigation (PageUp/PageDown), not animation scheduling
- Cropping, selections, additional pixel editing, in-place save/overwrite,
  editable history/undo and the old save-format choices
- Screen capture, TWAIN/WIA, wallpaper, print and batch operations;
  clipboard copy and BI_RGB 24/32-bit paste are implemented, but other
  clipboard formats and image sources still need dedicated support
- Legacy format-specific codecs (RAW, CDR, PSP, etc.) not provided by WIC
- Color management, metadata UI and legacy PictView menus
- Advanced slideshow/navigation, persistent viewer layout/configuration,
  and long-path support across the ANSI plug-in interface

Do not re-enable the old menu functions or claim those features pass.
Existing user viewer associations may still contain older extensions; actual
format probes and decoder failures must fail without corrupting original data.

## Verification

The Unicode F3 and Find host cases check the complete path field in the
restored PictView caption, including its boundary with the known raster
dimensions. The test profile needs PictView's existing ShowPathInTitle
option enabled. The Find stale-result case requires that the owned host
open no PictView window.

The decoder's independent MSVC x86/x64 BMP, PNG, alpha and error tests
previously passed on PR #9. PR #10 adds the presenter, ABI path conversion,
and Win32 viewer, image transforms, safe writer and clipboard components,
with native MSVC x86/x64 test jobs. Earlier
runs detected Windows `min/max` macro and ANSI cursor type compiler errors;
follow-up code fixes were committed. **The earlier absence of end-to-end GUI acceptance was resolved for
one BMP on 16 November 2026 at 19:02 CET:** the user-provided x64 Salamander
host test loaded the exact PictView SPL, opened/closed the owned native WIC
window and preserved the source BMP byte-for-byte. The separate 19:10 CET
`--test-plugin-load` run also passed its WIC prerequisite and initialized
four built-in x64 plug-ins. Neither result is evidence of full file-format
or legacy-feature parity.

Required release gates before claiming a full integration:

1. Clean x86/x64 Debug and Release plug-in builds with no warnings/errors
   on the **same SHA** as the tests.
2. Real interactive GUI tests for PictView load, image open, redraw,
   resize, zoom, HWND close, lock signaling, repeated open/close and
   thumbnail generation; check multiple file types and malformed files.
3. Explicit functional decisions and tested implementations for the
   unsupported legacy features listed above, including data-integrity
   checks for save/edit operations.
4. Tests on varied locale/code-page and long-path settings, including
   fail-closed handling of names that cannot cross the ANSI SDK.
5. Update packaging to exclude obsolete runtime sidecars, and verify
   non-PictView plug-in load smoke before merging PR #8.

Do not merge PR #9/#10 as universal PictView compatibility based only
on compiler success or decoder/unit regressions.

The frame decoder regression creates a two-page TIFF using WIC, checks
first- and second-page pixels and rejects invalid indices without stale
outputs. Standalone x86/x64 WIC tests have passed for the decoder, geometry,
rotation/mirroring and safe new-file PNG export at commit 7e8aa1c9.
The clipboard DIB tests and complete native plugin builds require fresh
verification on the latest source commit. These unit tests are not a real GUI
acceptance of the in-process PictView plug-in.

The clipboard test now checks strict CF_DIB parsing, bottom-up 24-bit
row reordering, source alpha compositing and malformed-header rejection.
The changed source requires fresh Windows CI and real desktop acceptance.

## 5.2 release readiness

The successful one-BMP F3 and four-plug-in host tests establish basic
integration. The exact Release package now excludes private PDB/LIB/EXP files,
but full publication additionally needs the current final-SHA CI checks,
public SHA-256 manifest, real installer/uninstall test, format/UI acceptance
on an unlocked desktop, and clean Windows 11 portable/install/uninstall
verification. See `tools/release/Release-5.2-Gates.md`.

**Scope limitation:** WIC recognizes only Windows-supported codecs. The
implemented viewer permits manual multipage navigation, transforms, WIC
PNG/BMP/JPEG/TIFF copy-export, and supported CF_DIB clipboard operations.
It does not replace the old proprietary codec ecosystem or timed GIF playback,
print/capture, metadata/color management and historical editing/menu UI.
Do not advertise full legacy PictView compatibility.

## 23 November 2026: additional format/host regression gates

After the passing `--test-all` baseline at `37a5cc595e45c37b32ad8460148717d975bc600b`,
a new native MSVC x86/x64 test was added for all **13 currently advertised**
viewer/thumbnail extensions (BMP/DIB/PNG/JPEG/JPE/GIF/TIFF/ICO/JXR/WDP/HDP),
Unicode filenames, actual decoded BGRA pixels, and PNG decoding through an
extended-length path. The test uses the production `WicImageDecoder` and is
registered in `Invoke-PictViewTests.ps1` and the PictView Windows CI workflow.
A static contract requires future `AddViewer`/`SetThumbnailLoader` extension
lists to match the native format test matrix.

The explicitly opt-in real Salamander F3 host smoke now exercises BMP, PNG,
JPEG, GIF, TIFF and ICO in separate verified child processes. These changes
have not yet passed a new Windows run; do not count them as executed evidence.
JPEG XR support depends on an installed WIC codec and must not silently skip
when an advertised extension cannot be encoded/decoded.

Neither test establishes historical PictView feature parity, complete legacy
plug-in ABI Unicode support, thumbnail host behavior or clean-VM package
acceptance. See `docs/maintenance/test-coverage-audit-2026-11-23.md` for the
requirement-by-requirement open gates.

## 8 December 2026: embedded ICC conversion (implemented, unverified)

Full-frame decoding and full-frame thumbnails now attempt to convert an embedded frame ICC profile to the registered standard Windows sRGB profile before optional orientation. Images without a usable profile keep the previous format-converter path. Embedded previews deliberately do not inherit their parent frame's profile. The automatic two-pixel linear-RGB PNG regression is registered through the existing native decoder program; Windows execution and alpha/color acceptance are deferred. Monitor-specific transforms, additional profiles, embedded-preview color management, profile/metadata preservation during export and all remaining legacy features still require work. This is not full color-management parity. See AUD-PLUGIN-PICTVIEW-0005 in the maintenance audit.

## 8 December 2026: GIF logical canvas (implemented, unverified)

Full-frame GIF decoding reconstructs frame-local rectangles on the logical canvas, preserving previous pixels at transparent indices and applying background/previous disposal between frames. The optional delay output is available for a future timed viewer. The decoder bounds the canvas and replay work; the current viewer background remains white. The independent four-frame native regression is registered via the existing format program; Windows verification and timed playback are still outstanding. See AUD-PLUGIN-PICTVIEW-0006.

## 8 December 2026: timed GIF playback (implemented, unverified)

The native viewer now uses a retained read-only GIF sequence with a post-disposal canvas and schedules frame-specific one-shot timers, looping as in the original renderer. Manual frame selection and in-memory edits stop playback; Save Copy suspends it during the dialog, and clipboard replacement/close release the sequence. Frame metadata delays, cursor pixels, timer-driven HWND rendering and source integrity have additive automated regressions in the existing runners. Windows build and execution are deferred. GIF loop limits, configured background/pixel aspect and other legacy UI/format compatibility still require separate review. See AUD-PLUGIN-PICTVIEW-0006.

## 8 December 2026: original workspace colors and fullscreen (implemented, unverified)

The native viewer consumes the existing configuration's four normal/fullscreen workspace/transparency colors via a synchronized snapshot and the original configuration-change broadcast. F11 and double-click restore the fullscreen gesture, normal placement, previous topmost state and zoom. GIF transparency uses the workspace background as in the original sequence renderer. The native presenter and HWND regressions are additive and registered through existing runners. Full initial zoom, scrollbar, menu/toolbar, cursor and persistent layout parity, actual host configuration integration and Windows verification remain outstanding. See AUD-PLUGIN-PICTVIEW-0007.
