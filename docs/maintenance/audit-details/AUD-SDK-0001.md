# Auditdetail – AUD-SDK-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-sdk-0001); [Gruppenindex](SDK.md#aud-sdk-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SDK.md?plain=1#L7-L29), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/SDK.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-sdk-0001"></a>

## AUD-SDK-0001 – W-Viewer im ursprünglichen Find-Ergebnis verwenden

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 8d67f744: echter W-Find-Viewer Release RED→GREEN, Debug/Release je 1/0/0, Textviewer-Gegenproben 4/4, vier Hostbuilds. Ursprünglicher Teilbefund VERIFIED. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).
- **Offen / nächster fachlicher Schritt:** W-Viewer-Integration erhalten; neue Titelregression, gemischte SPLs, x86 und Archiv-/FS-Cache-Verträge separat (AUD-TEST-PICTVIEW-0001). [Abnahmevertrag WIC-07](../abnahme-details/WIC-07.md#wic-07).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-sdk-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 704–717](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L704-L717). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1627](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).

**P1 · REQUIREMENT_GAP · OPEN · ADVANCED · A0/A1/A2/A6 · UP-02, FIND-04, WIC-07.** Schätzung 1–2 Tage für Find-Integration nach Testvorbereitung. Risiko hoch bei fehlerhaftem ANSI-Fallback. Die Panelhälfte ist produktiv vorhanden. Die Restaufgabe betrifft `OnViewFile`, die synchrone Fensterübergabe und `ViewWideFindResult`.

Find prüft die ursprüngliche Datei mit `IsExactFindResult` und übergibt Pfad, Name, SourceUID und Index per `WM_USER_VIEWFINDRESULTW`. Der Empfänger ruft `ViewWideFindResult` auf. Dort funktioniert der interne Viewer, jedes andere passende Ziel beendet die Suche mit der vorhandenen Unicode-Warnung. Das gilt auch bei installiertem, geeignetem PictView. Beim darstellbaren Find-Treffer erreicht `wideFindPath` den internen Viewer, während die alte Plugin-Methode den Legacy-Namen erhält. [Find-Ergebnis](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/finddlg1.cpp#L2526) · [Empfänger](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswnb.cpp#L878) · [Ablehnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1361)

1. Nach RED aus AUD-TEST-PICTVIEW-0001 die gemeinsame W-Dispatchfunktion aus dem Disk-Pfad nutzen. Dazu validierten Vollpfad und Namen kopieren, Extended-Pfad mit `TryMakeExtendedLengthPath` erstellen und Fehler vor Dispatch melden. Originalpfad für internen Viewer, Extended-Pfad für W-Plugin, korrekte Alternativliste und unveränderte SourceUID/Index übergeben. Die temporäre `COpenWideFindViewerData` lebt bis Ende von SendMessage. Referenzen dürfen nicht in die asynchrone Verarbeitung gelangen.
2. Vorab den Statusfall aus AUD-VIEW-0002 integrieren. Die bisherige Auswahl des internen Viewers erhalten. Keine schmale Umwandlung des Find-Pfades und keine Einfügung eines Ersatznamens in den Verlauf. Archiv-/FS-Viewer mit eigenen Cache- und `viewerData`-Verträgen bleiben separate Arbeit.
3. GREEN erfordert erfolgreiche Find-F3-Öffnung des identischen Bildes, korrekte Abweisung eines verschwundenen Treffers ohne Pluginaufruf sowie alle Positiv-/Negativfälle aus AUD-TEST-PICTVIEW-0001. Vor Abnahme die neue Quell-SHA und GUI-Ergebnisse pro Variante eintragen.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SDK.md?plain=1#L21; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-SDK-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SDK.md?plain=1#L23-L29). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [4 historische Fundstelle(n), Originalzeilen 25–28](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SDK.md?plain=1#L25-L28).
