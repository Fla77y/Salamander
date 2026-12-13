# Open Salamander 5.2 — release acceptance and merge gates

Status: **not yet approved for public release**. Keep the change set in Draft until every applicable gate below has a dated result. A green GitHub check does **not** substitute for testing on a clean end-user machine.

## RC1 source checkpoint (2026-11-16)

Historical checkpoint, no release approval. [Complete RC1 record](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/tools/release/Release-5.2-Gates.md?plain=1#L5-L11).

## RC2 source checkpoint (2026-12-02)

Historical checkpoint, no release approval. [Complete RC2 record](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/tools/release/Release-5.2-Gates.md?plain=1#L12-L19).

## 1. Automated checks — exact PR head

- [ ] GitHub Actions **PR Build**: Win32 Debug and x64 Debug using `/warnaserror`.
- [ ] GitHub Actions **Product 5.2 and local PictView acceptance commands**: product/version/config-migration contracts; native WIC x86/x64 decoder, GDI, transforms, writer and clipboard.
- [ ] GitHub Actions **Long path regression foundations** and **Package script checks**.
- [ ] GitHub Actions **Release portability packages (Windows 2026)**: Debug/Release rebuilds, compiled help, recursive PE dependencies, runtime staging, 7z integrity checks, both Inno Setup outputs.
- [ ] **Independent Release payload gate (AUD-PKG-0001):** compare the complete stage against `tools/release/Release-Payload.tsv` before generating its internal manifest, verify each non-generated file against its declared origin, and verify the extracted 7z with `Test-PortableManifest.ps1 -ExtractedDirectory <extracted-release> -RequireReleasePayload`. The installer smoke must also enforce the independent installed file set (only the paired Inno uninstaller EXE/DAT may be additional). No automatic expansion of the approved CRT or resource lists. On 51c938b4, package validation and the full regression passed, but the owner reported missing unrar.dll on first clean-VM startup. The independent allowlist omitted a required dynamic dependency. The correction candidate adds a hash-pinned upstream source build, AMD64 DLL and original license, mandatory in both variants, and requires Test All completion plus all declared plugin modules. Re-run packaging and all plugin initialization on Windows; fresh-VM, licensing and RAR function acceptance remain pending.
- [ ] **Public Release artifact gate**: the GitHub artifact contains exactly `OpenSalamander-Release-x64.7z`, `OpenSalamander-Release-x64-Setup.exe` and `SHA256SUMS-Release.txt`. Run `Test-ReleaseChecksumManifest.ps1 -DistributionDirectory <downloaded-directory> -RequirePublicOnly` after extracting the GitHub artifact ZIP. The new `Test-ReleasePublicArtifact.ps1` regression validates strict contents (including hidden entries) with synthetic payloads; the internal `dist` directory remains permitted to contain private Debug artifacts. Reject any staged `.pdb`, `.lib`, `.exp`, Debug CRTs, or missing `pictview.spl`, `lang/english.slg`, `exif.dll`.
- [ ] The temporary Windows CI runner executes `Test-ReleaseInstaller.ps1` against the just-generated Release installer, installs the executable and required plugin files into a GUID-scoped directory, uninstalls, and confirms removal. **This runner contains development tools and is not a clean VM**.

All checks must target the **same final commit**. Recheck after every code or packaging change.

### Verified automated results (16 November 2026)

[Verified historical CI record](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/tools/release/Release-5.2-Gates.md?plain=1#L32-L48). Do not treat the old SHA as final; the required third-party notice source is `doc/third_party.txt`, staged as `THIRD_PARTY_LICENSES.txt`.

### Local evidence (25 November 2026)

The owner postponed further clean-VM attempts on 03.12.2026 (J-20261203-17) until product corrections and automation; all VM gates remain BLOCKIERT/TEILBELEGT, never waived. The profile diagnostic and earlier package/installer evidence remain separate. [Full local evidence](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/tools/release/Release-5.2-Gates.md?plain=1#L49-L77) · [byte-identical original](../../docs/maintenance/archiv/2026-12-09-18435806/tools/release/Release-5.2-Gates.md). Current status and next action: [handoff](../../docs/maintenance/Arbeitsstand-und-Uebergabe.md) and [PKG cards](../../docs/maintenance/abnahme-details/PKG.md).

## 2. Interactive GUI and plugin acceptance on Windows x64

Stop running Salamander instances first; use the matching freshly-built Release binaries. These commands are opt-in because they send real input and may load installed third-party plugins.

```powershell
.\manage.cmd --test-plugin-exports --release
.\manage.cmd --test-pictview
.\manage.cmd --test-pictview-window
.\manage.cmd --test-pictview-host
.\manage.cmd --test-plugin-load
.\manage.cmd --test-all --release
# Separate elevated developer shell with an assignable distinct owner SID and SeSecurityPrivilege:
.\manage.cmd --test-privileged
```

- [x] **2026-11-16 19:02 CET**: local `--test-pictview-host` passed for one BMP through F3; verified the exact PictView SPL and native WIC HWND, clean close and unchanged source bytes.
- [x] **2026-11-16 19:10 CET**: local `--test-plugin-load` passed, including the WIC prerequisite and actual Plug-in Manager Test All retaining the 7zip, checksum, filecomp and renamer Release x64 modules; Unicode fixture bytes unchanged.
- [x] **2026-11-16 22:08 CET**: a real local Windows desktop
  `manage.cmd --test-all` completed successfully for both **Release x64 and
  Debug x64**, including GUI F2/F5/F6/F8, Unicode Find, clipboard/UNC and
  32,700-unit UTF-16 boundaries. Evidence:
  `manage-20261116-220310-109-0bc2c7.log`. The previous clipboard
  deadlock and Win32 `OpenClipboard` error did not recur.
  The transcript **did not record the git SHA or binary build provenance**;
  this is evidence for the observed GUI execution, not an exact-commit
  attestation.
- [ ] On the same clean source revision, standard `--test-all` under a non-elevated token and separate `--test-privileged` with a suitable token both pass. The latter must actually preserve distinct owner/group and audit ACEs; missing privileges or fixtures are not PASS. A standard-suite PASS is not a full release acceptance. Record both result logs and revision.
  Current partial acceptance (2026-12-13): standard 596/0/0 on `dc1375ef369e850a40de2e680c42bbf0a2fa692b`, privileged 3/0/0 on `4bf20e3771a070712107d6f98de01a35068909b4`; Git comparison confirms documentation-only changes. See [standard evidence](../../docs/maintenance/Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) and [privileged evidence](../../docs/maintenance/Entwicklungsjournal.md#nachweis-2026-12-13-privileged-green). No final-candidate approval; exact final revision and all other release gates remain required.
- [ ] Fresh `--test-pictview-window` and any required opt-in plug-in ABI,
  recycle restore and host-initialization checks on the final candidate, with
  dated evidence. These tests are intentionally not part of `--test-all`.
- [ ] A selected BMP, PNG, JPEG, GIF, TIFF (including multi-frame), and ICO opens with F3, correct dimensions/pixels and no modal errors. Verify Save As/export, transform and clipboard actions appropriate to the actually implemented WIC scope.

The original PictView/PVW32 engine is **not fully replaced feature-for-feature**. Legacy proprietary codecs, timed GIF playback, print/capture, and parts of the historical UI are outside the verified WIC scope. Do not claim full legacy equivalence. Document these limitations explicitly in the user-facing release notes or defer the public release if parity is a requirement.

## 3. Mandatory clean Windows 11 x64 release test

The automated installer smoke requires an unused per-user Release registration
before setup and checks that the registered path matches its test directory.
It verifies the installed Release inventory. The release workflow also checks the
Start menu link's target and working directory. Uninstall must remove the
registration and the verified link while leaving only an unchanged test
document in the installation directory. The clean-VM gate also covers
application startup from the shortcut, configuration upgrade, and rollback.

**25 November 2026 — owner-reported functional PASS:** following the rebuild/setup on `1b803c7d87f1d786ee210f93213ecf41df62a02a`, the owner reported that all tests in a clean VM succeeded. This refers to the requested portable startup, installer, Plugin Manager Test All, RAR4/RAR5 open/extract, PictView, F1 and uninstall checks. The earlier missing UnRAR DLL error was not reported again. Exact tested artifact hashes, VM OS build, separate snapshot evidence, per-case logs/screenshots and uninstall cleanup details were not supplied. The final artifact gates, upgrade/rollback, and release approval remain open. See PKG-03/04 and J-20261125-35.

Use two **fresh Windows 11 x64 VM snapshots** without Visual Studio, Windows SDK, or a separately installed VC++ redistributable. The GitHub-hosted Windows builder is **not** an acceptable substitute.

- [ ] Snapshot A: download the exact final-head artifact ZIP; verify Release-only SHA-256 manifest locally; extract the Release portable 7z to a disposable user folder. Start `salamand.exe` (no SDK/IDE), browse a few directories, open F1 help, check Plugin Manager and launch representative plugins, F3 PictView for BMP/PNG/JPEG/TIFF, close normally. Check Event Viewer and any missing-DLL dialogs.
- [ ] Snapshot B: run `OpenSalamander-Release-x64-Setup.exe` interactively; verify install path and Start Menu shortcut, launch/F1/F3/plugins, then uninstall and confirm removal of program files and shortcuts. Verify that user data and unrelated installations were not removed.
- [ ] On a snapshot with an existing 5.0 configuration, launch 5.2 and verify the prompt, migration to `HKCU\Software\Open Salamander\5.2`, plugin auto-discovery, preserved 5.0 registry data, and rollback to 5.0.
- [ ] Record date, OS build, final commit SHA, test transcript/screenshots and specific pass/fail outcomes.

## 4. Trust, licensing and provenance

- [ ] Decide the **public Authenticode signing policy** before distribution. `tools/codesign/sign_with_retry.cmd` is currently a placeholder; a successful build does not constitute signed software. If releasing unsigned binaries is explicitly accepted, disclose this fact and likely Windows SmartScreen warning behavior. Otherwise provision a trusted signing certificate and verify signatures on the final EXE, DLL/SPL and installer.
- [ ] Review `LICENSE`, source notices in `doc/third_party.txt` (staged as `THIRD_PARTY_LICENSES.txt`), third-party bundled dependencies, and their redistributability; presence of notices alone is not approval.
- [ ] Keep Debug builds and Microsoft Debug CRTs for private developer test machines only; no Debug artifacts in public Actions uploads or GitHub Releases.
- [ ] Prepare public 5.2 release notes describing the implemented WIC feature subset and known incompatibilities.

## 5. PR integration order

The open PRs are stacked; do **not** squash or merge PR #11 to `main` in isolation while its bases are still draft:

1. PR #8 — `feature/unicode-plugin-recycle-integration` → `main`
2. PR #9 — `feature/pictview-wic-backend` → `main`
3. PR #10 — `feature/pictview-wic-viewer-integration` → PR #9's branch, then retarget to `main` after PR #9 is integrated
4. PR #11 — `feature/salamander-5.2-pictview-local-acceptance` → PR #10's branch, then retarget to `main` after PR #10 is integrated

The PR #11 branch contains PR #8 ancestry as well; inspect the final main-versus-head diff and rerun required checks after integration of the predecessor PRs. Do not merge or tag before approval of all gates above.

## Decision record

**GO** is permitted only after the exact release artifacts, all required CI jobs, GUI scenarios, clean-machine portable/install/uninstall acceptance, and a signing/scope decision are evidenced. Otherwise status remains **NO-GO**, even if isolated WIC and plugin-load smoke tests pass.
