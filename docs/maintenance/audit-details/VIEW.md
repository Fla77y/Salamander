# Audit-Details – VIEW

> Führender Aufgabenindex: [Code-Audit](../Code-Audit-und-Massnahmenkatalog-5.2.md). Nur passende Karten und Fundstellen lesen. [Archivindex](../archiv/INDEX.md).

<a id="aud-view-0001"></a>

## AUD-VIEW-0001 – Abgelehnter SDK-103-Viewer bleibt als Auswahl erhalten

> Vollständige ursprüngliche Karte: [Zeilen 606–619](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L606-L619). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1623](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).

**P1 · CONFIRMED_STATIC · READY · STANDARD · A0/A8 · A0-01.** Risiko mittel, falscher Viewer und unzutreffender Verlauf. Schätzung 0,5–1,5 Tage. Minimaler Kontext sind `ViewFileInt`, SDK-103-`CanViewFile` und sein Hosttest. Unabhängig vom W-Dispatch.

Bei automatischer Auswahl eines passenden Maskeneintrags setzt `ViewFileInt` den endgültigen Zeiger auf den Kandidaten. Nach abgelehntem `CanViewFile` überspringt `continue` den Rest der Iteration. Ohne weiteren akzeptierten Treffer bleibt der Kandidat gesetzt, erreicht den Verlauf und später den produktiven `ViewFile`-Aufruf. Die Auswahl nach ausdrücklich angegebener Handler-ID hat einen eigenen Vertrag. [Zuweisung und Ablehnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1456) · [Öffnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1604) · [SDK](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/shared/spl_view.h#L60)

1. Im Testhost einen alten Viewer mit zählendem CanView/View und eine kurze ASCII-Datei verwenden. Normal- und Alternativliste jeweils mit genau einem Ablehner, Ablehner vor akzeptierendem Kandidaten und ohne Maskentreffer prüfen. Die ausdrückliche Handler-ID getrennt charakterisieren.
2. RED ist ein Öffnungsversuch für den abgelehnten letzten Kandidaten. Nur den automatischen Pfad ändern. Erst den lokalen Kandidaten prüfen, dann bei Akzeptanz den endgültigen Zeiger setzen. Gültige Listenreihenfolge und explizite ID erhalten. Ist kein Kandidat übrig, soll der bestehende Pfad für fehlenden Viewer greifen.
3. GREEN verlangt null View-Aufrufe und null neue Verlaufszeilen für den Ablehner sowie genau eine Öffnung des akzeptierenden Kandidaten. Ergänzung beim bestehenden Hostrunner registrieren. Native Teile über `.\manage.cmd --test`, Hostmatrix über Debug/Release ausführen. Bestehende SDK-103-Plugins, UI und Maskensyntax beibehalten.

<a id="aud-view-0002"></a>

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [04.12.2026 – J-20261204-10 (AUD-VIEW-0001 / AUD-VIEW-0002 / A0-01 / UP-02 / WIC-07; A0/A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623)
- [04.12.2026 – J-20261204-10 (AUD-VIEW-0001 / AUD-VIEW-0002 / A0-01 / UP-02 / WIC-07; A0/A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L649)

---

<a id="aud-view-0002"></a>

## AUD-VIEW-0002 – Fehlender optionaler Export beendet die automatische W-Viewer-Suche

> Vollständige ursprüngliche Karte: [Zeilen 620–633](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L620-L633). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1623](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).

**P1 · CONFIRMED_STATIC · READY · STANDARD · A0/A1/A2 · UP-02, WIC-07.** Risiko mittel. Geschätzt 1 Tag für Selektor und eine isolierte Hostregression. Kontext `ViewWideDiskFile`, `TryCanViewFileW` und Testkonfiguration. Umsetzung vor Wiederverwendung des Selektors im Find-Fenster.

Bei ausschließlich weiter Disk-Identität und zwei passenden Masken kann ein alter SDK-103-Viewer vor PictView stehen. Liefert dessen Exportauflösung `ERROR_PROC_NOT_FOUND`, beendet `break` die ganze Liste. Der nachfolgende W-fähige Kandidat wird nie geprüft. Bei fachlichem FALSE eines gültigen W-Callbacks wird hingegen weitergesucht. Der Benutzer sieht im ersten Fall die gespeicherte Diagnose. Der Kontrollfluss ist statisch eindeutig. Eine Ausführung dieser Zweierkonfiguration fehlt. [Schleife](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1317) · [Unterscheidung der Statuscodes](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins1.cpp#L3772)

1. Eine isolierte Liste mit altem Plugin ohne optionalen Export und W-fähigem Testviewer einrichten. Derselbe Unicode-PNG-Pfad muss auf beide Masken passen. Zusätzlich nur altes Plugin, umgekehrte Reihenfolge, ausdrücklich per ID gewähltes altes Plugin, fachliche Ablehnung, ungültige Tabelle und fehlgeschlagene Initialisierung prüfen.
2. Nur bei der automatischen Auswahl und dem eindeutigen Status `ERROR_PROC_NOT_FOUND` die nächste W-geeignete Konfiguration prüfen. Diagnose für erschöpfte Liste erhalten. Bei ausgewählter ID, inkompatibler Tabelle oder Initialisierungsfehler die vorhandene Fehlermeldung erhalten. Niemals denselben W-Pfad über eine ANSI-Übergabe erneut öffnen.
3. RED ist die Diagnose vor dem zweiten Kandidaten. GREEN verlangt genau einmal dessen W-Open, null ANSI-Opens bei allen nichtdarstellbaren Namen und unveränderte Diagnose bei vollständig erschöpfter Liste. Fixture über bestehenden PictView-Opt-in ausführen, Debug/Release x64, anschließend x86 mit passender Host-/SPL-Kombination.

<a id="aud-test-pictview-0001"></a>

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [04.12.2026 – J-20261204-10 (AUD-VIEW-0001 / AUD-VIEW-0002 / A0-01 / UP-02 / WIC-07; A0/A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623)
- [04.12.2026 – J-20261204-10 (AUD-VIEW-0001 / AUD-VIEW-0002 / A0-01 / UP-02 / WIC-07; A0/A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L649)
