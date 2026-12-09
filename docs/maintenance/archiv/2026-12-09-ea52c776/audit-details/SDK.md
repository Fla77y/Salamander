# Audit-Details – SDK

> Führender Aufgabenindex: [Code-Audit](../Code-Audit-und-Massnahmenkatalog-5.2.md). Nur passende Karten und Fundstellen lesen. [Archivindex](../archiv/INDEX.md).

<a id="aud-sdk-0001"></a>

## AUD-SDK-0001 – W-Viewer im ursprünglichen Find-Ergebnis verwenden

> Vollständige ursprüngliche Karte: [Zeilen 704–717](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L704-L717). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1627](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).

**P1 · REQUIREMENT_GAP · OPEN · ADVANCED · A0/A1/A2/A6 · UP-02, FIND-04, WIC-07.** Schätzung 1–2 Tage für Find-Integration nach Testvorbereitung. Risiko hoch bei fehlerhaftem ANSI-Fallback. Die Panelhälfte ist produktiv vorhanden. Die Restaufgabe betrifft `OnViewFile`, die synchrone Fensterübergabe und `ViewWideFindResult`.

Find prüft die ursprüngliche Datei mit `IsExactFindResult` und übergibt Pfad, Name, SourceUID und Index per `WM_USER_VIEWFINDRESULTW`. Der Empfänger ruft `ViewWideFindResult` auf. Dort funktioniert der interne Viewer, jedes andere passende Ziel beendet die Suche mit der vorhandenen Unicode-Warnung. Das gilt auch bei installiertem, geeignetem PictView. Beim darstellbaren Find-Treffer erreicht `wideFindPath` den internen Viewer, während die alte Plugin-Methode den Legacy-Namen erhält. [Find-Ergebnis](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/finddlg1.cpp#L2526) · [Empfänger](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswnb.cpp#L878) · [Ablehnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1361)

1. Nach RED aus AUD-TEST-PICTVIEW-0001 die gemeinsame W-Dispatchfunktion aus dem Disk-Pfad nutzen. Dazu validierten Vollpfad und Namen kopieren, Extended-Pfad mit `TryMakeExtendedLengthPath` erstellen und Fehler vor Dispatch melden. Originalpfad für internen Viewer, Extended-Pfad für W-Plugin, korrekte Alternativliste und unveränderte SourceUID/Index übergeben. Die temporäre `COpenWideFindViewerData` lebt bis Ende von SendMessage. Referenzen dürfen nicht in die asynchrone Verarbeitung gelangen.
2. Vorab den Statusfall aus AUD-VIEW-0002 integrieren. Die bisherige Auswahl des internen Viewers erhalten. Keine schmale Umwandlung des Find-Pfades und keine Einfügung eines Ersatznamens in den Verlauf. Archiv-/FS-Viewer mit eigenen Cache- und `viewerData`-Verträgen bleiben separate Arbeit.
3. GREEN erfordert erfolgreiche Find-F3-Öffnung des identischen Bildes, korrekte Abweisung eines verschwundenen Treffers ohne Pluginaufruf sowie alle Positiv-/Negativfälle aus AUD-TEST-PICTVIEW-0001. Vor Abnahme die neue Quell-SHA und GUI-Ergebnisse pro Variante eintragen.

<a id="aud-plugin-pictview-0001"></a>

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [04.12.2026 – J-20261204-11 (AUD-SDK-0001 / AUD-TEST-PICTVIEW-0001 / FIND-04 / UP-02 / WIC-07; A0/A1/A2/A6/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627)
- [08.12.2026 – Optionale W-Viewer-Navigation V2 und PictView-Anbindung (AUD-PLUGIN-PICTVIEW-0007, AUD-SDK-0001, WIC-05/06, UP-06; A0/A1/A2/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2554)
- [04.12.2026 – J-20261204-11 (AUD-SDK-0001 / AUD-TEST-PICTVIEW-0001 / FIND-04 / UP-02 / WIC-07; A0/A1/A2/A6/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L648)
- [08.12.2026 – Optionale W-Viewer-Navigation V2 und PictView-Anbindung (AUD-PLUGIN-PICTVIEW-0007, AUD-SDK-0001, WIC-05/06, UP-06; A0/A1/A2/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1716)
