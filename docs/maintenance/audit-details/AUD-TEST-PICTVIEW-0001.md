# Auditdetail – AUD-TEST-PICTVIEW-0001

> A12/3: 27 historische Verweiszeilen und 0 wortgleiche Mehrfachnachweise zusammengefasst. Vollständige ursprüngliche Reihenfolge und Linkziele: [Originalkarte](../archiv/2026-12-09-18435806/audit-details/AUD-TEST-PICTVIEW-0001.md) · [fester Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/audit-details/AUD-TEST-PICTVIEW-0001.md). Aktuelle Verträge, Restrisiken und eigenständige Nachweise bleiben verbindlich; Archiv gezielt bei Bezug lesen. Keine Statusänderung.

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-pictview-0001); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-test-pictview-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L7-L106), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-test-pictview-0001"></a>

## AUD-TEST-PICTVIEW-0001 – W-Viewer aus Find und Verhalten mehrerer Kandidaten absichern

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** Panel-F3 auf cc0b8abf belegt; Find-F3 ViewPictView auf 8d67f744 Debug/Release je 1/0/0, stale-Treffer geprüft. 08.12. wiederhergestellter Titelvertrag im Test angepasst, neuer Lauf nicht belegt. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).
- **Offen / nächster fachlicher Schritt:** Volltest a67c3589 14 Host-/Plugin-Fokus-REDs; gezielt 14/14 GREEN auf 7c88f549, Edit-Fokus und abgesicherter Escape jeweils tatsächlich beobachtet; persistenter Command Line Focused mögliche Zustandsquelle, konkrete Schreibursache offen ([Journal](../Entwicklungsjournal.md#nachweis-2026-12-09-pictview-fokus-green)). Echte gemischte Kandidatenmatrix, F3/Alt-F3, x86-Viewer, aktuelle Titelfeld-/Pixel-/Pfad-/Cleanup-Regressionsfälle prüfen; keine Wiederholung alter REDs ohne HEAD-Abgleich. [Abnahmevertrag WIC-02](../abnahme-details/WIC-02.md#wic-02).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-pictview-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 634–703](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L634-L703). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – Panel-F3 und Find-Titelvertrag korrigiert (FIND-04, WIC-02/07; IMPLEMENTED_UNVERIFIED).** Quellabgleich auf `29c4e86aa5c2fdfe4d8051df8890fefef995aa42` mit `WicNativeViewer.cpp::ViewerTitle`, `DisplaySource` und dem wiederhergestellten `IDS_TITLE`. Die frühere Gleichheit der gesamten Caption mit dem Pfad ist nach Wiederherstellung der Originalanzeige veraltet. Die Tests vergleichen jetzt das vollständige Pfadfeld einschließlich der Grenze zur erwarteten Rastergröße ordinal. PID, Fensterklasse, geladenes SPL, Quellbytes und Schließen bleiben Teil der Hostprüfung. Der Find-Fall verweigert mehrdeutige Fenster und prüft beim veralteten Treffer, dass überhaupt kein WIC-Fenster geöffnet wird. Konkurrierende Viewer und x86-Host bleiben offen. Windows-Ausführung zurückgestellt.

**04.12.2026 – GUI-Session --check nach Fensterdiagnostik-Erweiterung GREEN (MGMT-03 / QA-03; A4/A8/A10). Nutzerkonsole: git pull --ff-only origin bugfix/v5.2 Already up to date; Remote-HEAD 97c988fd48ec77854175080cf454b58cb1742c68 geprüft, Treiberblob 823c9542277612ba3da4548c1c11197c82cc3d00 entspricht Adapter-Pin. --check meldet PASS für Ergebnisreporting, JSON-Zähler und Prozessidentitäten (synthetische PASS/FAIL/BLOCKED-Fälle beabsichtigt), live stdout/stderr inklusive Schlusszeilen und ursprünglichem Worker-Exitcode, LF/CRLF sowie fehlende/mehrdeutige Adapteranker, Adapter-Parsing und Matrix Renamer=124, 7-Zip=18, ZIP mutations=4. Lokaler HEAD und Exitcode nicht separat ausgegeben; kein eigener Windows-Lauf. --check startet keinen Salamander und kompiliert/erprobt die neue native Fensterdiagnose nicht; Release-Gesamtlauf und Diagnose im Fehlerfall weiterhin ausstehend. Nächster Schritt .\manage-gui-session.ps1 --test-all --release; Ziel 167 PASS / 0 FAIL / 19 erwartete BLOCKED / 1 Start; bei Fehler vollständiges Fallprotokoll mit GUI diagnostics. Kein Rebuild, keine Produkt-/Test-/Runneränderung, keine Gap-ID geschlossen.**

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
