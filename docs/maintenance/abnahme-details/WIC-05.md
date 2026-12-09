# Abnahmedetail – WIC-05

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 1 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-05.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-05.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-05); [Gruppenindex](WIC.md#wic-05); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L221-L280), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-05"></a>

### [ ] WIC-05 – Bildbearbeitung, Export, Zwischenablage (**P1**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** Native Transform-/Writer-/Clipboard-Tests x86/x64 auf aae7e76c PASS. 08.12. DPI-Export- und echte Fensterpixel-/Proportionsfälle ergänzt, Ausführung nicht belegt. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-05.md?plain=1#L25).
- **Offen / nächster fachlicher Schritt:** Reale Menü-/Tastatur-/Clipboard-/Save-Copy-/Overwrite-/Metadatenmatrix mit unabhängigen Pixeln und unveränderten Quellen; neue DPI-Fälle gezielt nachweisen. [Ergänzende Fachquelle](../audit-details/AUD-PLUGIN-PICTVIEW-0007.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-05); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Rotate/Mirror/Zoom/Fit, Save Copy PNG/BMP/JPEG/TIFF,
  Ziel bereits vorhanden, Alpha, EXIF-Fälle, Clipboard
  Copy/Paste, ungültige DIBs, wiederholter Export.
- **Abnahme:** Byte-/Pixelrichtigkeit, keine Quellüberschreibung,
  kein Crash bei fehlerhaften Metadaten, Originaldaten bleiben;
  reale Tastatur-/Menüaktionen zusätzlich zu nativen Tests.
  PR #14 erweitert native Exportfälle; GUI-Parität fehlt.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2662–2678](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2662-L2678). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Pixelproportionen beim Anzeigen (AUD-PLUGIN-PICTVIEW-0007, WIC-05/06; IMPLEMENTED_UNVERIFIED).** Zwei echte BMP-Fensterfälle mit und ohne unterschiedliche DPI-Achsen prüfen die belegten Ausgabepixel bei Originalgröße, Breitenanpassung, Maximalzoom, Einpassen und Vierteldrehung. Der vorhandene `--test-pictview-window`-Selektor und `--test-all` erfassen die Desktopprüfung x86/x64. Der GUI-Session-Runner weist diesen eigenständigen Fenster-Runner weiterhin als BLOCKED aus. Keine MSVC-/Desktop-/RED/GREEN-Ausführung.

**08.12.2026 – DPI beim Export (AUD-PLUGIN-PICTVIEW-0007, WIC-05/06; IMPLEMENTED_UNVERIFIED).** Additive native Regression mit 120 × 300 DPI in echten PNG-, BMP-, JPEG- und TIFF-Exportdateien unter Unicode-Namen, unabhängiger Metadatenabfrage und Negativkontrolle für eine unvollständige DPI-Angabe. Der vorhandene `--test-pictview`-Selektor und `--test-all` erfassen das Writer-Programm x86/x64. Gegenlauf auf Windows samt RED/GREEN und Menünachweis ausstehend.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Native Transform-, Writer- und Clipboard-Regressionen x86/x64 PASS, reale Host-Funktionsmatrix offen.
- **Fälle:** Rotate/Mirror/Zoom/Fit, Save Copy PNG/BMP/JPEG/TIFF,
  Ziel bereits vorhanden, Alpha, EXIF-Fälle, Clipboard
  Copy/Paste, ungültige DIBs, wiederholter Export.
- **Abnahme:** Byte-/Pixelrichtigkeit, keine Quellüberschreibung,
  kein Crash bei fehlerhaften Metadaten, Originaldaten bleiben;
  reale Tastatur-/Menüaktionen zusätzlich zu nativen Tests.
  PR #14 erweitert native Exportfälle; GUI-Parität fehlt.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-05](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L240-L280). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [34 historische Fundstelle(n), Originalzeilen 242–275](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L242-L275).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L279; kanonische ID-Anker im Gruppenindex. -->
