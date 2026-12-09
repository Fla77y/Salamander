# Abnahmedetail – WIC-04

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 2 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-04.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-04.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-04); [Gruppenindex](WIC.md#wic-04); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L185-L220), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-04"></a>

### [ ] WIC-04 – Mehrbilddateien und Animation (**P1**, VORBEREITET/BLOCKIERT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** Multi-TIFF native Tests vorhanden; 08.12. GIF-Rot/Grün/Rot-Messposition korrigiert, neuer Hostlauf nicht belegt. Audit 0006/0007 nicht als vollständig verifiziert geführt. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-04.md?plain=1#L24).
- **Offen / nächster fachlicher Schritt:** Legacy-Vertrag für Frame-/Disposal-/Delay-/Navigation und Abbruch/Close ausführen; echte GUI-Animation und Mehrseitenanzeige, unveränderte Quelle. [Ergänzende Fachquelle](../audit-details/AUD-PLUGIN-PICTVIEW-0006.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-04); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Animierte GIFs mit mehreren Frames/Farben/Delays und
  Disposal, mehrseitige TIFFs, Navigation, invalid Frame, Quelle
  unverändert, Anzeige im echten Viewer.
- **Abnahme:** Erst konkreten Legacy-Verhaltensvertrag festhalten,
  Funktion implementieren, dann echte GUI-Animation inkl.
  Timing/Abbruch/Close testen. A0/A7-Konflikt nicht stillschweigend ausklammern.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2642–2661](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2642-L2661). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Unabhängige GIF-Messposition (AUD-PLUGIN-PICTVIEW-0007; IMPLEMENTED_UNVERIFIED).** Der vorhandene Fensterfall tastet bei der unveränderten automatischen Rot/Grün/Rot-Abfolge die Mitte des tatsächlich ein Pixel großen Bildrechtecks ab. Die Positionskorrektur deckt gerade und ungerade Fenstermaße ab. Native HWND-Ausführung ausstehend.

- **Fälle:** Animierte GIFs mit mehreren Frames/Farben/Delays und
  Disposal, mehrseitige TIFFs, Navigation, invalid Frame, Quelle
  unverändert, Anzeige im echten Viewer.
- **Stand:** Multi-TIFF native Tests vorhanden; unabhängige
  Zwei-Frame-GIF-Decoder-Fixture in PR #14 vorbereitet.
  **Zeitgesteuerte GIF-Wiedergabe ist laut Migrationsdokument
  noch nicht implementiert** – kein Test kann diese Lücke schließen.
- **Abnahme:** Erst konkreten Legacy-Verhaltensvertrag festhalten,
  Funktion implementieren, dann echte GUI-Animation inkl.
  Timing/Abbruch/Close testen. A0/A7-Konflikt nicht stillschweigend ausklammern.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-04](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L207-L220). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [7 historische Fundstelle(n), Originalzeilen 209–215](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L209-L215).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L219; kanonische ID-Anker im Gruppenindex. -->
