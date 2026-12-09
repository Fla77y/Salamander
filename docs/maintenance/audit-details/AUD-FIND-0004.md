# Auditdetail – AUD-FIND-0004

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0004); [Gruppenindex](FIND.md#aud-find-0004); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L151-L176), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-find-0004"></a>

## AUD-FIND-0004 – Focus File bindet das Trefferverzeichnis an ANSI

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 65f43da3 Debug-x64 FocusUnicodeParent 39/39 PASS, einschließlich nicht-ACP-Elternpfad; Auditstatus bleibt IMPLEMENTED_UNVERIFIED für gesamte Matrix. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-FIND-0004.md?plain=1#L11).
- **Offen / nächster fachlicher Schritt:** Release, weitere real navigierbare Elternpfade und Negativfälle fehlender Treffer/nicht navigierbarer Pfade, ursprüngliche Focus-Aktion und W-Identität belegen. [Abnahmevertrag FIND-04](../abnahme-details/FIND-04.md#find-04).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0004); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1639–1648](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1639-L1648). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · STANDARD · A0/A1/A2/A6/A8/A10 · FIND-04, UP-06.** Historischer Befund auf `5295096829b2cca1af02d5cc1c6aed0020fd4ae3`, am HEAD `03a545d47e9e9edbf230f81aa6a4e74bc00178db` bestätigt. Umsetzung und neuer GUI-Fall FocusUnicodeParent: Debug-x64 39/39 PASS auf `65f43da367dd1b14634ee4850780a3dbbb637760`, einschließlich verlustbehafteter ACP-Elternverzeichnisse. Session-Adapter --check PASS; Release-Gegenlauf und Volumes ohne verifizierten Zugang weiterhin offen.

- **Befund.** Der Suchworker speichert Verzeichnis und Blattname als UTF-16-Trefferidentität. Ist die Verzeichnisprojektion nach ACP nicht exakt, lässt er den für alte Aktionspfade bestimmten `Path` leer. `OnFocusFile` beendet die Aktion bei leerem `Path` vor der Prüfung des exakten Treffers. Die interne Nachricht transportiert das Verzeichnis als `const char*`, der Empfänger ruft `ChangePathToDisk` auf und prüft das Verzeichnis ebenfalls anhand des schmalen Pfads. Der abschließende Vergleich des fokussierten Namens erfolgt bereits breit. [Suchworker](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/src/find.cpp#L1706) · [Focus-Aufruf](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/src/finddlg1.cpp#L2412) · [Nachricht](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/src/consts.h#L1040) · [Panel](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/src/fileswnb.cpp#L63)
- **Abgrenzung.** `FocusUnicode` prüft einen nicht-ACP-Blattnamen unter einem darstellbaren Verzeichnis. `FocusLong` verlängert den Verzeichnispfad mit ASCII-Komponenten. Ein korrekter Fund **in einem nicht-ACP-Verzeichnis** bleibt davon unberührt. `ChangeUnicodePathToDisk` bietet bereits Wide-Navigation für eine exakt darstellbare Verzeichnisidentität und für einen verifizierten 8.3-Zugang. Auf Volumes ohne passenden Alias bleibt diese Panelgrenze eine separate Aufgabe. [GUI-Fixtures](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/tools/release/tests/LegacyFind-GuiCases.ps1#L861) · [Wide-Navigation](https://github.com/Fla77y/Salamander/blob/5295096829b2cca1af02d5cc1c6aed0020fd4ae3/src/fileswn2.cpp#L1887)
- **Abnahme.** Einen exakten Treffer unter einem Unicode-Elternverzeichnis mit verifiziertem 8.3-Zugang prüfen. Vorher belegen, dass die Navigation zu diesem Verzeichnis im Panel grundsätzlich funktioniert. Focus File muss das korrekte Verzeichnis und den exakten Treffer wählen. Negative Fälle für fehlenden Treffer und nicht navigierbaren Elternpfad sichern den bisherigen Fehlervertrag. Bestehende FocusUnicode-, FocusLong- und FocusStale-Fälle bleiben Teil der Matrix.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L161; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-FIND-0004](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L163-L176). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [11 historische Fundstelle(n), Originalzeilen 165–175](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L165-L175).
