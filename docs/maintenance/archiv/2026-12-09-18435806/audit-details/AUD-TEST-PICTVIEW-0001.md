# Auditdetail – AUD-TEST-PICTVIEW-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-pictview-0001); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-test-pictview-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L7-L106), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-test-pictview-0001"></a>

## AUD-TEST-PICTVIEW-0001 – W-Viewer aus Find und Verhalten mehrerer Kandidaten absichern

> Vollständige ursprüngliche Karte: [Zeilen 634–703](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L634-L703). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – Panel-F3 und Find-Titelvertrag korrigiert (FIND-04, WIC-02/07; IMPLEMENTED_UNVERIFIED).** Quellabgleich auf `29c4e86aa5c2fdfe4d8051df8890fefef995aa42` mit `WicNativeViewer.cpp::ViewerTitle`, `DisplaySource` und dem wiederhergestellten `IDS_TITLE`. Die frühere Gleichheit der gesamten Caption mit dem Pfad ist nach Wiederherstellung der Originalanzeige veraltet. Die Tests vergleichen jetzt das vollständige Pfadfeld einschließlich der Grenze zur erwarteten Rastergröße ordinal. PID, Fensterklasse, geladenes SPL, Quellbytes und Schließen bleiben Teil der Hostprüfung. Der Find-Fall verweigert mehrdeutige Fenster und prüft beim veralteten Treffer, dass überhaupt kein WIC-Fenster geöffnet wird. Konkurrierende Viewer und x86-Host bleiben offen. Windows-Ausführung zurückgestellt.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1627](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1589](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1589).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1585](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1585).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1581](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1581).

**04.12.2026 – GUI-Session --check nach Fensterdiagnostik-Erweiterung GREEN (MGMT-03 / QA-03; A4/A8/A10). Nutzerkonsole: git pull --ff-only origin bugfix/v5.2 Already up to date; Remote-HEAD 97c988fd48ec77854175080cf454b58cb1742c68 geprüft, Treiberblob 823c9542277612ba3da4548c1c11197c82cc3d00 entspricht Adapter-Pin. --check meldet PASS für Ergebnisreporting, JSON-Zähler und Prozessidentitäten (synthetische PASS/FAIL/BLOCKED-Fälle beabsichtigt), live stdout/stderr inklusive Schlusszeilen und ursprünglichem Worker-Exitcode, LF/CRLF sowie fehlende/mehrdeutige Adapteranker, Adapter-Parsing und Matrix Renamer=124, 7-Zip=18, ZIP mutations=4. Lokaler HEAD und Exitcode nicht separat ausgegeben; kein eigener Windows-Lauf. --check startet keinen Salamander und kompiliert/erprobt die neue native Fensterdiagnose nicht; Release-Gesamtlauf und Diagnose im Fehlerfall weiterhin ausstehend. Nächster Schritt .\manage-gui-session.ps1 --test-all --release; Ziel 167 PASS / 0 FAIL / 19 erwartete BLOCKED / 1 Start; bei Fehler vollständiges Fallprotokoll mit GUI diagnostics. Kein Rebuild, keine Produkt-/Test-/Runneränderung, keine Gap-ID geschlossen.**

- [Historischer Eintrag: 04.12.2026 – GUI-Fehlerdiagnostik beider Runner erweitert (MGMT-03 / QA-03; A4/A8/A10). Nutzer-Screenshot des Release-DotfileExtension-Fehlers zeigt beide …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L23) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Release-Session DotfileExtension: Einzelprotokolle grenzen Fehler auf vorbereitenden Panelreset ein (MGMT-03 / QA-03; A4/A8/A10). Nutzer überm …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L25) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – GUI-Session --test-all --release: Renamer DotfileExtension / Hostzustand RED (MGMT-03 / QA-03 / UP-03 / AUD-TEST-PLUGIN-0001; A4/A8/A10). Nutz …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L27) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – GUI-Session: Gesamtlaufzeit in der Konsolenausgabe (A4/A10, MGMT-03 / QA-03). Nutzerauftrag: am Ende von manage-gui-session.ps1 die Gesamtlauf …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L29) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – GUI-Session --test-all --debug: alle ausführbaren Planplätze GREEN (A4/A8/A10; MGMT-03 / QA-03 / UP-03 / AUD-TEST-PLUGIN-0001). Nutzer-JSON SH …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L31) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – GUI-Session: Debug und gemeinsame Release-Regression GREEN; verbindliche Synchronisationspflicht (A4/A8/A10, MGMT-03 / QA-03 / UP-03 / AUD-TES …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L33) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7z-Session-Negativdialog: Release-Gegenlauf GREEN (UP-03 / MGMT-03 / QA-03 / AUD-TEST-PLUGIN-0001; A8/A10). Nutzerprotokoll SHA-256 22fc089c54 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L35) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Unicode-Archivnavigation bestätigt; 7z-Session-Negativdialog (UP-03 / MGMT-03 / QA-03 / AUD-TEST-PLUGIN-0001; A8/A10). Nutzerprotokoll SHA-256 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L37) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Unicode-Archiv: Textpfadnavigation aus dem Archivpanel (UP-03 / MGMT-03 / QA-03 / AUD-TEST-PLUGIN-0001; A0/A1/A8/A10). Nutzerprotokoll SHA-256 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L39) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – ZIP-Replace-Sharing: Debug-Gegenlauf GREEN (AUD-TEST-PLUGIN-0001 / AUD-PLUGIN-ZIP-0001 / UP-03 / MGMT-03 / QA-03; A8/A10). Nutzerprotokoll SHA …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L41) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – ZIP-Replace-Sharing: Windows-Gegenlauf GREEN (AUD-TEST-PLUGIN-0001 / AUD-PLUGIN-ZIP-0001 / UP-03 / MGMT-03 / QA-03; A8/A10). Nutzerprotokoll S …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L43) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – ZIP-Replace-Sharing und GUI-Sitzung (AUD-TEST-PLUGIN-0001 / AUD-PLUGIN-ZIP-0001 / UP-03 / MGMT-03 / QA-03; A0/A8/A10). Nutzergegenlauf nach Fa …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L45) — vollständigen Wortlaut bei Bezug lesen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1577](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1577).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1573](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1573).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1569](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1569).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1565](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1565).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1561](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1561).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1557](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1557).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1553](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1553).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1549](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1549).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1545](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1545).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1541](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1541).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1537](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1537).

**P2 · TEST_GAP · READY · STANDARD · A0/A1/A2/A6/A7/A8 · UP-02, FIND-04, WIC-02, WIC-07.** Schätzung 1–3 Tage. Unabhängige RED-Vorbereitung. Die ursprüngliche Teilaufgabe Panel-F3 ist auf `cc0b8abf` belegt. Das offene Risiko liegt in der Übertragung dieses Nachweises auf weitere Eintrittspfade.

Der Opt-in `--test-plugin-pictview-unicode` erzeugt ein echtes PNG mit CJK und Supplementary-Zeichen in tiefen ASCII-Eltern. Er prüft ein eigenes WIC-Fenster, exakten Titel, unveränderte Bytes und das Schließen. Er öffnet das Bild aus dem Dateipanel. Die getestete SHA und der beobachtete Pfad stehen unten. Find verwendet einen separaten Dispatcher. Tests für konkurrierende Viewer und x86-SPL-Aufruf bleiben offen. [Fixture](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/release/tests/Test-PictView-Host.ps1#L343) · [Assertions](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/release/tests/Test-PictView-Host.ps1#L626)

1. Von der bewährten PNG-Fixture zwei verschiedenfarbige Bilder mit verschiedenen exakten W-Namen ableiten. Die isolierte Legacy-Suche aus dem bestehenden GUI-Runner auslösen, Ergebniszeile über W-Identität bestimmen, dann F3 und Alt-F3 mit definierter Viewerreihenfolge senden.
2. Erwartet werden WIC-HWND im gestarteten Host, passender Modulpfad, exakter Titel, unterscheidbarer dargestellter Inhalt, stabile Quellhashes und geordnetes Schließen. Positivfall für internen Viewer erhalten. Die negativen Kandidaten aus AUD-VIEW-0001/0002 im separaten Testprofil prüfen. RED im Find-Fall ist die Ablehnung vor PictView.
3. Find-GUI-Erweiterung und Testergebnis beim vorhandenen Legacy-Find-Runner und in der Registry einordnen. Nach Integration `.\manage.cmd --test-gui-legacy-find --debug`, dann `--release`, `.\manage.cmd --test-plugin-pictview-unicode --debug` und `--release` ausführen. Geplante Opt-ins separat ausweisen. Die vorhandenen Panelassertionen bleiben die Regression für den bereits akzeptierten Pfad.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L77; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-TEST-PICTVIEW-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L79-L106). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [21 historische Fundstelle(n), Originalzeilen 81–101](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L81-L101).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L105; kanonische ID-Anker im Gruppenindex. -->
