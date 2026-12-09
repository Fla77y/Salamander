# Abnahmedetail – WIC-06

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 3 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-06.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-06.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-06); [Gruppenindex](WIC.md#wic-06); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L281-L398), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-06"></a>

### [ ] WIC-06 – Historische PictView-Funktionen und Codec-Parität (**P0**, BLOCKIERT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** JPEG/TIFF-AutoRotate auf a1052718 nativ RED→GREEN, vier Builds laut vorangehendem 9e4b36cd; Vollbild-/Originalfarben-/DPI-Teilarbeiten nicht vollständige Parität. Legacy-Einschränkungen bleiben gesondert. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-06.md?plain=1#L25).
- **Offen / nächster fachlicher Schritt:** Original-PictView-Verhaltenskatalog mit allen historischen Funktionen und echten Host-/Config-/ICC-/Animations-/Vollbildfällen; fehlende Funktion nicht eigenmächtig streichen. [Ergänzende Fachquelle](../audit-details/AUD-PLUGIN-PICTVIEW-0007.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-06); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Abnahme:** Je Alt-Funktion entweder **nachweislich erhalten**
  und regressionsgetestet oder eine **ausdrückliche Produktentscheidung**
  über Abweichung dokumentiert. A0 untersagt eigenmächtige
  Funktionseinschränkungen; Veröffentlichung ohne Parität
  nicht mit „vollständig getestet“ gleichsetzen.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2679–2704](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2679-L2704). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Historisches Vollbild-Einpassen (AUD-PLUGIN-PICTVIEW-0007; IMPLEMENTED_UNVERIFIED).** Der registrierte HWND-Fall misst ein unskaliertes GIF-Einzelpixel im Vollbild sowie die vier direkten Hintergrundnachbarn. Die unveränderten Prüfungen von Monitorrechteck, Fensterstil, Platzierungswiederherstellung und konfigurierten Farben bleiben wirksam. Native Windows- und Hostabnahme ausstehend.

**08.12.2026 – AUD-PLUGIN-PICTVIEW-0004 auf `a1052718`.** AutoRotate berücksichtigt auch die gespeicherte Orientierung von TIFF-Frames. Intakte TIFF-Navigation ohne Orientierungstag und die JPEG-Matrix wurden nativ erneut geprüft. Host-Konfigurationsgegenlauf, ICC und weitere Paritätspunkte offen.

**08.12.2026 – AUD-PLUGIN-PICTVIEW-0004 auf `9e4b36cd`.** JPEG-AutoRotate wird im WIC-Viewer aus der bestehenden gespeicherten Option übernommen. Native Geometrie/Pixeldaten und vier Builds PASS. Host-Konfigurationsgegenlauf, TIFF-Orientierung, ICC und sonstige Paritätspunkte bleiben offen.

**05.12.2026 – AUD-PLUGIN-PICTVIEW-0002.** Quellvergleich mit dem Vorgänger der WIC-Umstellung belegt die weggefallene Anwendung zweier sichtbarer Thumbnail-Einstellungen. A0-Abnahme über die echte Plugin-/Panelgrenze offen.
- **Lücke:** Laut `docs/pictview-wic-migration.md` fehlen u. a.
  Crop/Selection, Undo/History, In-place Save, Print/Capture,
  Slideshow, Metadata/Color-Management, alte Menüs und
  Legacy-Formate außerhalb verfügbarer WIC-Codecs.
- **Abnahme:** Je Alt-Funktion entweder **nachweislich erhalten**
  und regressionsgetestet oder eine **ausdrückliche Produktentscheidung**
  über Abweichung dokumentiert. A0 untersagt eigenmächtige
  Funktionseinschränkungen; Veröffentlichung ohne Parität
  nicht mit „vollständig getestet“ gleichsetzen.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-06](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L309-L398). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [83 historische Fundstelle(n), Originalzeilen 311–393](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L311-L393).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L397; kanonische ID-Anker im Gruppenindex. -->
