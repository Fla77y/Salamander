# Abnahmedetail – WIC-03

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 0 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-03.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-03.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-03); [Gruppenindex](WIC.md#wic-03); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L152-L184), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-03"></a>

### [ ] WIC-03 – Thumbnail-Host und Lebenszyklus (**P1**, OFFEN)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** Native WIC-Matrix b544e141 GREEN, aber damalige Thumbnail-Option-/Abbruchdefekte separat. Auditindex führt 0002/0003 als IMPLEMENTED_UNVERIFIED, nicht verifiziert. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-03.md?plain=1#L25).
- **Offen / nächster fachlicher Schritt:** Bildgrößengrenze, eingebettete Vorschauoption und Cancel während Dekodierung über echten Panel-/Thumbnail-Host, Formate und COM-/Lebenszyklusmatrix. [Ergänzende Fachquelle](../audit-details/AUD-PLUGIN-PICTVIEW-0003.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-03); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Thumbnail über Salamanders echten Host,
  BMP/PNG/JPEG/TIFF/GIF/ICO, fehlerhafte Bilder,
  Cancel während Decode, mehrfaches Öffnen/Schließen,
  Resize/Redraw, COM-/HWND-/Thread-Ownership.
- **Abnahme:** Sichtbare korrekte Thumbnails ohne Crash,
  Hänger, Leaks oder Änderung von Quelldateien.
  Native Decoder-Unit-Tests allein reichen nicht.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2631–2641](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2631-L2641). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**05.12.2026 – AUD-PLUGIN-PICTVIEW-0002/0003.** Der WIC-Thumbnailpfad berücksichtigt die gespeicherte Bildgrößengrenze und eingebettete Vorschauoption nicht. Der Abbruch zwischen Host-Zeilenblöcken beginnt erst nach vollständigem Decode. Nativer WIC-Decoder/Formatmatrix x64 und Win32 GREEN auf `b544e1417e89780852278bbe6f8421f542a67845`. Reale Thumbnail-Reaktion und Optionsfälle bleiben offen.
- **Fälle:** Thumbnail über Salamanders echten Host,
  BMP/PNG/JPEG/TIFF/GIF/ICO, fehlerhafte Bilder,
  Cancel während Decode, mehrfaches Öffnen/Schließen,
  Resize/Redraw, COM-/HWND-/Thread-Ownership.
- **Abnahme:** Sichtbare korrekte Thumbnails ohne Crash,
  Hänger, Leaks oder Änderung von Quelldateien.
  Native Decoder-Unit-Tests allein reichen nicht.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-03](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L165-L184). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [13 historische Fundstelle(n), Originalzeilen 167–179](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L167-L179).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L183; kanonische ID-Anker im Gruppenindex. -->
