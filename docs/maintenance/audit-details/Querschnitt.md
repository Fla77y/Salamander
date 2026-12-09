# Querschnitt des Code-Audits

> Historische Grundlagen, Kontext und zusätzliche technische Verträge. Status und weitere Nachweise über den [Aufgabenindex](../Code-Audit-und-Massnahmenkatalog-5.2.md) und die [Originalfassung](../archiv/2026-12-09-af4d0e1f/Code-Audit-und-Massnahmenkatalog-5.2.md).

## Aktueller Auditstand auf bf51d3a6

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L210-L219)

**Releaseempfehlung NO-GO.** Quellbasis dieser Fortsetzung ist [`bf51d3a696bb3e6641ff9df5ded8053ef10bf836`](https://github.com/Fla77y/Salamander/commit/bf51d3a696bb3e6641ff9df5ded8053ef10bf836). Der vorherige Auditstand wurde als `1d278190` integriert. Bei Beginn dieser Etappe war der aktive Checkout sauber und identisch mit dem direkt abgefragten GitHub-Entwicklungsbranch. Die GitHub-Actions-Abfrage nach dieser SHA ergab null Läufe. Zum Zeitpunkt der Audit-Fortsetzung zuletzt dokumentierter vollständiger Lauf: 121 PASS, 11 FAIL, 33 geplante SKIP auf `1a1b49f7` mit lokal geänderten Dateien. Der danach eingegangene Testnachweis auf `bf51d3a6` ist GREEN (132/0/33); siehe unten. Der dokumentierte grüne Lauf auf `8c136b61` ist eine frühere Baseline.

**Prüfumfang.** 4969 Pfade im Git-Baum, 33 vollständig und 85 teilweise semantisch geprüfte Dateien, 11 format- und referenzgeprüfte Binärressourcen, 4840 ohne semantischen Dateinachweis. Die vereinigten Intervalle umfassen 7324 von 1778186 Textzeilen (0,412 %), davon 5300 C/C++-, Header-, C#- oder Pascal-Zeilen und 4840 solche Zeilen unter src/ außerhalb der Tests. 1580 Zeilen sind in dieser Etappe neu für ihren jeweiligen Blob erfasst. Das [Verzeichnis aller Dateien](../audit-5.2/Dateiabdeckung.tsv) ist gegen den Git-Baum dieser SHA geprüft. Frühere semantische Bereiche wurden ausschließlich bei identischer Blob-SHA übernommen. Bei veränderten Blobs wurden die alten Bereiche zurückgesetzt und nur erneut geprüfte Abschnitte erfasst. Das gilt auch für die jetzt selbst zum Baum gehörenden Auditdokumente. Die später aufgeführten Zahlen des Erstberichts sind historisch. Die semantische Vollprüfung des Gesamtprojekts bleibt offen.

**Priorität.** Zuerst den F6-Fall mit alternativen Datenströmen klären (AUD-WORKER-0001). Unabhängig davon die historischen elf roten Ergebnisse bei erneuter Reproduktion nach ihren tatsächlich erreichten Prüfschritten trennen und die Release-Variante auf frischer VM abnehmen. Für Shell-Zuordnungen ist die unveränderliche Übergabe der gewählten Datei pro Prozessstart eine gemeinsame Vorleistung. Auditbefunde wurden ausschließlich dokumentiert.

**Lokal ausgeführt.** VS 2026 Developer PowerShell, MSVC, jeweils `cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX` ohne NDEBUG. Bestehende `tools/tests/worker_copy_paths.cpp` und `tools/tests/quicksearch_bounds.cpp` getrennt als x64 und x86 gebaut und ausgeführt: viermal Exit 0. Der erste Test prüft Tokenstabilität, unbekannte Tokens und Unicode-Anzeigenamen von Datenströmen. Der zweite prüft die Platzreserve für ein Zeichen und den Terminator. Zusätzlich bestanden die Syntaxprüfung von 73 PowerShell-Skripten und der Registry-Test für 93 Testquellen. Weder ein physischer Volumewechsel noch eine GUI-Dateioperation wurde damit ausgeführt.

---

## Historischer Erstbericht auf 8c136b61

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L220-L223)

**Fortsetzbarer Audit-Zwischenstand vom 25. November 2026. Releaseempfehlung: NO-GO.** Auditgrundlage ist [`8c136b618abe727e92243bd215941afb40bbdbb2`](https://github.com/Fla77y/Salamander/commit/8c136b618abe727e92243bd215941afb40bbdbb2) auf `bugfix/v5.2`. Wesentliche positive Nachweise sind die echte PictView-Panelintegration und die ZIP-Hostoperationen. Offene Befunde betreffen unter anderem die Auswahl des Viewers, die Identität von Archivnamen, die Behandlung von Ignore-Regeln und die Aussagekraft einzelner Testaufrufe. Die nach dem Audit ausgeführte Vollregression auf `8c136b61` ist GREEN (130 PASS / 0 FAIL / 35 SKIP); ShellClipboard 100/100 ohne Trace. Paketierung und Opt-in-Abnahme auf produktcodegleichem Stand `1d278190` GREEN. Offene Auditkarten und Release-NO-GO bleiben bestehen; siehe neue Nachweise unten.

---

## Nachweise nach dem ersten Audit

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L224-L253)

**25.11.2026 – Clean-VM-Funktionstest PASS laut Nutzer.** UnRAR-Erststartfehler nicht erneut gemeldet; formale finale Abnahme bleibt offen (AUD-PKG-0001). Nächste priorisierte Produktarbeit AUD-WORKER-0001.

**25.11.2026 – neuer Paketnachweis:** Rebuild/Setup auf `1b803c7d` GREEN, 280 Release-Pfade und UnRAR-DLL/Lizenz nachgewiesen. Siehe AUD-PKG-0001; Clean-VM-Abnahme weiterhin offen.

**25.11.2026 – Vollregression GREEN (132 PASS / 0 FAIL / 33 SKIP):** `manage.cmd --test-all --test-plugin-load`, 18:12:27–18:27:59 CET, sauberer getrackter HEAD `bf51d3a696bb3e6641ff9df5ded8053ef10bf836`, Windows NT 10.0.26300, PowerShell 7.7.0, Laufzeit 00:15:31.302. Nutzertranskript `manage-20261125-181227-759-194dd9.log`, zugehöriger `.results.json` unter `.Build/logs/` (JSON nicht separat eingelesen). Beide Legacy-Find-Matrizen 37/37 PASS, ViewUnicode je 5/5 ohne verbleibende Prozesse, ShellClipboard, ExternalEditor, ExternalEditorNative, UnicodeMasks, Temp-Delete und alle übrigen ausgeführten GUI-Fälle PASS. 73 PowerShell-Skripte, 93 klassifizierte Testquellen, vier WER-Core-Builds, acht SFX-Fälle, zwölf ZIP-Hostfälle (vier Extraktion, acht Mutation), PictView/WIC x86/x64, Pakethelfer inkl. UnRAR-DLL-/Lizenz-Negativfällen und 33 SPL-ABI-Prüfungen je x64-Variante PASS. Echter Plugin-Manager Test All lädt je 33 SPLs und die exakte UnRAR-DLL in Debug/Release; DLL-SHA256 `633A7B1C5688E4F27BA89EFB8E9B2620A63064F95CD59F0BB249145C3CF79903`, Lizenzprüfung PASS. Vier Warnungen bei read-only Clipboard-Kommando 710: einmal fehlender Sentinel-Roundtrip, dreimal keine neue Publikation; begrenzte Wiederholung jeweils erfolgreich. Historischer RED 121/11/33 auf `1a1b49f7` nicht reproduziert, Ursachen nicht abschließend bewiesen. `bf51d3a6` und der nachfolgende Audit-Commit `0b6c0365` ändern nur Dokumentation; der Testnachweis bleibt ausdrücklich auf der tatsächlichen Test-SHA. 33 geplante SKIP-Einträge bleiben ohne neuen Abnahmenachweis (Cross-Volume 1, Recycle-Restore 8, PictView-F3 12, EFS 2, NearLimit 2, manuelle GUI-/A/B-/WER-/Artefakt-/VM-Abnahme bzw. Diagnose und PictView-Alias 6, PictView UnicodeLongPath 2). Die BMP-F3-Baseline innerhalb Plugin-Load ist separat PASS. UP-02/03/06/07, FIND-04, QA-03, MGMT-03, PKG-02 und AUD-PKG-0001 nicht schließen. Keine Produkt-/Testcodeänderung. Paketabnahme: neues Release-Paket mit `manage.cmd --setup`, danach kontrollierte Clean-VM-Installation/Erststart, Plugin-Initialisierung und RAR4/RAR5-Funktionsprüfung. Dynamische Abhängigkeiten, Lizenz-/Lieferfreigaben und weitere Release-Gates bleiben offen. Unabhängig davon bleibt der neue P0-Auditbefund AUD-WORKER-0001 zur F6-Vorprüfung benannter Datenströme die nächste priorisierte Produktaufgabe. Release NO-GO.

**25.11.2026 – Vollregression RED:** HEAD `1a1b49f799e11d0e544a323fc5b31dec8b263ab1`, Arbeitsbaum nicht sauber. `manage.cmd --test-all --test-plugin-load`: 121 PASS / 11 FAIL / 33 geplante SKIP. Log `manage-20261125-161357-362-2fca11.log`. Plugin-Initialisierung aller 33 SPLs und UnRAR-DLL/Lizenz in Debug und Release PASS. Identischer DLL-SHA256: `633A7B1C5688E4F27BA89EFB8E9B2620A63064F95CD59F0BB249145C3CF79903`. Legacy Find Release 37/37, Debug 36/37. Zwei Viewer-Reliability-Fehler wegen unsauberem Arbeitsbaum; sieben Clipboard-/Navigationsfehler, ein Fokusfehler bei offenem Dialog und ein UnicodeMasks-Startfehler. Externe Fokusübernahme durch Hyper-V beobachtet, nicht alle Fehlerursachen abschliessend geklaert. Nachfolgender Git-Diff zeigt ausschliesslich Dokumentationsaenderungen. Keine Produkt- oder Testaenderungen. UP-02/03/06, QA-03, MGMT-03, PKG-02 und AUD-PKG-0001 bleiben offen bzw. teilbelegt. Naechster Schritt: Dokumentation einchecken und Vollregression bei sauberem Arbeitsbaum und ungestoertem Desktop wiederholen. Release NO-GO.

**25.11.2026 – manueller UnRAR-Funktionstest PASS (Nutzerbericht; UP-03/PKG-02/AUD-PKG-0001):** Sämtliche bereitgestellten RAR4- und RAR5-Testarchive konnten im Salamander-UnRAR-Plugin durchsucht und entpackt werden. Remote-HEAD zum Berichtszeitpunkt `1a1b49f799e11d0e544a323fc5b31dec8b263ab1` (UnRAR-Runtime-Korrektur); tatsächliche Test-SHA, Buildvariante, Testumgebung, Archivliste und unabhängige Byte-/Hashprüfung nicht übermittelt. Positiver manueller Funktionsnachweis für die getesteten Archive, keine vollständige Clean-VM-, Paket-, Plugin-, Unicode-/Langpfad-, Passwort- oder Negativfall-Abnahme. UP-03, PKG-02 und AUD-PKG-0001 nicht schließen. Release NO-GO. Keine Produkt- oder Teständerung. Nächste noch nicht belegte Prüfungen: Pakethelfer, Setup, Plugin-Load Debug/Release, Vollregression sowie Clean-VM-Erststart mit dem neuen Paket; bereits ausgeführte Prüfungen durch Protokolle belegen.

**25.11.2026 – Paketprüfung und Vollregression auf `51c938b4b9d13f035e7f56f7be03e10bf2bf4bdc`:** lokale Paketregression und `--setup` erfolgreich (4:11,032 min, 277 nichtgenerierte Dateien mit Herkunftsvergleich, 278 Release-Pfade mit Manifest, 51 PE, entpacktes Archiv). `manage.cmd --test-all` sauberer Quellstand, 130 PASS / 0 FAIL / 35 SKIP, Log `manage-20261125-142403-365-85ee6a.log`; neue Positivliste und Negativfälle PASS, beide Legacy Find 37/37, ShellClipboard, F8 Temp-Delete, vier WER-Builds, 66 SPL-ABI und SFX-Matrix PASS. Wiederholbare Clipboard-Read-Warnungen wurden abgefangen; SKIP bleibt offen. Diese Nachweise zeigen die Prüflücke, nicht eine vollständige Release-Abnahme.

**25.11.2026 – echte Clean-VM-Abnahme RED (AUD-PKG-0001, P0; Nutzerbericht):** Installationstest soweit erfolgreich, beim ersten Salamander-Start und der Plugin-Installation Meldung `unrar.dll nicht gefunden`. Keine vollständigen VM-Logs vorgelegt. `git ls-files '*unrar*.dll'` und rekursive Suche `.Build` nach `unrar*.dll` ohne Fund laut Nutzer. `src/plugins/unrar/unrar.cpp`, `InterfaceForArchiver.Init` (um Z. 914–940) lädt die benachbarte `unrar.dll` via LoadLibrary und prüft `RARGetDllVersion >= 8` sowie sechs weitere Exporte. Der DLL-Build fehlt in der Solution und der vorherige Sollvertrag enthielt nur SPL, SLG und CHM. Direkte PE-Imports und vier erfolgreich beobachtete Plugins konnten dies nicht erkennen. Der frühere Sollbestand war bezüglich dynamischer Abhängigkeiten unvollständig. Release NO-GO.

**Korrekturkandidat, Basis `51c938b4`:** automatische Bereitstellung aus offiziellem RARLAB-Quellarchiv `unrarsrc-7.2.7.tar.gz`, SHA-256 `01d903a7dcf413cb2925696d7796e48e38d471f79bfe7ef3ad2aebf6c12dbefd` (übereinstimmende [FreeBSD ports](https://cgit.freebsd.org/ports/tree/archivers/unrar/distinfo) und [Buildroot-Patch](https://lists.busybox.net/pipermail/buildroot/2026-July/806112.html)), Original-Lizenz `license.txt` SHA-256 `6ecc1687808b7d66b24f874755abfed7464d9751ed0001cd4e8e5d9bf397ff8a` laut Buildroot. Der offizielle Binärdownload war aus der Bearbeitungsumgebung nicht abrufbar; kein ungeprüftes Binary und kein Download-SFX wird ausgeführt. Versioniertes Quellarchiv wird per HTTPS bezogen (MacPorts-Transportfallback nur mit identischem Digest), bei jedem Aufruf verifiziert, frisch extrahiert und mit dem mitgelieferten `UnRARDll.vcxproj`, VS2026/v143, Windows SDK 10.0, Release x64 separat gebaut; identische DLL und unveränderte Lizenz in beide Hostvarianten. `Assert-UnrarRuntime` prüft AMD64 PE32+, DLL-Flag, Lizenzhash und Stage-Herkunftsidentität. Manager-Build und Setup-Build integriert, `-SkipBuild` fordert vorhandene korrekte Runtime; alte Build-Ausgaben allein belegen nicht ihre Provenienz. Beide Paketvarianten verlangen DLL, Lizenz, SPL und SLG vor Manifest; Release-Sollmenge jetzt 280 Dateien inkl. Hashmanifest (279 nichtgeneriert), neue exakte Negativfälle für fehlende DLL/Lizenz. Echter Opt-in-Test All fordert sämtliche laut Sollvertrag ausgelieferten SPLs (derzeit 33), die exakte UnRAR-DLL im Childprozess und den tatsächlichen englischen Erfolgstext `All plugins seem to work correctly.` aus `IDS_PLUGINTESTALLOK`, statt frühzeitig bei vier geladenen Modulen zu passieren. Bisherige Zielmodule, PID/HWND, Quellintegrität und PictView-Voraussetzung bleiben erhalten. Statischer Quellcheck, kein Windows-/MSBuild-/PowerShell-Lauf im Bearbeitungscontainer. Der komplette systematische Review dynamischer Imports bleibt offen: GitHub-Code-Suche lieferte keine verwendbaren Treffer, eine vollständige lokale `git grep`-Liste ist einzuholen (inkl. LoadLibrary/LoadLibraryEx/LdrLoadDll/GetProcAddress, Delay-Load und Prozessstarts). Die aktuelle stabile 7.2.7-Quelle ist nicht als frei von Sicherheitslücken belegt; RARLAB nennt in 7.30 beta 2 zusätzlich eine Korrektur übermäßiger Rekursion in unrar.dll; Aktualisierungs-/Lizenz- und GPL-Kompatibilitätsfreigabe bleiben erforderlich. Nächster Schritt `pwsh -NoProfile -File tools/release/tests/Test-Package-Helpers.ps1`, dann `manage.cmd --setup`, `manage.cmd --test-plugin-load --debug/--release`, `manage.cmd --test-all`, anschließend Clean-VM-Erststart und RAR4/5-Lesen/Entpacken separat. Keine Freigabe aus rein statischer Prüfung ableiten.

**25.11.2026 – Vollregression GREEN auf `8c136b618abe727e92243bd215941afb40bbdbb2`:** sauberer Quellstand; isolierter ShellClipboard Debug 50/50 und Release 50/50 PASS ohne Trace-Gate (exakte Copy-/Cut-Pfade, Effekte, Quellintegrität und Clipboard-Restore); `manage.cmd --build-delta --test-all` 130 PASS / 0 FAIL / 35 SKIP in 18:31,777 min, beide Legacy-Find-Matrizen 37/37, x64 Debug/Release-Build, vier WER-Buildvarianten, ZIP/SFX-Matrix und 33 SPL-ABI-Prüfungen je Variante PASS. Der frühere sporadische F8-Temp-Delete-RED trat nicht erneut auf; seine ursprüngliche Ursache bleibt unbelegt. SKIP ist keine Abnahme.

**25.11.2026 – Rebuild und Paketierung GREEN auf `1d278190fb97fceb5f56669afe687dd521f4fe3a`:** Git-Vergleich zu `8c136b61` ergibt ausschließlich Audit-/Dokumentationsänderungen. Sauberer Checkout: `--setup` 13:56:47–14:01:04, 4:17,267 min; Rebuild Debug/Release x64, 32 CHM, elf SFX-Sprachen, je 33 SPL und 39 Plugin-Runtime-Sidecars SHA-256-identisch, 7z-Integrität und beide Inno-Installer-Erzeugungen PASS. Log `manage-20261125-135647-273-fb5aea.log`. Debug-7z 30477239, Debug-Setup 35103749, Release-7z 5686294, Release-Setup 7721964 Bytes. Installation auf sauberer VM noch nicht nachgewiesen.

**25.11.2026 – echte Plugin-Manager-Initialisierung GREEN auf `1d278190`:** `--test-plugin-load --debug/--release` 4,986/4,726 s PASS; BMP-F3 und Plug-in Manager Test All für 7zip/checksum/filecomp/renamer, Unicode-Fixture unverändert, STA beendet. Logs `manage-20261125-140352-348-ee6b7b.log`, `manage-20261125-140357-779-f52bd8.log`. Keine vollständige Funktionsabnahme aller Plugins.

**25.11.2026 – PictView Opt-in GREEN auf `1d278190`:** `--test-pictview-window` 16/16 native x86/x64 PASS, 13 WIC-Endungen, Fenster-/Lock-, Transformations-, Schreib-, Clipboardverträge, 63,756 s (`manage-20261125-140551-021-c13787.log`); `--test-pictview-host` 6/6 BMP/PNG/JPEG/GIF/TIFF/ICO F3 PASS, 10,433 s (`manage-20261125-140655-228-adfaba.log`). Kein Nachweis vollständiger historischer Codec-/Funktionsparität.

**25.11.2026 – Recycle-Restore Opt-in GREEN auf `1d278190`:** `--test-recycle-restore --debug/--release` je vier Fälle PASS (kurze Unicode-Datei, lange Unicode-Datei/-Verzeichnis, Legacy Find RecycleRestore), 411 UTF-16-Einheiten, 17,874/16,747 s (`manage-20261125-140706-101-2d215e.log`, `manage-20261125-140724-414-85c282.log`).

**AUD-PKG-0001 – Implementierungskandidat (25.11.2026, Basis `1d278190`):** versionierte `tools/release/Release-Payload.tsv` mit exakt 278 relativen Release-Pfaden (118 Build, 149 Quellressourcen, 10 Runtime, 1 ausschließlich generierte Root-`SHA256SUMS.txt`); jede Zeile hat Variante, Herkunftskategorie, Herkunftspfad und Zweck. SPL/SLG aus 33 Solution-Projekten, CHM aus 32 Hilfeprojekten, Quellressourcen aus Git-Dateiinventar, Sidecars aus Solution und SFX-Vertrag; zehn bisher gelieferte v143-Release-CRT-Namen explizit. Statischer exakter Mengenabgleich mit 278 Pfaden im Installer-Transkript `manage-20261125-135647-273-fb5aea.log` PASS. WinSCP bleibt wie zuvor ausschließlich als CHM enthalten (keine SPL), Debug bleibt unter den separaten bestehenden internen Regeln. Abweichende Runtime-Dateimengen anderer Toolsetstände werden nicht automatisch akzeptiert; Lizenz- und Lieferrollenfreigabe offen. `Assert-ReleasePayload` weist zusätzliche, fehlende, doppelte Pfade und Reparse Points zurück, einschließlich versteckter Dateien; `Assert-ReleasePayloadOrigins` prüft vor Manifestbildung alle nichtgenerierten Dateien gegen die deklarierte Quelle (Checkout, Buildoutput oder CRT-Verzeichnis) per SHA-256. Release-Archiv wird neu extrahiert und gegen Positivliste, interne Checksummen und Stage-Manifest-Hash geprüft; CI und Installersmoke nutzen denselben Sollvertrag, in der Installation ist nur ein gepaartes Inno-EXE/DAT zusätzlich zulässig. Bisherige Sicherheitsgates erhalten. Protokoll enthält HEAD, Arbeitsbaumstatus, SkipBuild und Toolpfade; kein eigenständiger Herkunftsbeweis wiederverwendeter Buildoutputs. Bestehender Pakettest ergänzt neue Negativfälle (extra, fehlend, falsch platziert, versteckt, selbstkonsistentes manipuliertes Manifest, abweichende Herkunft, Inno-Paar); synthetische Fixture für den strengeren Vertrag vervollständigt, bisherige Assertions nicht abgeschwächt. Keine Windows-/PowerShell-Ausführung im Bearbeitungscontainer; dynamischer RED/GREEN-Nachweis noch offen. Nächster Schritt `pwsh -NoProfile -File tools/release/tests/Test-Package-Helpers.ps1`, dann `manage.cmd --setup`, Vollregression und später Clean-VM-Abnahme. PKG-02 TEILBELEGT, AUD-PKG-0001 OPEN bis Verifikation und fachlicher Freigabe; Release NO-GO.

---

## Grundlage und Änderungsverlauf

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L298-L310)

| Bezug | Geprüfter Stand und Bedeutung |
| --- | --- |
| Entwicklung | Lokaler HEAD und direkt abgefragter Remote-Branch identisch. Zu Beginn der ersten Prüfung sauberer Checkout auf `20aeee71`. Bei der Fortsetzung lagen als lokale Änderungen ausschließlich die Audit-Unterlagen vor. |
| Stabiler Referenzpunkt | Remote-Branch `baseline/v5.2-stable-2026-11-24` auf `4b2631a797cafa290d50822cb6c4b9f350c415fc`. Gegen die Audit-SHA 109 geänderte Pfade, 2.857 eingefügte und 13.607 entfernte Zeilen laut Git. Entfernung von DemoMenu/DemoPlug ausdrücklich genehmigt. DemoView weiterhin vorhanden. |
| 5.0 | Originalquellstand `3945ecf7a655b2dbb0a50e189a2682e1e336352e` als lokales Commitobjekt bestätigt. Statischer Abgleich der Ressourcen und Tastaturbelegung ausgeführt. Ausgeführte Original-Binärversion, visueller und vollständiger Funktionsvergleich bleiben offen. |
| GitHub | Repository lesbar. Initiale symbolische Remote-HEAD-Abfrage ergab `main` auf `aaf36939fdb35b711585f554bae95698d93fa8b1`. Die Actions-API meldete für beide abgefragten Entwicklungs-SHAs `20aeee71` und `8c136b61` jeweils null zugeordnete Läufe. Eine Workflow-Datei belegt nur den vorgesehenen Job. |
| Zwischen den zwei Auditdurchgängen | 39 Commits, 30 geänderte Pfade, drei neue Testskripte. Betroffen waren u. a. Startup-Bereinigung alter Demo-Konfigurationen, UTF-16-Viewer und Titelinitialisierung, ZIP-SFX-Build und Paketinhalt, ZIP-Extraktion/Mutation, Legacy-Find-Clipboard und Diagnostik. Alte Tabellen und Zeilennummern wurden gegen den neuen Baum geprüft. |
| Historische Windows-Nachweise | Auf `ca113545` Build/Test/Setup mit elf SFX-Sprachpaketen je Variante, auf `85d81c1c` ZIP-Fälle grün bei Gesamt-RED. Neueste dokumentierte Vollregression auf `e0dd5d57`: 129 PASS / 1 FAIL / 35 SKIP, Debug-Temp-Delete scheiterte vor F8. Auf `22279c58` Delta-Build und Standardtests grün, Debug-ShellClipboard erneut rot. Der aktuelle HEAD enthält einen begrenzten Retry. Nachweise gelten für die jeweils genannten Varianten und SHAs. |

Der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md) führt die verbindlichen Gap-IDs. Die [Übergabe](../Arbeitsstand-und-Uebergabe.md) und das [Journal](../Entwicklungsjournal.md) enthalten Zeit, Konfiguration und verfügbare Lognamen. Hier dokumentierte historische Läufe sind den versionierten Einträgen entnommen. Nicht jeder dort genannte Originaltranscript lag zur unabhängigen Prüfung vor. Ein vollständiges externes Chatarchiv und ein Binärvergleich aller früheren Releases wurden nicht erhoben.

---

## Abdeckung und Methode des Erstberichts

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L311-L320)

**4.954 inventarisierte Pfade, 1.771.436 Textzeilen.** Semantisch belegt sind 6.318 physische Textzeilen (0,357 %), darunter 4.336 C/C++-, Header-, C#- oder Pascal-Zeilen einschließlich Testcode und 3.975 solcher Zeilen in Produktquellen unter `src/`. 27 Dateien sind vollständig und 79 teilweise semantisch geprüft. 11 Binärressourcen wurden anhand von Format, Inhalt und Referenz geprüft. 4.837 weitere Dateien haben keinen semantischen Prüfstatus über die Inventarisierung hinaus. Diese Kennzahlen betreffen Quellenlektüre, nicht ausgeführte Testabdeckung.

Das [Dateiverzeichnis](../audit-5.2/Dateiabdeckung.tsv) zählt Pfade des geprüften Produktstands. Jedes Git-Objekt wurde nach Größe eingelesen und als Git-Blob erneut gehasht. Pfadsätze von rekursivem Git-Baum und Index stimmen überein. Die erste Zeile der TSV ist der Spaltenkopf. Textzeilen zählen physische LF-begrenzte Zeilen einschließlich etwaiger letzter Zeile ohne LF. UTF-16 mit BOM wurde vor der Zählung dekodiert. Binärerkennung nutzt Format, NUL- und Steuerbytes. Kategorieangaben kombinieren Rolle und Pfad, die Einordnung der Drittanbieterherkunft und der tatsächlich aktiv gebauten Dateien ist bei ungesichteten Dateien vorläufig. Ein Ressourcenverweis und vollständiges Dekodieren eines PNG zählen nur zur angegebenen Binärprüfung.

Semantische Bereiche stammen aus der Lektüre von Implementierung, Aufrufstellen, Tests und den konkreten Gegenproben. Bei einer neuen Quell-SHA wurden nur nachweislich unveränderte Inhalte übernommen oder Bereiche neu geprüft. Die Bereiche je Datei sind vereinigt. Das verhindert Doppelzählung, wenn mehrere Befunde dieselbe Funktion betreffen. Ein korrektes Blob, eine Suchübereinstimmung, ein Parsing- oder Build-Erfolg vergibt keine semantischen Zeilen. Für verbleibende Bereiche stehen der exakte Pfad und die offene Prüfung in der TSV. Das Feld Grenze beschreibt die Aussagekraft. Neue Auditdateien gehören zum späteren Dokumentationscommit und damit außerhalb des geprüften Produktbaums.

**Weitere Prüfdurchgänge.** Für jede nächste Komponente zuerst Dokumentation und zugehörige 5.0-Implementierung lesen, dann im Arbeitsbereich alle Dateiabschnitte bis zu Aufrufstellen, Besitzübergängen, Fehlerpfaden und Tests prüfen. Für funktionale Befunde Positiv- und Negativkontrollen trennen. Nach der Erstdiagnose die Kette entgegen der Aufrufrichtung bis zum Ursprung kontrollieren. Erst anschließend eine neue ID oder zusätzliche Evidenz an einer bestehenden ID eintragen. Vor dem Wechsel zu einem anderen Blob alle betroffenen Bereiche erneut abgleichen.

---

## Architektur und Anforderungen

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L321-L337)

| Anforderung | Datenfluss, vorhandener Nachweis, wesentliche Restprüfung |
| --- | --- |
| A0 | Hauptfenster und Panels verarbeiten Win32-Kommandos. Sprachressourcen, Accelerator-Tabellen und konfigurierte Viewer/Editoren legen den sichtbaren Ablauf mit fest. Der lokale UI-Vertrag verglich 107 Dialoge, vier Acceleratorgruppen und 89 ursprüngliche Bindungen mit der Baseline. 5.0-Upgrade, Dialogabläufe, Fokus, kontextsensitive Menüs und Registry-Persistenz benötigen reale Vergleiche. |
| A1/A2 | Das Disk-Panel führt eine W-Identität, während alte Panel- und SDK-Verträge schmale Namen verwenden. Panel → Viewer, Panel → Worker und Archivlistung → Aktionsziel müssen jeweils bis zum letzten Zugriff verfolgt werden. Der Worker bindet Namens-Tokens in einem Scope an die Pfadpaare des Auftragsskripts. `OpenRaw` validiert den geöffneten Handle vor dem Kürzen, F6 reserviert ein neues Ziel und beschränkt Schreib-/Delete-Sharing an der Quelle. UNC/SMB, ADS, physische Volumes, konkurrierende Änderungen, Reparse Points, ausgewählte Zeilen und Rücknahme über den vollständigen Ablauf bleiben Abnahmeaufgaben. |
| A3 | `src/vcxproj/salamand.sln`, .vsconfig und Property-Sheets steuern VS 2026. 85 aktive C++-Projektverweise im Metadatentest, 33 Plugin-Hauptprojekte mit vier Build.0-Zuordnungen. .vsconfig verlangt v143 14.44 mit ATL und SDK 26100. Das Hauptprojekt nennt WindowsTargetPlatformVersion 10.0 und stdcpplatest. Gemeinsame Debug-/Release-Properties setzen dynamische Debug-/Release-CRT, einzelne Hilfsprogramme haben eigene statische CRT-Einstellungen. Die PR-Buildmatrix kompiliert Win32/x64 in Debug/Release mit Warnungen als Fehler. Der lokalen Deklarationsprüfung fehlt ein zugehöriger Vierfach-Binärlauf am Audit-HEAD. |
| A4 | `manage.cmd` sucht pwsh, reicht Argumente und Exitcode durch. `tools/Manage-Salamander.ps1` wählt Update, Buildmodus, Testaktionen und Setup. `Test-RunCollection.ps1` sammelt Ergebnisse, geplante Auslassungen und erforderliche SKIPs. Im Sammelmodus wird vor Setup bilanziert. Geprüfte Registry umfasst 93 Quellen (79 Automatic, 7 Helper, 4 ArtifactValidator, 3 OptIn), 34 automatische Optionen und 20 Scope-Einträge. Native Teilfälle, aktive Desktop-Voraussetzungen und optionale Plugin-/Papierkorbtests müssen im Bericht sichtbar bleiben. |
| A5 | Paketpipeline baut oder übernimmt Varianten, kompiliert Hilfe, erzeugt Staging, gleicht SPL-Bestand und Hashes ab, prüft direkte Imports, erzeugt Archive und Setup. CI extrahiert, prüft das interne Manifest, testet den Installer auf dem Runner und verifiziert das heruntergeladene öffentliche Artefakt. Indirekte DLL-Ladungen, unvorinstallierte Codecs, Portable-Start, Installation, Upgrade und Deinstallation auf sauberer Windows-11-VM bleiben eigene Gates. |
| A6 | `IDD_FIND` → `CFindDialog` → Auftragsdaten und Worker → Trefferliste → Anzeige oder Aktion. Originale Advanced-/Regex-Controls sind vorhanden. Suchwurzeln und Ignore-Regeln besitzen unterschiedliche Speicher- und Konvertierungsgrenzen. Historische Dialogmatrizen belegen nur die ausgeführten Szenarien. Plugin-FS, EFS, nahe der Pfadgrenze, Abbruch, parallele Dialoge und Ergebnisaktionen erfordern gesonderte Nachweise. |
| A7 | Panel-F3 → optional ausgehandelte W-Viewer-Tabelle → PictView-Thread → WIC-Decoder und Bitmap-Präsentation. Codec-Liste, sechs F3-Hostformate, Langpfad-Paneltest und Grenzen sind im Viewer-Abschnitt aufgeschlüsselt. Thumbnail-Lifetime, Animation, EXIF/Farbe, historische Bearbeitung und der Find-F3-Einstieg sind nur teilweise untersucht. |
| A8 | Die Originaldatei enthält A8 ausdrücklich. Ein Testfehler erfordert eine Diagnose am geprüften Produktvertrag. Beim Entfernen der zwei genehmigten Demo-Projekte waren feste Sollzählungen von 35 auf 33 zu ändern. Eine vollständig geprüfte Geschichte sämtlicher Teständerungen liegt nicht vor. |

**Weitere Systemgrenzen.** `src/plugins1.cpp` und die SDK-Header vermitteln zwischen Host, geladenem Modul und dessen Callbacks. Archiv-, Dateisystem-, SafeFile-, Menü- und Viewer-Schnittstellen benötigen je eigene Besitz- und Namensverträge. Shell-Verben, Drag-and-drop und Zwischenablage laufen zusätzlich über COM/OLE. `src/shellsup.cpp` publiziert für Find eine vorbereitete Dateiauswahl. Registry-Konfiguration und Upgrade liegen unter anderem in `src/mainwnd2.cpp`. Shell-Erweiterung, `salopen`, `salspawn`, temporäre Extraktion, Thumbnail-/Icon-Cache sowie Diagnose mit WER brauchen jeweils eigene Prüfungen von Prozessgrenzen, Lebensdauer und Beendigung. Die vollständige Karte aller Aufrufer dieser Komponenten steht aus.

**Dokumentationswidersprüche.** Im Kopf des Abnahmeplans standen noch November-24-Nachweise, obwohl spätere Abschnitte November-25-Läufe führen. Alte Formulierungen zu ausschließlich geplanten ZIP-Gruppen sowie zur fehlenden Panel-W-Integration beziehen sich auf frühere SHAs. Die Übergabe vermischte in der Kopfzeile „letzter Windows-Lauf“ mit „letzter Paketlauf“. Für aktuelle Entscheidungen sind Zeit, Variante, Kommando und SHA zusammen erforderlich. In den Startdateien wird A8 nun ausdrücklich mitgelesen.

---

## Prüfungen und Grenzen am Auditstand

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L338-L353)

Die folgenden Befehle liefen unter Windows mit PowerShell 7. Die fünf Skriptprüfungen endeten mit Exit 0.

```powershell
pwsh -NoProfile -File tools/release/tests/Test-PowerShellSyntax.ps1
pwsh -NoProfile -File tools/release/tests/Test-TestRegistry.ps1
pwsh -NoProfile -File tools/release/tests/Test-VS2026-ProjectMetadata.ps1
pwsh -NoProfile -File tools/release/tests/Test-LegacyUiSurfaceInventory.ps1
pwsh -NoProfile -File tools/release/tests/Test-ReleaseWorkflow-Order.ps1
```

Der Parser prüfte 73 Skripte. Der Registry-Test enthält echte Negativkontrollen für fehlende, zusätzliche und doppelte Testquellen und trennt geplante und erforderliche SKIPs. Im ersten Durchgang blockierte der Sandbox-TEMP-Zugriff den Registry-Test. Nach Freigabe der eigenen temporären Fixture lief er, auch am neuen HEAD. Das Quellinventar `pwsh -NoProfile -File tools/release/Invoke-PluginCoverageInventory.ps1` ergab 34 Module und 408 Operationsfelder. Native UTF-16-Find-Regression unter MSVC auf x86 und x64 am Auditstand PASS. Der native SDK-Vertrag war zuvor auf `20aeee71` für x86 und x64 PASS. Das isolierte Manager-Experiment und der frühere Parser-Gegenversuch stehen bei den jeweiligen Befunden.

Für diesen HEAD liegen aus dieser Audit-Ausführung weder vollständige GUI-/Produkt-Buildmatrix noch installierte VM-Pakete, gemessene Test-Zeilen-/Branch-/Funktionsabdeckung oder Performance-Messungen vor. Es gibt keine gemessene Aussage über Geschwindigkeit großer Verzeichnisse oder maximale Bildgrößen. Zur Coverage-Messung je Instrumentierungsbuild Quell-SHA, Architektur, binären Build und Symbolsatz festhalten. Native Tests, isolierte Hostläufe und GUI in getrennte Sitzungen aufteilen, Protokolle mit Modul und Prozess verknüpfen, später nach identischem Build zusammenführen. Ein kleiner Test mit zwei bekannten Zweigen muss die tatsächliche Erfassung beider Zweige nachweisen, bevor der Bericht als Branch-Coverage gilt. Ausgeschlossene Drittanbieter und dynamisch geladene SPL separat ausweisen (QA-02).

---

## Reihenfolge und Übergabe

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L354-L381)

1. **Clipboard-Nachweise GREEN** (50/50 Debug und Release, vollständige Find-Matrizen und Vollregression; siehe Nachweise nach dem ersten Audit). Den historischen separaten Debug-Temp-Delete-Befund bei erneutem RED mit eigener Fixture auswerten. **Nächster Schwerpunkt AUD-PKG-0001:** neue unabhängige Positivliste unter Windows verifizieren; die Clean-VM-Abnahme bleibt offen.
2. **Unabhängig bearbeitbar** sind Parser/Whitespace, lokale 7z-Fehlerbehandlung, Manager-SKIP, Kontinuitätsprüfung und CI-Vorprüfung. Gleichzeitige Änderungen an `tools/Manage-Salamander.ps1` koordinieren. Bei Find-Ignore zuerst Besitz und Schnappschuss, dann W-Eingabe und Persistenz.
3. **Viewer.** Zuerst die spezifizierten negativen Auswahlfälle und den fehlenden Find-F3-Fall als RED sichern. Legacy- und W-Selektor korrigieren, dann exakte Find-Identität durchreichen. Vorhandene Panel-PictView-Matrix in Debug und Release wiederholen.
4. **Archive und Renamer.** Funktionsbaselines je Plugin erstellen bzw. bestehende ZIP-Runner gruppieren. Den optionalen Archiv-/Auswahlvertrag entscheiden und querversioniert testen. Danach ZIP und 7z Listing, anschließend Renamer. Find-, Panel-, SDK- und SafeFile-Besitzer vor Änderungen an gemeinsamen Dateien abstimmen. Ein fachlich blockierter Schreibpfad wird erst nach den Negativtests aktiviert.
5. **Vor einer Veröffentlichung.** SHA-feste Vierfach-Buildmatrix mit VS 2026, Package-Manifest und positive Payload, sauberer VM-Snapshot ohne Entwicklerwerkzeuge. Portable/Installer separat mit denselben Hashes testen. PictView, Archive, F1, benutzerspezifische Daten und 5.0-Upgrade prüfen. Offene Lizenz-, Signatur-, Konfigurations- und Datenintegritätsgates im Abnahmeplan einzeln entscheiden.

**Nächste reguläre Befehle** auf einem eigens eingerichteten Windows-Testdesktop mit Testprofil, erhaltener Zwischenablage und ohne fremde Salamander-Instanz:

```powershell
.\manage.cmd --build-delta --test
.\manage.cmd --test-gui-legacy-find --debug
.\manage.cmd --test-gui-legacy-find --release
.\manage.cmd --test-plugin-pictview-unicode --debug
.\manage.cmd --test-plugin-pictview-unicode --release
.\manage.cmd --test-all
```

Jeden Exitcode und die zugehörige `.results.json` vor dem nächsten Schritt auswerten. Diese Befehle dienen unterschiedlichen Gates. Für echte volumenübergreifende Dateioperationen zwei geprüfte, physisch verschiedene Testvolumes bereitstellen. Die Konfiguration des Teilfalls und der GUI-Opt-ins ist im Abnahmeplan dokumentiert.

**Fortsetzung des Zeilenreviews.** Im TSV zunächst offene Bereiche in `src/worker.cpp`, `src/safefile.cpp` und den Dateioperationsaufrufern bis Commit/Abbruch verfolgen. Danach Panel/Find-Ergebnisaktionen, alle Schreiboperationen von ZIP/7z/Renamer und deren SDK-Aufrufer, dann übrige Plugins, Shell, Konfiguration, Diagnose, Hilfsprogramme, Ressourcen, Distribution, Tests und Drittanbieter. Bereiche pro Blob disjunkt erfassen. Bei einem neuen Entwicklungscommit die geänderten Blobs und fachlich abhängigen Call-Sites vor einem Statuswechsel revalidieren. Die Zahl offener Dateien und die vollständigen Restintervalle sind aus Gesamtzeilen minus geprüften Intervallen pro Pfad ableitbar.

**Arbeitszustände.** OPEN bedeutet fachlich erfasst, READY umsetzbar, IN_PROGRESS in Bearbeitung, IMPLEMENTED_UNVERIFIED umgesetzt mit ausstehender Verifikation, VERIFIED durch passende reale Tests belegt, BLOCKED mit benannter Vorbedingung, SUPERSEDED vom Verlauf abgelöst. Für jede Bearbeitung ID, Datum, tatsächlichen Implementierungscommit, Dateien, genaue Befehle, Ergebnis und Restrisiko im Journal und beim zugehörigen Gap eintragen. Vor einem Fix die Originalanforderungen und die in der Karte genannten Quellen lesen. RED mit bestehendem Verhalten erklären, am Produkt korrigieren, GREEN und unveränderte Altverträge prüfen. Bei einer Regression die einzelne isolierte Änderung zurücknehmen, ohne andere Änderungen zu verwerfen. Der Stand dieses Katalogs besteht aus Auditbefunden und Dokumentation.


<a id="aud-mgmt-0001"></a>

---

## Kern und ursprünglicher Suchdialog

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L440-L447)

Quellstand aller Fundstellen ist `8c136b618abe727e92243bd215941afb40bbdbb2`. Geprüft wurden die Übergänge vom Feld „Look in“ zur Enumeration und von den Ignore-Einstellungen zum Suchworker. Die drei nachstehenden Befunde wurden vom früheren Auditstand auf diesen Commit abgeglichen. Die Implementierungen des Wurzelparsers, des Resolvers, des Ignore-Modells und des Suchworkers sind gegenüber `20aeee71d2f2ecec4d7b427532d6f9ff7c93ccd6` blobgleich. Kontrollen in `src/finddlg2.cpp` beziehen sich auf die aktuellen Zeilennummern. Ein neuer End-to-End-Lauf des gesamten Dialogs auf diesem Commit ist hier nicht belegt.

Der Dialog übernimmt das Suchfeld als UTF-16, zerlegt mehrere Wurzeln mit der historischen Semikolon-Syntax und legt für jede Wurzel ein `CSearchForData` an. `GrepThreadFBody` führt entweder die Verfeinerung der bestehenden Treffer aus oder iteriert die Suchwurzeln. `SearchDirectory` führt einen expliziten Stapel von Unterverzeichnissen, öffnet mit `FindFirstFileW`, filtert Attribute, Größe, Datum und Namensmasken und übergibt Originalverzeichnis und Originalname als besitzende `LegacyFindUtf16Identity` an die Trefferliste. Deren Konstruktor validiert beide Teile und den Gesamtpfad vor Übernahme. Die erneute Suche in Treffern verwendet diese Identität auch bei der Inhaltsprüfung. Für Verzeichnislinks vergleicht der Worker Volume und Dateiindex mit den Vorfahren des aktuellen Astes. Der Kontrollfluss für Fehlerdiagnosen und die Regelkonfiguration enthält weiterhin ANSI-Pfade. Das ist für die Abnahme von Suchoptionen zusätzlich zur eigentlichen Trefferermittlung relevant.

<a id="aud-find-0001"></a>

---

## Clipboard – Stand des vorhandenen Abnahmepunkts FIND-04 / QA-03

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L539-L550)

> Historischer identischer Nachweis: [Originaljournal, Zeile 1433](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1433).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1429](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1429).

Auf `22279c58bd24a2af626d191fb0b22680a37b58dc` protokolliert die Übergabe einen instrumentierten Debug-Lauf mit 10 PASS, einem FAIL und 39 nicht ausgeführten Durchläufen. Beim fehlgeschlagenen Copy blieb die Clipboard-Sequenz konstant, der erwartete Dateidrop fehlte und die Publikationsroutine lieferte `0x800401D0` (`CLIPBRD_E_CANT_OPEN`). Der zusammengefasste HRESULT erfasst die Routine mit mehreren COM-Aufrufen. Ein konkreter Aufruf oder der Prozess, der das Clipboard zeitweilig geöffnet hielt, lässt sich daraus nicht identifizieren. [Frühere Implementierung](https://github.com/Fla77y/Salamander/blob/22279c58bd24a2af626d191fb0b22680a37b58dc/src/shellsup.cpp#L732) · [Laufprotokoll-Zusammenfassung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/docs/maintenance/Arbeitsstand-und-Uebergabe.md#L56)

Auf dem Audit-Commit prüft `CFindDialog::OnCutOrCopy` die Shell-Eignung der Auswahl und lässt `CreateIDataObject` ein Objekt für die ausgewählten Zeilen erstellen. `PublishFindFileSelection` prüft die Anzahl der Dateinamen in CF_HDROP, gibt das gelesene STGMEDIUM frei und setzt Effekt und Herkunftsformat auf dem Objekt. Erst dann publiziert es das Objekt über OLE. Nur bei `CLIPBRD_E_CANT_OPEN` von `OleSetClipboard` wiederholt es denselben Aufruf mit demselben Objekt, höchstens 20 Versuche und 19 Pausen à 25 ms. Der Handler gibt seine Referenz danach frei. Dateianzahl, exakte Pfade und Cut/Copy-Effekt sind separat abzunehmen. Die anschließende uninstrumentierte Windows-Serie (50/50 Debug, 50/50 Release) und Vollregression auf `8c136b61` sind GREEN. Die Befunde stützen die Wirksamkeit, beweisen jedoch keine absolute Flake-Freiheit. Die 475 ms sind die Summe der vorgesehenen Pausen, keine gemessene Obergrenze für die gesamte GUI-Operation. [Handler](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/finddlg2.cpp#L1701) · [OLE-Publikation](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/shellsup.cpp#L732)

Für die bestehende Regression auf einem autorisierten isolierten Windows-Desktop den dokumentierten Einzelszenario-Aufruf aus der Übergabe mit `Build-IsolatedGuiTest.ps1` und `Test-SalamanderGui-LongPaths.ps1 -LegacyFindScenario ShellClipboard` verwenden. Danach die vollständigen Debug-/Release-Find-Matrizen und den Sammellauf prüfen. Jeder Bericht benötigt Commit, Variante, tatsächliche Anzahl ausgeführter Durchläufe und ursprünglichen HRESULT bei Fehler. Im Audit wurde kein GUI-Clipboard-Lauf gestartet.

---

## Dateiübertragung zwischen Volumes im UTF-16-F6-Pfad

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L551-L563)

Stand `8c136b618abe727e92243bd215941afb40bbdbb2`. Dieser Prüfschnitt ergänzt UP-04, UP-05 und QA-01. Die Kontrollflussanalyse betrifft reguläre Dateien im nativen Diskpanel. Verzeichnisse, Archive, Plugin-Dateisysteme und der allgemeine Legacy-Move-Worker haben eigene Pfade.

| Übergang | Beobachteter Vertrag | Prüfgrenze |
|---|---|---|
| Diskpanel → Einzeldatei | `TryUnicodeSingleFileTransfer` unterscheidet den regulären F6-Rename vom Kopierweg für `ERROR_NOT_SAME_DEVICE`. Nach der Bestätigung werden Panelpfade, lesbare Dateiidentität, Typ und Zielverzeichnis erneut geprüft. Für große Dateien kann der bestehende Worker übernehmen. | Die Dateigröße legt den Kopierweg fest. Ein großer Rename innerhalb eines Volumes benötigt keine vollständige Datenkopie. Entscheidung im echten Panel auf zwei Volumes offen. |
| Diskpanel → Mehrfachauswahl | `TryUnicodeMultiFileTransfer` bereitet pro Eintrag Quelle, Ziel und erwartete Quellidentität vor. Bei einem großen Batch entsteht ein gemeinsames besitzendes Skript. Erst nach erfolgreichem `StartProgressDialog` geht das Eigentum an den Worker. Kleine Aufträge werden nacheinander abgearbeitet. Bei Fehler meldet das Panel die abgeschlossene Anzahl. | Ein bereits abgeschlossener Eintrag bleibt verschoben. Ein nicht vollendeter Einzeltransfer kann beide Dateien hinterlassen. Die Bedienoberfläche muss beide Zustände unterscheidbar machen. |
| Skript → Worker-I/O | `PrepareUnicodeFileCopy` speichert typisierte Quell- und Zielpfade im Skript und prüft die übergebene Quellidentität. `OPFL_UTF16_MOVE_AFTER_COPY` markiert die anschließende Finalisierung. `WorkerCopyIo::Scope` bindet die Token nur für die aktuelle Operation an den breiten Pfad. Die erste schreibende F6-Zielöffnung verlangt `CREATE_NEW`, spätere Schreiböffnungen prüfen die gespeicherte Identität. | Diese Aussagen gelten für den markierten Unicode-Zweig. Das Zusammenspiel von Retry, Skip, Pause und Abbruch bleibt mit den echten physischen Volumes abzunehmen. |
| Kopierer → Quellfreigabe | Nur nach Erfolg von `DoCopyFile`, ohne Skip oder gemeldeten Abbruch, ruft der Worker `TryCompleteUnicodeMoveAfterCopy` auf. Zwei RAII-Handles sichern die geöffneten Objekte. Volume-/Dateiidentitäten und Größen werden verglichen, dann die Bytes des Hauptdatenstroms in Blöcken von 64 KiB. Erst nach der abschließenden Abbruchprüfung erfolgt `SetFileInformationByHandle(FileDispositionInfo)` auf dem geöffneten Quellhandle. Bei Finalisierungsfehler warnt der Worker vor zwei vorhandenen Kopien. | Die Byteprüfung betrifft den unbenannten Datenstrom. ADS werden im Kopierpfad separat behandelt. Eine identische Übernahme aller ADS, ACLs und Zeitstempel lässt sich aus dem Vergleich des Hauptdatenstroms allein nicht ableiten. Zwei Dateien werden für die Verifikation noch einmal vollständig gelesen. Ein Benchmark dieses Aufwands fehlt. |

[Panelübergabe](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn8.cpp#L563) · [Worker](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/worker.cpp#L8187) · [I/O-Wrapper](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/common/win32_worker_copy_io.h#L137) · [Finalisierung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/common/win32_unicode_file_ops.h#L445)

---

## Ausführung und offene Abnahme

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L564-L576)

| Nachweis | Aussage |
|---|---|
| `dbcf0d13`, 24.11., Windows Release | Die Übergabe verzeichnet die GUI-Regression für Mehrfachauswahl mit synchronem F5/F6 und 17-MiB-Hintergrundtransfer als PASS. Daraus folgt kein Nachweis eines Volumewechsels. |
| `bb4443e6`, 24.11., Windows | Der dokumentierte Standardlauf meldete den physischen Cross-Volume-Move als SKIP. Die erfolgreichen Testfälle zu 32-MiB-Kopie, Cancel und gesperrter Quelle gehören zur Kopiermatrix. |
| `22279c58`, 25.11., Windows | Laut Übergabe bestanden Build und Standardtests. Der optionale Cross-Volume-Unterfall war erneut SKIP. |
| Audit-Commit | Statische Prüfung des F6-Pfads. Ein für diesen Auftrag bereitgestelltes, isoliertes Quell-/Zielpaar auf zwei Volumes und ein GUI-Lauf für genau diese SHA sind hier nicht nachgewiesen. |

`tools/tests/long_path_io.cpp` behandelt zwei verschiedene Prüfungen. Der optionale Zweitvolume-Fall prüft einen echten Volumenunterschied, die synchrone Übertragung, den Zielinhalt und Kollisionen. Separate Aufrufe von `TryCompleteUnicodeMoveAfterCopy` prüfen die Finalisierung. Die Eignung des physischen Zielorts lässt sich im nativen Test vor dem Transfer anhand der Volume-Namen sowie der Verzeichnisattribute prüfen. [Zweitvolume-Fall](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/tests/long_path_io.cpp#L1207) · [Finalisierungsregression](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/tests/long_path_io.cpp#L1490)

Für UP-04 auf einer isolierten Windows-VM zwei Testvolumes mit benannten Testverzeichnissen bereitstellen. `OPENSAL_CROSS_VOLUME_TEST_DIR` nur für den Testprozess auf das vorhandene zweite Verzeichnis setzen. `.\manage.cmd --test` ausführen und ausdrücklich prüfen, dass der physische Unterfall ausgeführt wurde. Für den gesonderten GUI-Nachweis Quell- und Zielpanel auf verschiedene Testvolumes einstellen. Eine Datei über 16 MiB mit nicht-ACP-fähigem Namen, tiefem Zielpfad und definiertem ADS per F6 verschieben. Dateiliste, Hauptstrom, ADS, Quelle und beabsichtigte Metadaten nach Erfolg prüfen. Kollision, Abbruch, gesperrte Quelle und ein gemischter Batch benötigen unabhängige Testdaten und Vorher-/Nachher-Inventare. Unberührte Nachbarobjekte und die Anzeige bei Teilabschluss gehören zu den Kriterien. Debug und Release separat dokumentieren. Kritisch bleibt der Nachweis, dass bei abgelehnter oder unvollständiger Kopie die beabsichtigte Quelle erhalten bleibt.

---

## SDK-103, Viewer-Auswahl und PictView

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L577-L582)

> Historischer identischer Nachweis: [Originaljournal, Zeile 1421](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1421).

Quellstand am 25.11.2026 ist `8c136b618abe727e92243bd215941afb40bbdbb2`. Die ursprüngliche Befundaufnahme auf `20aeee71` lag vor der produktiven Panel-Integration. Die IDs bleiben erhalten. Die erneute Prüfung trennt den jetzt implementierten Pfad von offenen Aufrufern und Testfällen.

---

## Geprüfte Verträge und Grenzen

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L583-L605)

* `UnicodeViewerV1` enthält unter Packing 4 zwei DWORD und zwei WINAPI-Funktionszeiger. Daraus folgen 16 Byte auf x86 und 24 auf x64. Der Aufrufer stellt die Tabelle. `NegotiateUnicodeViewerV1` leert das Ziel, prüft am lokalen Kandidaten exakt Größe, Version und beide Callbacks und übernimmt ihn bei Erfolg. Die Option erfordert keine Änderung an SDK-103-VTables oder `CFileData`. Die Entwicklerprüfung auf `20aeee71` kompilierte `tools/tests/plugin_unicode_sdk.cpp` auf Windows mit MSVC 14.44.35207, SDK 10.0.26100.0, x64 und x86, jeweils `cl /nologo /W4 /WX /std:c++17 /EHsc /utf-8`, und führte beide Programme aus, je Exit 0. Das war ein Tabellen- und Callbacktest im eigenen Prozess. [Vertrag](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/shared/spl_unicode.h#L18) · [Test](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/tests/plugin_unicode_sdk.cpp#L40)
* Die Hostwrapper prüfen Parameter, `InitDLL` und das Viewerinterface. Bei fehlendem Export liefern sie `ERROR_PROC_NOT_FOUND`, bei zurückgewiesener Tabelle `ERROR_REVISION_MISMATCH`. Query und Callback liegen zwischen `EnterPlugin` und `LeavePlugin`. Die Tabelle wird lokal gehalten. Fachliches FALSE bei erfolgreicher Negotiation liefert Dispatchstatus `ERROR_SUCCESS`. Für die optionale CanView-Diagnose wird der Fehler vor dem Callback auf Erfolg gesetzt und unmittelbar danach gelesen. Erfolgreiche, vom Host zu schließende Lock-Events werden registriert. Ein separater Archiveinstieg in `src/zip.cpp:2619` übergibt `pluginData` und Cache-Lock. Der W-Wrapper reicht bei `viewerData` NULL. Für eine spätere Migration dieses Eintritts sind beide Verträge nötig. [Host](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins1.cpp#L3759) · [Archiveinstieg](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/zip.cpp#L2619)
* Das Dateipanel ermittelt die W-Identität aus seinem Zeilenspeicher oder über eine eindeutige Gegenprüfung im Live-Verzeichnis. `TryMakeExtendedLengthPath` und `GetFileAttributesW` prüfen den gebildeten Pfad vor `ViewWideDiskFile`. Der normale SDK-103-Pfad bleibt für darstellbare Dateinamen verfügbar. Externe ANSI-Viewer und Verlauf haben eigene Grenzen. [Panel](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L953)
* Der Thumbnail-Callback empfängt noch einen ANSI-Pfad. Er prüft Abbruch vor/nach dem Decode und zwischen Blöcken. `WicImageDecoder.cpp` verwendet UTF-16, COM-Smartpointer und ein 256-MiB-Limit für die BGRA-Ausgabe eines Frames. Der synchrone CanView-Probe und das anschließende Laden im Viewerthread dekodieren den ersten Frame getrennt. Durchsatz, Antwortzeit und gesamter Spitzenverbrauch sind ungemessen. Archive, virtuelle FS, SafeFile und Thumbnails benötigen jeweils eigene Identitäts- und Besitzverträge. [Thumbnail](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/thumbs.cpp#L820) · [Decoder](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/WicImageDecoder.cpp)

### WIC-Formatmatrix auf diesem Quellstand

| WIC-Container | Registrierte Endungen | Abgrenzung des Nachweises |
|---|---|---|
| Bitmap | BMP, DIB | Beide Testdateien entstehen mit dem BMP-Encoder. Eine DIB-Datei ohne BMP-Dateikopf ist eine eigene Prüfung. |
| PNG | PNG | Die native Matrix umfasst zusätzlich eine echte Datei an einem langen Pfad. |
| JPEG | JPG, JPEG, JPE | Derselbe WIC-Container wird mit allen drei Endungen geprüft. |
| GIF | GIF | Eingebettete Testdatei. Zeitgesteuerte Animation gehört zur offenen historischen Funktionsparität. |
| TIFF | TIF, TIFF | Beide Endungen und getrennt davon die Auswahl mehrerer Frames prüfen. |
| Icon | ICO | Eingebettete Testdatei, unabhängig von einem WIC-Encoder. |
| JPEG XR | JXR, WDP, HDP | Die Testdaten entstehen über den WMP-Encoder und benötigen den entsprechenden Systemcodec. Encoder- und Decoderbefund getrennt protokollieren. |

Das ergibt 13 Endungen in sieben Containerfamilien. Die F3-Hostgruppe verwendet BMP, PNG, JPEG, GIF, TIFF und ICO. Für JXR/WDP/HDP fehlt darin ein realer F3-Fall. Native Codecprüfungen sichern weder den Thumbnail-Callback des Hosts noch bestehende Benutzerzuordnungen mit zusätzlichen historischen Suffixen. [Matrix](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/tests/pictview_wic_formats.cpp#L209)

<a id="aud-view-0001"></a>

---

## Pluginbestand und Migrationsverträge

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L726-L729)

Quellstand `8c136b618abe727e92243bd215941afb40bbdbb2`, 25.11.2026. Die folgenden fünf Aufgaben gehören zum zentralen Maßnahmenkatalog. Für alle fünf gelten dessen Fortschritts- und Nachweisregeln. Aufwandsschätzungen gelten ab erfüllter Vorleistung, in Personentagen ohne Wartezeiten auf Geräte oder Freigaben.

---

## Was im Quellbaum tatsächlich vorhanden ist

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L730-L774)

`pwsh -NoProfile -File tools/release/Invoke-PluginCoverageInventory.ps1` lieferte unter Windows Exit 0, 34 Module und 408 Operationsfelder. 33 Hauptprojekte liegen in der Solution. WinSCP hat Quellen und kein aktives Hauptprojekt. Das 35. Quellverzeichnis `shared` enthält das SDK. Der Aufruf übergab keine Build-/Stage-Verzeichnisse. Sämtliche binären Nachweise dieses Laufs lauten daher `NOT_CHECKED`. Der historische Stand mit 35 Hauptprojekten lag vor der ausdrücklich genehmigten Entfernung von DemoMenu und DemoPlug in `be11f386`. DemoView ist weiterhin aktiv. [Quellbaseline](../../../tools/release/plugin-source-inventory-baseline.json) · [historische Inventarmatrix](../Plugin-Inventar-und-Testmatrix-5.2.md) · [Migrationspriorität vom 24.11.](../Plugin-Migrationsprioritaet-5.2.md)

Die Tabelle erfasst den SDK-Einstieg jedes Quellmoduls, die zuerst zu prüfende Funktion und die jeweils benötigte Abnahme. Pfade sind relativ zu `src/plugins/<Modul>/`, Zahlen nach dem Dateinamen nennen die Zeile von `SetBasicPluginData`. Die Registrierung und das Quellinventar wurden mit dem vorliegenden Stand verglichen. Der Funktionsname beschreibt die Anwendersicht. Er kann zusätzlich zu den registrierten Funktionsbits über das Plugin-Menü erreichbar sein. Funktionsparität, Build aller Varianten, Drittanbieter-Lifetime und reale Unicode-/Langpfadfähigkeit sind in dieser Breite offen. Die letzte Spalte priorisiert die Arbeit nach den Schnittstellen und den in der historischen Migrationsanalyse benannten Datenflüssen. Sie ist keine Messung der Testabdeckung.

| Modul | Einstieg | Funktion und nächste pluginspezifische Abnahme |
|---|---|---|
| 7zip | 7zip.cpp 173 | Archiv anzeigen, ändern, packen, entpacken. W-Archividentität, Eintragsindex, Fehlerstatus und Inhalt nach Wiederöffnen prüfen. |
| automation | entry.cpp 116 | Automationsmenü und Skripte. BSTR eines ausgewählten Elements über Panel-API und Scriptaufruf verlustfrei prüfen. |
| checksum | checksum.cpp 124 | Hashlisten erzeugen und prüfen. Zwei unterschiedliche Namen mit identischen ACP-Näherungen getrennt zuordnen. |
| checkver | checkver.cpp 140 | Versionsabfrage. Ressourcen und Hilfsdateien aus Unicode-Installationsverzeichnis laden, Offline-Fall separat. |
| dbviewer | dbviewer.cpp 363 | CSV/DBF-Viewer. Dateipfad in UTF-16 und Nutzdaten mit eigener Zeichencodierung unabhängig prüfen. |
| demoview | demoview.cpp 167 | Beispielviewer erhalten. Original-F3, Drop und Thumbnail an langem Pfad charakterisieren. |
| diskmap | DiskMapPlugin/DiskMapPlugin.cpp 306 | Belegung analysieren. Tiefer Baum, Abbruch, richtige Rücknavigation zur ausgewählten Datei. |
| filecomp | filecomp.cpp 95 | Dateivergleich. Zwei lange W-Pfade, Text- und Binärmodus und separater Aufrufpfad über Helper. |
| folders | folders.cpp 99 | Shell-Dateisystem. PIDL und sichtbarer Name müssen zum selben Objekt führen. |
| ftp | ftp.cpp 336 | FTP-Dateisystem und Transfers. Serverkodierung und lokale W-Identität getrennt abnehmen, Abbruch und Resume. |
| ieviewer | ieviewer.cpp 224 | HTML/Markdown-Viewer. Dokument und relative Bildreferenz über korrekt aufgelöste Datei-URL. |
| mmviewer | mmviewer.cpp 299 | Medienmetadaten. Formatparser mit Unicode-Dateipfad und unabhängig codierten Tags. |
| nethood | entry.cpp 172 | Netzwerk-Dateisystem. UNC-/Share-Zuordnung, Netzunterbrechung und erneutes Öffnen. |
| pak | spl/pak.cpp 139 | Archiv anzeigen, ändern, packen und entpacken. Formatbedingte Namensgrenzen beim Packen und lesbares Ergebnis. |
| peviewer | peviewer.cpp 112 | PE-Viewer. Mapping über langen W-Pfad und stabile Ressourcenauswahl. |
| pictview | pictview.cpp 528 | Viewer und WIC. Reale F3-Anzeige, Fenster, Vorschau/Thumbnail und getrennte Abnahme des Exportpfads. |
| portables | entry.cpp 112 | Fähigkeiten aus Pluginobjekt. WPD-Transfer anhand Object-ID, doppelte Anzeigenamen und Trennung vom Gerät. |
| regedt | regedt.cpp 252 | Registry-Dateisystem. Verschiedene W-Schlüssel/-Werte in isoliertem Hive lesen, schreiben und exportieren. |
| renamer | renamer.cpp 219 | Menü für Batch-Rename. Quelle, Vorschau, Kollision, tatsächliches Ziel und Undo in einem Durchlauf prüfen. |
| splitcbn | splitcbn.cpp 101 | Teilen und Zusammenfügen. Teilnamen, bytegleiche Rekombination und Abbruch beim zweiten Teil. |
| tar | tardll.cpp 154 | Archiv lesen, entpacken und Viewer. PAX/GNU-/Legacy-Namen mit unabhängigen Zielnamen prüfen. |
| unarj | unarjspl.cpp 113 | ARJ lesen und entpacken. Geteiltes Archiv und Legacy-Namen in langem Zielverzeichnis. |
| uncab | uncab.cpp 116 | CAB lesen und entpacken. Folge-CAB und FDI-Callback bei langem lokalen Pfad. |
| unchm | unchm.cpp 111 | CHM lesen und entpacken. Container und Archivmitglieder mit unterschiedlichen Namenskonventionen. |
| undelete | undelete.cpp 259 | Wiederherstellungs-Dateisystem. Nur schreibgeschütztes Test-Image als Quelle und isoliertes Ziel, Bytevergleich. |
| unfat | unfat.cpp 120 | FAT-Abbild öffnen und entpacken. LFN, DOS-Alias und korrekte Zielidentität. |
| uniso | uniso.cpp 148 | Image-Archiv und Viewer. ISO/Joliet/UDF-Namensraum und exakte extrahierte Bytes. |
| unlha | unlha.cpp 79 | LHA lesen und entpacken. Archivcodierung und W-Ziel unabhängig vom lokalen ACP testen. |
| unmime | unmime.cpp 103 | Anhänge lesen und extrahieren. Unterschiedliche kodierte Anzeigenamen und eindeutiges Ziel. |
| unole | unole2.cpp 115 | Structured Storage lesen und entpacken. W-Streamnamen bis zum Ziel erhalten. |
| unrar | unrar.cpp 109 | RAR lesen und entpacken. Engine- und Lizenznachweis getrennt vom RAR4/5-Namens- und Passworttest. |
| wmobile | wmobile.cpp 154 | RAPI-Dateisystem. Berechtigtes Testgerät oder Emulator, Langpfadtransfer und Trennungsfall. |
| zip | main.cpp 169 | ZIP anzeigen, ändern, packen, entpacken. Headerkodierung, Panelidentität, Update und SFX separat abnehmen. |
| winscp | salamander/Salamand.cpp 409 | Historische Dateisystemintegration ohne Solution-Hauptprojekt. Build-/Paketaktivierung bedarf einer eigenen Entscheidung. |

<a id="aud-test-plugin-0001"></a>

---

## Fortsetzung

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1203-L1206)

ZIP hat eine belastbare Kurzpfad-Baseline. 7z und Renamer benötigen ihre eigenen Charakterisierungsgruppen. Der ZIP-Alias lässt sich parallel ergänzen. Der 7z-Zählfehler kann parallel bearbeitet werden. ZIP und 7z teilen den Bedarf an einer versionsverhandelten Inhaltsliste für Archive. Die W-Viewer-Schnittstelle deckt deren Eintragsidentitäten nicht ab. Vor ihrer Anbindung sind Ownership, Indexgültigkeit nach Neuladen, Fehlerrückgabe, Win32/x64-Layout und alter Host/neues Plugin gegen neuer Host/altes Plugin schriftlich und im Binärtest festzulegen. Der Renamer benötigt zusätzlich eine identitätsstabile Auswahlübergabe und W-fähige, fehlererhaltende Schreiboperationen. Die übrigen Pluginzeilen sind Arbeitsaufträge für die weitere Inventarprüfung. Deren einzelne Operationen, SDK-Callbacks, Buildvarianten, Exporte und Laufzeitabhängigkeiten müssen vor der jeweiligen Migration noch verifiziert werden.

---

## Inhalt und Herkunft der Release-Pakete

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1207-L1212)

Quellbasis ist `8c136b618abe727e92243bd215941afb40bbdbb2`. Auf `ca113545196a311a98e397d70f8a3c8aafcd28ba` dokumentiert der Übergabestand vier erzeugte Paketdateien sowie je Variante 33 SPLs, 39 kompilierte Sidecars und elf SFX-Sprachpakete. Für diesen auditierten Quellstand liegt hier kein ausgeführter VM-Lauf vor. [Historischer Buildbeleg](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/docs/maintenance/Arbeitsstand-und-Uebergabe.md#L94)

<a id="aud-pkg-0001"></a>

---

## Lebensdauer von pluginverwalteten temporären Kopien

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1286-L1289)

<a id="aud-cache-0001"></a>

---

## F6-Worker und benannte NTFS-Datenströme

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1301-L1304)

<a id="aud-worker-0001"></a>

---

## Plugin-Initialisierung und Vollregression

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1377-L1400)

> Historischer identischer Nachweis: [Originaljournal, Zeile 2328](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2328).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2324](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2324).

**05.12.2026 – Volltest vorzeitig beendet; Release RecycleFile RED.** Nutzertranskript SHA-256 f5a5c47782c95d216b5e16f244aef2dd81cdc49db7af3d0d8624036d92d55630, manage-20261205-124307-772-0edb4a.log, sauberer tracked Source-HEAD 8fec278e2a746f6e7a3265246f8a034bd00cee38 identisch mit Remote. --test-all, alle fünf Environment-Voraussetzungen erfüllt, 511 Planplätze, 111 äußere Testüberschriften, ein expliziter FAIL (Nr. 109), letzte Gesamtlaufzeit 00:07:46.795 ohne äußere Gesamtbilanz/JSON-Bericht; Grund des vorzeitigen Endes nicht belegt. Keine 511/511-Abnahme, keine PASS-Annahme für unprotokollierte Fälle. Vorherige GUI-Treiberregression Nr. 25 PASS einschließlich ReadOnly-Cleanup und Renamer-Modalvertrag, alle 93 PowerShell-Skripte parsen, native Renamer-Kontrakte in vier Konfigurationen (je 21269+419 Checks) PASS, WER-Core-Builds in vier Konfigurationen PASS. Nr. 109 Release RecycleFile: isolierte Konfiguration und Startup, Panel 411 UTF-16-Einheiten, exakte Dateiauswahl vor F8 PASS; nach eigener verifizierter Papierkorb-Bestätigung unerwarteter modaler Dialog Error Changing Directory, IDS_INVALIDESCAPEPATH (konfigurierter Ausweichpfad ungültig), kein belegter Shell-HRESULT oder endgültiger Dateizustand. GUI 2099 ms, 5 Waits, Timing fd5226e1f026453eac93a8655d939058.json; Fall 4859 ms, Exitcode 1, Clipboard restauriert, STA beendet, Diagnosefixture und Screenshot erhalten. Nr. 110 Release RecycleDirectory und Nr. 111 Legacy Find Release RecycleRestore anschließend PASS. Nr. 108 kurzer Datei-Roundtrip PASS. Quellprüfung: Test-SalamanderGui-LongPaths.ps1 Zeile 5121 bricht zu Recht bei unerwartetem Dialog ab; fileswn8.cpp TryUnicodeSingleFileDelete ruft TryRecycleUnicodeFile und bei Erfolg PostChangeOnPathNotification; Verzeichnis-Gegenstück verwendet vergleichbaren Notification-Pfad. fileswn2.cpp ChangeToRescuePathOrFixedDrive erzeugt IDS_INVALIDESCAPEPATH bei syntaktisch ungültigem Rescue-Pfad; mehrere Aufrufstellen, tatsächliche Aufrufkette nicht belegt. fileswn1.cpp CFilesWindowAncestor::CheckPath prüft aktuelle lange W-Pfade bereits mit GetFileAttributesW; daher kein pauschaler ANSI-Fix ohne Nachweis. Die Fixture enthält auch nach Dateientfernung weitere Verzeichnisse, also kein Nachweis einer leeren Ordnerliste. Ursache möglicherweise im Panel-/Refresh-/Snooper-Pfad, nicht nachgewiesen. Keine fachlichen Tests, Konfiguration oder Produktcode spekulativ verändert. Nächster Schritt: erhaltene GUID-Fixture ausschließlich lesend auf Existenz des exakten langen Elternverzeichnisses und der Datei prüfen (keine Wiederherstellung/Löschung alter Daten); Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario RecycleFile gezielt wiederholen, bei Erfolg Debug-Gegenlauf; bei erneuter Reproduktion Aufrufkette der Rescue-Funktion im Produktcode gezielt erfassen. Isolierter Runner baut eigene Test-Binary delta; kein Produktionsrebuild erforderlich. Regulärer Volltest und fünf separate Abnahme-Gates weiterhin offen, ebenso Audit-SACL-Risiko. Kein eigener Windows-Lauf. Release NO-GO; nur Dokumentation.


> Historischer identischer Nachweis: [Originaljournal, Zeile 1425](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1425).

Quellprüfung auf `bf51d3a696bb3e6641ff9df5ded8053ef10bf836`. Das Journal dokumentiert für `1a1b49f799e11d0e544a323fc5b31dec8b263ab1` mit lokalen Änderungen den Lauf `manage-20261125-161357-362-2fca11.log` mit 121 PASS, 11 FAIL und 33 geplanten SKIP. Der anschließende Dokumentationscommit enthält die Auswertung. Für diese Etappe wurde der Originaltranscript nicht unabhängig ausgewertet. [Journaleintrag](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/docs/maintenance/Entwicklungsjournal.md#L917)

| Beobachtung | Beweisgrenze und nächster Nachweis |
| --- | --- |
| Plugin-Initialisierung Debug und Release PASS | Der Host iteriert die konfigurierte Pluginliste, prüft `InitDLL` und zeigt `IDS_PLUGINTESTALLOK` nur nach fehlerfreiem Abschluss. Der Treiber verlangt diese Meldung in einem dem Testprozess zugeordneten Dialog sowie sämtliche aus der Release-Liste ermittelten SPL-Pfade und die UnRAR-DLL im Prozess. Die Abschlussprüfung kontrolliert die Unicode-Fixture. Umfang laut Journal 33 SPLs je Variante. Plugin-Menüfunktionen, Archivoperationen aller Plugins und DLL-Unload sind eigene Abnahmen. |
| Zwei Viewer-Reliability-Fehler | Der Runner prüft per Git auf Änderungen an versionierten Dateien und beendet sich vor den Iterationen. Für diesen Lauf fehlt der Viewer-Verhaltensnachweis. Sauberen Checkout mit eigener Build-Ausgabe verwenden, dann beide Varianten wiederholen. |
| Sieben Clipboard-/Navigationsfehler | Effektiv gemeldete Fehlschläge. Temporärer Clipboardzugriff, Auswahl- oder Pfadidentität und Nachrichtenfolge benötigen je Fall separate Belege. Ein grüner ShellClipboard-Lauf auf früherer SHA erklärt diese Gruppe nicht. |
| Ein Fokusfehler bei offenem Dialog und ein Startfehler bei UnicodeMasks | Hyper-V-Fokusübernahme wurde beobachtet. Eine gemeinsame Ursache für diese beiden oder alle elf Fehler ist offen. Ersten fehlgeschlagenen Schritt, Fensterinhaber und Prozess-Liveness im jeweiligen Testlog abgleichen. Abhängige Schritte nach Abbruch bleiben unausgeführt. Find Release 37/37, Debug 36/37. |

Die reguläre Gegenprobe ist `.\manage.cmd --test-all --test-plugin-load` auf einem ungestörten isolierten Desktop mit sauberem Arbeitsbaum. Die strikten Modul- und Abschlussassertionen, die FAIL-/SKIP-Bilanz und die Blockade nach fehlgeschlagenen Voraussetzungen bleiben erhalten. Diese Audit-Etappe führte statische Prüfungen aus.

<a id="aud-gui-0001"></a>

---

## Paketprüfung auf bf51d3a6

> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1411-L1424)

**Prüfstand `bf51d3a696bb3e6641ff9df5ded8053ef10bf836`, AUD-PKG-0001, PKG-01 bis PKG-04.** Die unabhängige Positivliste ist implementiert. Die verbleibende Abnahme umfasst das aus diesem Build erzeugte Release und die saubere VM. Die ursprüngliche Beschreibung einer gänzlich fehlenden Liste gilt für den früheren Auditstand.

| Grenze | Statischer Vertrag und ausgeführte Prüfung | Verbleibender Nachweis |
| --- | --- | --- |
| Sollbestand → Staging | Die unabhängig versionierte TSV enthält 120 Build-, 149 Source-, zehn Runtime-Einträge und das generierte Stammmanifest. Diese Mengen wurden aus der Datei gezählt. Der Parser prüft die fünf Spalten, den Release-Kontext, relative Identitäten, Eindeutigkeit und das einzige zulässige generierte Manifest. Der Stage-Prüfer gleicht die tatsächliche Dateimenge ab und vergleicht für jede nicht generierte Datei den SHA-256 mit dem deklarierten Ursprung. | Eine weitere Quelle oder ein neuer Sidecar muss einen begründeten Listeneintrag erhalten. Ein bestandener Mengentest beurteilt die fachliche Auswahl der Dateien nur gegen diesen Stand. |
| UnRAR-Quelle → Laufzeit-DLL | Der Build verlangt den gepinnten SHA-256 des Archivs von Version 7.2.7 vor dem Entpacken, ein frisches Arbeitsverzeichnis, den bekannten Lizenzhash und einen Release-x64-Rebuild des Upstream-Projekts. DLL und Lizenz werden in beiden Varianten gegen die unmittelbar zuvor geprüfte Kopie verglichen. | Bei bewusst wiederverwendetem Buildoutput prüft `Assert-UnrarRuntime` PE-Architektur und Lizenz. Die spätere Stage-Prüfung vergleicht Bytes gegen das Buildverzeichnis. Der Wiederverwendungspfad belegt für sich allein keine vorausgegangene Kompilierung aus dem benannten Quellarchiv. Für den Freigabebeleg den frischen Build mit Quell-SHA, Werkzeugversion und erzeugtem DLL-Hash dokumentieren. |
| Staging → ausgeliefertes Paket | Für die Release-Variante läuft die Herkunftsprüfung vor der Manifestbildung. Die Pipeline extrahiert das erstellte Archiv in ein separates Verzeichnis, prüft es mit `-RequireReleasePayload` und vergleicht sein Manifest mit dem der geprüften Stage. Im installierten Bestand akzeptiert der Pfadvergleich außerdem genau ein zueinander passendes Inno-Uninstaller-Paar. | Runtime-Initialisierung und manueller UnRAR-Lesetest sind im Journal zu `1a1b49f7` dokumentiert. Clean-VM-Start, Installation/Deinstallation sowie RAR4/RAR5 einschließlich Varianten und exakter Ausgabeidentitäten bleiben eigene Abnahmen. |

Im Audit wurden Archive weder heruntergeladen noch entpackt und keine Installer gestartet. Dem ersten Paketdurchgang ist kein neuer Laufzeitfehler hinzuzufügen. [Positivliste](../../../tools/release/Release-Payload.tsv) · [Buildvertrag](../../../tools/release/Build-Helpers.ps1) · [Stage-Prüfung](../../../tools/release/Package-Helpers.ps1) · [Paketpipeline](../../../tools/release/Update-Build-Test-Package.ps1)

<a id="aud-shell-0001"></a>
