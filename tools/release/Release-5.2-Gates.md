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

**03.12.2026 – J-20261203-13 (WIC-01/02 / QA-03 / PKG-04 / AUD-PKG-0001; A8/A10).** VM-Nutzertranskript: Silent-Install/Deinstall erneut GREEN (282 installierte Dateien, 280 Paketdateien bytegleich), danach frisch extrahiertes Release-Paket 280/279 Manifest-/Hashprüfungen PASS. PictView-Host RED vor F3: einziger sichtbarer eigener #32770-Dialog Open Salamander mit Select one of the installed languages., English version, Help Directory: ENGLISH, OK und Exit; bisherige Hauptfenstererkennung akzeptierte den Dialogtitel als Hauptfenster. Kein -l/-r- oder WIC-Produktfehler nachgewiesen; keine Plugin-Initialisierung ausgeführt. Korrekturkandidat ausschließlich im betroffenen Prüftreiber: explizites -AllowFirstRunLanguageSelection nur für entbehrliche Testprofile; exakte beobachtete Dialogsignatur, einziges sichtbares Dialog-HWND, PID-/Klassen-/IDOK-/Buttontext-/Enable-Prüfung, gezielte WM_COMMAND-Übermittlung genau einmal, tatsächliche Dialogzerstörung und echte MainWindow-Klasse vor unveränderten Panel-/F3-/Modul-/Dateihashassertions. Fremde/mehrdeutige Dialoge bleiben fatal. Opt-in schließt nach Erfolg das eigene Hauptfenster regulär für Konfigurationspersistenz; Timeout bleibt FAIL. Additive Signatur-/Negativ-/ungültiger-HWND-Regression im registrierten Test-PictView-Management.ps1. Kein Produktcode/Rebuild, keine fachliche Abschwächung; kein Windows-Lauf in Bearbeitungsumgebung, VM-Gegenlauf und Standardtests offen. VM mit bisherigem Script kann nach Kopie aktualisierter tools/release den PictView-Aufruf um -AllowFirstRunLanguageSelection ergänzen; anschließend nur bei Exit 0 PluginLoadSmokeOnly -WicViewerVerified ausführen. Kein manueller Sprachdialog als Abnahmenachweis. Normale Benutzerkonfiguration nicht automatisch bestätigen; Opt-in nur auf entbehrlichem Profil. Keine Gap-ID geschlossen; Release NO-GO.

**03.12.2026 – J-20261203-12 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).** Nutzertranskript VM: PowerShell 7.7.0, 7-Zip 26.06 x64, WindowsProductName Windows 10 Pro (gemeldeter Wert), OsVersion 10.0.26300 / Build 26300. Wiederholung Test.ps1 GREEN: öffentliche SHA256-Prüfung PASS, Release-7z 5940789 Bytes extrahiert, 80 Verzeichnisse/280 Dateien/15930985 Bytes; unabhängiger portabler Pfadvertrag und 279 Nutzdatei-SHA256 zweimal PASS; installierter unabhängiger Pfadvertrag 282 Dateien (inkl. Inno-Paar) PASS; alle 280 installierten Paketdateien inkl. Manifest bytegleich zum portablen Paket; Silent-Install und Deinstall mit Entfernung salamand.exe PASS. J-20261203-11 Provider-Fehler im realen Installer-Smoke nicht mehr reproduziert; VM-Prüfskript-SHA und konkrete äußere Hashwerte nicht erneut ausgegeben (Remote-HEAD d530490d zum Berichtszeitpunkt). Keine Aussage über vollständige Deinstallationsreste, Registry, Shortcuts, Upgrade, Start der EXE oder alle Plugin-Funktionen. Separater neuer Standardtest-/Preflight-Regression-Gegenlauf auf Build-Rechner noch nicht eingereicht. Keine Produkt-/Teständerung, keine Gap-ID geschlossen, kumulative frühere 440/0/9 nicht erhöhen. Nächster Schritt: Build-Rechner git pull --ff-only origin bugfix/v5.2 und manage.cmd --test; auf entbehrlicher VM bei geschlossenem Salamander Release-7z frisch in GUID-Verzeichnis extrahieren, Manifest prüfen, tatsächliche PictView-F3-Hostprüfung mit Test-PictView-Host.ps1, danach expliziten PluginLoadSmokeOnly mit WicViewerVerified ausschließlich nach erfolgreichem PictView-Hostlauf direkt gegen extrahierte salamand.exe ausführen (PowerShell STA, vertrauenswürdige Module, entsperrter Desktop). Neue UnRAR-Engine und 33 SPLs im echten Prozess prüfen; Initialisierung bleibt keine volle Plugin-Funktionsabnahme. RC2 unverändert, Release NO-GO.

**03.12.2026 – J-20261203-11 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).** Nutzertranskript VM, PowerShell 7.7.0 / 7-Zip 26.06 x64: öffentlicher SHA256-Abgleich PASS, Release-7z 5940789 Bytes erfolgreich extrahiert, 80 Verzeichnisse/280 Dateien/15930985 Bytes; unabhängiger Release-Pfadvertrag 280 inkl. Manifest und 279 Nutzdatei-SHA256 PASS. Test-ReleaseInstaller.ps1 RED vor Setup mit fehlender Eigenschaft Provider. VM-SHA und OS-Build nicht im Transkript ausgegeben; Nutzer hatte zuvor Transfer der Release-Dateien bestätigt. Ursache im Prüftreiber auf Remote-HEAD 47aaf228: typisierter Parameter [string]$InstallerPath und lokale Variable $installerPath sind in PowerShell identisch; PathInfo wird zu String konvertiert. Korrektur ausschließlich des nachweislich fehlerhaften Treibers: separate Variable $resolvedInstallerPath, unveränderte Provider-/Leaf-/Payload-/Installations-/Deinstallationsassertions. Additive Regression im bestehenden Test-ReleasePublicArtifact.ps1: tatsächlicher Installer-Prüfer muss einen existierenden GUID-eigenen Verzeichnispfad absolut und relativ (abweichendes natives CWD) mit exakt erwartetem Leaf-Fehler ablehnen; kein ausführbarer Fixture-Inhalt, kein Setup-Start, expliziter SKIP außerhalb Windows. Keine Änderung der fachlichen Tests/Produktbinaries. Kein eigener PowerShell-/Windows-Lauf verfügbar, neuer Gegenlauf offen. Nächster Schritt: git pull --ff-only origin bugfix/v5.2, manage.cmd --test auf Build-Rechner, aktualisierte tools/release auf VM übertragen und dort Test.ps1 erneut ausführen. Kein Rebuild nötig; Installation/Deinstallation und vollständige VM-Abnahme weiterhin offen; kumulativer früherer Funktionsnachweis 440/0/9 unverändert, Release NO-GO.

**03.12.2026 – J-20261203-09 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).** Nutzertranskript `manage-20261203-004603-701-1bf410.log`, sauberer HEAD `27bb228239d052bc78dddb94b4e51e8681f89704`, identisch mit abgefragtem Branch-HEAD: `--test` 55/55 PASS, 105,852 s, 86 PowerShell-Skripte, 107 Testquellen, Gesamtplan 448; reale native Zweivolumenprobe PASS. Paket-Regressionen mit abweichendem nativem CWD für Release-Checksums, PortableManifest und InstalledPayload GREEN; die fachlichen Negativfälle ebenfalls GREEN. Anschließender relativer Aufruf `Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .Build/dist` gegen tatsächliche lokale Artefakte PASS. SHA-256 Release-7z `cddeba72e315c5723c95be113d30eece913cacd9d9ad71b86166081986bbafc6`, Setup `d230346dd7dd14536bc3d505fc32086a33d2921b045d4a6573288afc78c6e350`. Vorheriger Prüftreiber-RED J-20261203-08 für die drei ausgeführten Prüfer erledigt; Installer-Pfadkorrektur noch nicht durch tatsächlichen Installationslauf belegt. Keine neue Vollregression auf neu gebauten Binaries; kumulativer früherer Funktionsnachweis 440/0/9 unverändert, nicht addieren. Keine Produkt-/Teständerung oder Gap-Schließung. Nächster Schritt: auf separater sauberer entbehrlicher Windows-11-x64-VM ohne vorhandene 5.2-Installation, mit PowerShell 7.4+, Repository-Prüfskripten und den drei Release-Dateien, öffentliche Prüfsummen erneut prüfen (`-RequirePublicOnly`), 7z in neues eigenes Verzeichnis extrahieren, `Test-PortableManifest.ps1 -RequireReleasePayload`, anschließend `Test-ReleaseInstaller.ps1 -InstallerPath ... -PortableDirectory ...`. Vorhandener Smoke belegt nur Silent-Install, exakten Dateisatz/Bytevergleich und Entfernung der EXE, nicht volle VM-/Upgrade-/Funktionsabnahme. A10-Lücken, RC2 unverändert, Release NO-GO.

**03.12.2026 – J-20261203-08 (PKG-02/04 / AUD-PKG-0001 / MGMT-03; A8/A10).** Nutzerbericht nach Fast-forward auf `380841e0c5eaf1aee0188bb0eb16389b1849e7dd`: `Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .Build\dist` RED, Zeile 24 sucht fälschlich `C:\WINDOWS\system32\.Build\dist\SHA256SUMS-Release.txt` trotz PowerShell-Arbeitsverzeichnis C:\Repositories\Salamander. Kein SHA256-Abgleich durchgeführt; keine Aussage über Artefaktintegrität aus diesem Lauf. Ursache im Prüftreiber: einargumentiges `[IO.Path]::GetFullPath` verwendet Prozess-CWD statt PowerShell-Providerlocation. Derselbe Auflösungsfehler im Quellcode von Test-PortableManifest.ps1, Test-InstalledPayload.ps1 und Test-ReleaseInstaller.ps1. Korrekturkandidat in vier Skripten: Resolve-Path -LiteralPath, FileSystem-Providerprüfung, ProviderPath; bestehende Datei-, Hash-, Allowlist-, Installer- und Negativassertions unverändert. Additive Regressionen in den drei bereits registrierten Paketregressionen (ReleasePublicArtifact, PortableManifest, InstalledPayload): GUID-Fixture, bewusst abweichendes natives CWD, relative Eingaben, Wiederherstellung beider Arbeitsverzeichnisse in finally. Keine Produktänderung, kein Rebuild/Neu-Setup nötig; Windows-/PowerShell-Gegenlauf der Korrektur ausstehend, Installer-Smoke separat auf entbehrlicher VM. Nächster Schritt `manage.cmd --test`, anschließend erneut `Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .Build/dist` und Ausgabe SHA256SUMS-Release.txt. Kumulativer Funktionsstand 440/0/9 unverändert, separater Prüftreiber-RED bis Gegenlauf; keine Gap-ID geschlossen, Release NO-GO. A8-Ausnahme begründet durch konkreten Treiberfehler; keine fachlichen Tests abgeschwächt.

**03.12.2026 – J-20261203-07 (PKG-01/02/03/04/05 / AUD-PKG-0001 / MGMT-03; A5/A10).** Nutzertranskript `manage-20261203-003348-141-6f7d5f.log`, `--build --setup`, sauberer HEAD `bb170dcfeaf8db436cbae2fcb58f2ae109b21527`, 00:33:48–00:38:34, Laufzeit 286,115 s. Rebuild Debug/Release x64, 11 Win32 ZIP-SFX-Sprachpakete, SHA256-gepinnter UnRAR-7.2.7-Quellbuild, beide Produktversions-/PictView-Exportprüfungen, 32 HTML-Help-Projekte und Paketierung mit SkipBuild GREEN. Neuer UnRAR-DLL-SHA256 `F8DB42E824B8873BA8F66755A2EB439FE9E1785AB5ABA3F03852887EBC7734B2` in beiden Varianten und Stages. Zwei protokollierte nichtfatale `The pipeline has been stopped`-Meldungen vor erfolgreichen PictView-Exportprüfungen; kein abgebrochener Gesamtbuild. Je 33 SPLs und 40 Sidecars byteidentisch, Debug 63 PE/409 Nutzdateien, Release 52 PE/279 Nutzdateien, unabhängiger Release-Pfadvertrag 280 inkl. Manifest, Herkunftshashes und extrahierte 7z-Manifestprüfung PASS. Vier Artefakte in .Build/dist: Debug-Setup 36701695, Debug-7z 31796712, Release-Setup 7977310, Release-7z 5940789 Bytes. Inno Setup 6.7.4 meldet Non-commercial use only; keine Lizenz- oder Signaturfreigabe. WinSCP weiterhin nicht ausgeliefert, NOT_ASSESSED/NOT_TESTED keine Funktionsnachweise. Keine äußeren Artefakthashes im Transcript, kein ausgeführter Installer/VM-Lauf und kein Start neu gebauter Module nach diesem Rebuild belegt; kumulativer Stand 440/0/9 bleibt Quellstandnachweis, keine neue Vollregression auf neuen Binaries. Nächster Schritt `Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .Build/dist` und Ausgabe SHA256SUMS-Release.txt, dann vorhandene automatisierte `Test-ReleaseInstaller.ps1 -InstallerPath ... -PortableDirectory ...` ausschließlich auf separater sauberer entbehrlicher Windows-11-x64-VM ohne bestehende 5.2-Installation (feste Inno AppId), mit vorab verifiziertem/extrahiertem Release-Archiv und PowerShell 7.4+; vorhandene Prüfung ist Silent-Install/Dateisatz/Bytevergleich/Entfernung der EXE, keine volle interaktive VM-Abnahme. Fehlende automatische Funktions-/Upgrade-/Shortcut-/Rollback-Prüfungen gemäß A10 bleiben zu implementieren. Keine Produkt-/Teständerung, keine Gap-ID geschlossen, RC2 unverändert, Release NO-GO.

Latest local rebuild/package evidence: `manage.cmd --setup` on clean tracked HEAD `1b803c7d87f1d786ee210f93213ecf41df62a02a`, transcript `manage-20261125-190523-943-78cea4.log`, 4:21.197. Debug/Release x64 rebuilds, 11 Win32 SFX language packages, 32 CHM projects, both stages with 33 SPLs and 40 sidecars, pinned UnRAR 7.2.7 DLL/license, exact independent Release payload (280 paths including manifest), origin hashes, extracted 7z validation and both installers passed. The previous full regression on `bf51d3a6` was 132 PASS / 0 FAIL / 33 SKIP, with 33 plugin initializations per configuration. The new UnRAR DLL has a different binary hash; no startup of the new package or installer execution is evidenced by this build. Outer artifact hashes, fresh VM acceptance, final-candidate CI, licensing and signing remain outstanding. No gate is closed. See [PKG-02](../../docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md) and journal J-20261125-34.

On `8c136b618abe727e92243bd215941afb40bbdbb2`, the full automated run reported 130 PASS / 0 FAIL / 35 SKIP, after 50 successful uninstrumented ShellClipboard runs per configuration. On the product-code-identical documentation commit `1d278190fb97fceb5f56669afe687dd521f4fe3a`, the clean-checkout Rebuild/Setup and the explicit plugin-load, native PictView window, six-format F3 host and RecycleRestore runs passed. See [handover](../../docs/maintenance/Arbeitsstand-und-Uebergabe.md#4-aktive-fehler-und-nächste-konkrete-arbeit) for logs, scope and exact results. These are historical results, not verification of the newly implemented independent Release gate or final-candidate CI/VM acceptance.

## 2. Interactive GUI and plugin acceptance on Windows x64

Stop running Salamander instances first; use the matching freshly-built Release binaries. These commands are opt-in because they send real input and may load installed third-party plugins.

```powershell
.\manage.cmd --test-plugin-exports --release
.\manage.cmd --test-pictview
.\manage.cmd --test-pictview-window
.\manage.cmd --test-pictview-host
.\manage.cmd --test-plugin-load
.\manage.cmd --test-all --release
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
- [ ] Fresh `--test-pictview-window` and any required opt-in plug-in ABI,
  recycle restore and host-initialization checks on the final candidate, with
  dated evidence. These tests are intentionally not part of `--test-all`.
- [ ] A selected BMP, PNG, JPEG, GIF, TIFF (including multi-frame), and ICO opens with F3, correct dimensions/pixels and no modal errors. Verify Save As/export, transform and clipboard actions appropriate to the actually implemented WIC scope.

The original PictView/PVW32 engine is **not fully replaced feature-for-feature**. Legacy proprietary codecs, timed GIF playback, print/capture, and parts of the historical UI are outside the verified WIC scope. Do not claim full legacy equivalence. Document these limitations explicitly in the user-facing release notes or defer the public release if parity is a requirement.

## 3. Mandatory clean Windows 11 x64 release test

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
