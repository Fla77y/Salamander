# Open Salamander 5.2 — release acceptance and merge gates

Status: **not yet approved for public release**. Keep the change set in Draft until every applicable gate below has a dated result. A green GitHub check does **not** substitute for testing on a clean end-user machine.

## RC1 source checkpoint (2026-11-16)

- **Frozen source SHA:** [`ba1a81e893f7b2cf5d54b68ae450af927256891e`](https://github.com/Fla77y/Salamander/commit/ba1a81e893f7b2cf5d54b68ae450af927256891e), branch [`release/v5.2.0-rc.1`](https://github.com/Fla77y/Salamander/tree/release/v5.2.0-rc.1).
- **Local automated evidence, PASS:** `manage.cmd --test-all --setup` on 2026-11-16, transcript `manage-20261116-232423-042-1617a7.log`. The transcript explicitly records this SHA and a clean tracked working tree; all requested steps finished successfully, including native x86/x64 WIC regressions, both x64 build modes, GUI Unicode/long-path operations and four local package outputs.
- **Clean-VM report:** the owner states that testing in a clean VM passed. Details sufficient to check each separate portable, setup, uninstall, 5.0 configuration upgrade and plugin/PictView scenario remain to be attached. This does not by itself close section 3.
- **Approval:** still **NO-GO** pending every applicable gate in this document. RC branch is only a source checkpoint, not a public release or a substitute for an annotated tag. Do not publish Debug packages.

## RC2 source checkpoint (2026-12-02)

- **Frozen source SHA:** [`e93553b7499bb19519c42d52a43f6632be5ffda8`](https://github.com/Fla77y/Salamander/commit/e93553b7499bb19519c42d52a43f6632be5ffda8), branch [`release/v5.2.0-rc.2`](https://github.com/Fla77y/Salamander/tree/release/v5.2.0-rc.2).
- Automated regression on product-identical `bee38356`: 393 PASS / 0 FAIL / 38 SKIP; x64 rebuild and setup on the frozen SHA GREEN (J-20261202-02/03).
- Clean-VM owner report: six explicit PASS, then general confirmation after the requested Unicode/long-path and hash checks. Individual VM hashes, OS build, detailed logs and upgrade/rollback remain unverified (J-20261202-04/05/06).
- Local SHA-256 reference: Setup.exe `EBC0BCD61167BBB3551374CA3C4DD9D5BA0485685BD31B63C4AF91F297F8198E`; 7z `EB6C47C1650E8FA4B3E5DF7E96E729532D6D8F23C3F143AE93B679ED2B5130FE`.
- **Approval:** RC source checkpoint only, not a public release or tag; all applicable gates below remain mandatory.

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

At commit `fd2a94f1a8ccd88d734b6c392cf662a7fd27cafe`, all six GitHub
Actions workflows completed successfully. The Release workflow rebuilt the
packages, validated the portable payload, performed silent install/uninstall
and compared installed files to the portable payload; its downstream job
downloaded and verified the public GitHub artifact again. The Windows
clipboard contention regressions passed, including sustained-lock refusal.

**Do not treat that SHA as the final release SHA after later documentation,
packaging, or manager updates.** The checkboxes above remain open until the
last source commit has all required checks green. The repository's third-party
notice source is `doc/third_party.txt`; the staged release file is
`THIRD_PARTY_LICENSES.txt`. The stage now requires that file to exist.



### Local evidence (25 November 2026)

> Historical local evidence only; all mandatory gates above and below remain unchanged and open as before. [Byte-identical complete record](../../docs/maintenance/archiv/2026-12-09-ea52c776/tools/release/Release-5.2-Gates.md). Current status: [PKG cards](../../docs/maintenance/abnahme-details/PKG.md) and [handoff](../../docs/maintenance/Arbeitsstand-und-Uebergabe.md).


**03.12.2026 – J-20261203-17 (UP-03/04 / QA-01/03 / PKG-03/04 / AUD-PLUGIN-7Z-0002 / AUD-PKG-0001; A0–A10).** Nutzerentscheidung: weitere Clean-VM-Versuche jetzt zurückstellen; neuer Profilversuch laut Nutzer funktioniert nicht, ohne konkretes neues Fehlertranskript. VM-Gates bleiben BLOCKIERT/TEILBELEGT, nicht gestrichen oder freigegeben; Paket-/Installer-Smoke-Nachweise J-20261203-12 bleiben erhalten. Abnahme erst nach Produktkorrekturen und Automatisierung, vor öffentlicher Freigabe. Remote-HEAD 256fcb2e geprüft, 35 offene Gap-Checkboxen; letzter kumulativer Funktionsnachweis J-20261203-06 440/0/9 auf früherem produkt-/testgleichem Stand, keine Vollregression des jetzigen HEAD. Historische Übergabe-Priorität Einzeldateikollision durch J-20261203-01 (18/18 7-Zip-Hostfälle Debug/Release, inkl. Yes/Skip/Cancel) überholt. Aktueller Quellabgleich src/plugins1.cpp::CUnicodeArchiveStagingBatch::Prepare: bestehende Dateiziele bei count != 1 werden weiterhin mit ERROR_FILE_EXISTS abgelehnt; PrepareDirectories erstellt neue eigene Verzeichnisse und unterstützt vorhandene Zielbäume nicht vollständig. Nächste Produktarbeit: AUD-PLUGIN-7Z-0002/UP-03/QA-01 – automatisiert reproduzieren (mehrere Unicode-/Langpfad-Member, bestehende Dateien und Verzeichnisse, unabhängige Hash-/Inventar-/Abbruchassertions), originalen Legacy-Overwrite-Vertrag für Mehrfachentscheidungen und bestehende Zielbäume sicher implementieren, Fehler-/Recovery-/Teilpublikationsfälle prüfen; bestehende Tests nicht abschwächen. Danach ZIP-W-Identität, F5/F6-Konflikt-/Teilfehler-/Metadatenmatrix, übrige Plugin-/SDK-/Shell-/Dateisystemlücken, Legacy-Find, WIC-Funktionsparität, übrige Auditkarten und vollständige semantische Prüfung, A10-Automatisierung parallel, M4 Build-/CI-/Vollregression, M5 finale automatisierte VM-/Upgrade-/Releaseabnahme und M6 Freigabe. Standardtest-Gegenlauf der letzten Prüftreiberänderungen noch nicht eingereicht: auf Entwicklungsrechner git pull --ff-only origin bugfix/v5.2, manage.cmd --test; keine neue VM-Ausführung und kein Rebuild für reine Doku. Keine Produkt-/Teständerung in diesem Priorisierungscommit, keine Gap-ID geschlossen; RC2 unverändert, Release NO-GO.

**03.12.2026 – J-20261203-16 (WIC-01/02 / QA-03 / PKG-04 / AUD-PKG-0001; A8/A10).** VM-Nutzertranskript: unabhängiger Release-Dateisatz 280 und 279 Nutzdatei-SHA256 PASS; verifizierte englische Sprachauswahl IDOK einmal gesendet, Welcome erreicht. Neue Zustandsdiagnose aus J-20261203-15 bestätigt ImportEnabled=True, ImportCount=2, ImportSelection=1, RemovalCount=1. Abgleich CImportConfigDialog::Transfer in src/dialogs2.cpp: genau ein alter Konfigurationseintrag zusätzlich zur Standardkonfiguration, dessen Import vorausgewählt ist; Löschliste enthält einen Eintrag (kein Nachweis einer gesetzten Lösch-Checkbox). Sicherheitsverweigerung vor Start korrekt, keine alte Konfiguration automatisch importiert oder gelöscht. PictView/Plugin-Funktionsabnahme BLOCKIERT wegen nicht sauberem Windows-Benutzerprofil, kein Produkt- oder Prüftreiberdefekt nachgewiesen. Keine Änderung an Sicherheitsbedingungen, Produkt oder Tests; bisherige Installations-/Paketnachweise bleiben gültig. Nächster Schritt: entbehrliches neues lokales Standardbenutzerprofil auf derselben VM anlegen, interaktiv anmelden, Zugriff auf das Testverzeichnis sicherstellen, PowerShell 7 auf entsperrtem Desktop ohne Erhöhung und Test.ps1 mit bestehendem -AllowFirstRunLanguageSelection ausführen. Keine Registry-Bereinigung, kein manuelles Bestätigen, kein Rebuild. Standardtest-Gegenlauf auf Entwicklungsrechner weiterhin nicht eingereicht. Keine Gap-ID geschlossen; Release NO-GO.

- [Historical evidence: 03.12.2026 – J-20261203-15 (WIC-01/02 / QA-03 / PKG-04 / AUD-PKG-0001; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L55) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-14 (WIC-01/02 / QA-03 / PKG-04 / AUD-PKG-0001; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L57) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-13 (WIC-01/02 / QA-03 / PKG-04 / AUD-PKG-0001; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L59) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-12 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L61) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-11 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L63) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-09 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L65) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-08 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L67) — full original, no new gate closure.

- [Historical evidence: 03.12.2026 – J-20261203-07 (PKG-01/02/03/04/05 / AUD-PKG-0001 / MGMT-03; A5/A10).](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L69) — full original, no new gate closure.

- [Historical evidence: Latest local rebuild/package evidence: manage.cmd --setup on clean tracked HEAD 1b803c7d87f1](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L71) — full original, no new gate closure.

- [Historical evidence: On 8c136b618abe727e92243bd215941afb40bbdbb2, the full automated run reported 130 PASS / 0 FAI](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/tools/release/Release-5.2-Gates.md?plain=1#L73) — full original, no new gate closure.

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
