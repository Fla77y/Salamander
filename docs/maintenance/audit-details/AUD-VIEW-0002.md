# Auditdetail – AUD-VIEW-0002

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-view-0002); [Gruppenindex](VIEW.md#aud-view-0002); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L32-L52), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/VIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-view-0002"></a>

## AUD-VIEW-0002 – Fehlender optionaler Export beendet die automatische W-Viewer-Suche

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** c4675e26: automatischer W-Dispatch setzt Suche nur bei ERROR_PROC_NOT_FOUND fort; extrahierter Kontrollfluss RED→GREEN, vier Builds PASS, kein echter gemischter Hostlauf. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).
- **Offen / nächster fachlicher Schritt:** Echte Alt-/W-SPL-Reihenfolge und erschöpfte Liste, inkompatible Tabellen, explizite IDs und fachliche Ablehnung; kein verlustbehafteter ANSI-Fallback. [Abnahmevertrag WIC-07](../abnahme-details/WIC-07.md#wic-07).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-view-0002); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 620–633](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L620-L633). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1623](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).

**P1 · CONFIRMED_STATIC · READY · STANDARD · A0/A1/A2 · UP-02, WIC-07.** Risiko mittel. Geschätzt 1 Tag für Selektor und eine isolierte Hostregression. Kontext `ViewWideDiskFile`, `TryCanViewFileW` und Testkonfiguration. Umsetzung vor Wiederverwendung des Selektors im Find-Fenster.

Bei ausschließlich weiter Disk-Identität und zwei passenden Masken kann ein alter SDK-103-Viewer vor PictView stehen. Liefert dessen Exportauflösung `ERROR_PROC_NOT_FOUND`, beendet `break` die ganze Liste. Der nachfolgende W-fähige Kandidat wird nie geprüft. Bei fachlichem FALSE eines gültigen W-Callbacks wird hingegen weitergesucht. Der Benutzer sieht im ersten Fall die gespeicherte Diagnose. Der Kontrollfluss ist statisch eindeutig. Eine Ausführung dieser Zweierkonfiguration fehlt. [Schleife](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1317) · [Unterscheidung der Statuscodes](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins1.cpp#L3772)

1. Eine isolierte Liste mit altem Plugin ohne optionalen Export und W-fähigem Testviewer einrichten. Derselbe Unicode-PNG-Pfad muss auf beide Masken passen. Zusätzlich nur altes Plugin, umgekehrte Reihenfolge, ausdrücklich per ID gewähltes altes Plugin, fachliche Ablehnung, ungültige Tabelle und fehlgeschlagene Initialisierung prüfen.
2. Nur bei der automatischen Auswahl und dem eindeutigen Status `ERROR_PROC_NOT_FOUND` die nächste W-geeignete Konfiguration prüfen. Diagnose für erschöpfte Liste erhalten. Bei ausgewählter ID, inkompatibler Tabelle oder Initialisierungsfehler die vorhandene Fehlermeldung erhalten. Niemals denselben W-Pfad über eine ANSI-Übergabe erneut öffnen.
3. RED ist die Diagnose vor dem zweiten Kandidaten. GREEN verlangt genau einmal dessen W-Open, null ANSI-Opens bei allen nichtdarstellbaren Namen und unveränderte Diagnose bei vollständig erschöpfter Liste. Fixture über bestehenden PictView-Opt-in ausführen, Debug/Release x64, anschließend x86 mit passender Host-/SPL-Kombination.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L46; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-VIEW-0002](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L48-L52). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [2 historische Fundstelle(n), Originalzeilen 50–51](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L50-L51).
