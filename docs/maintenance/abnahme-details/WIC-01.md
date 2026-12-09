# Abnahmedetail – WIC-01

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 1 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-01.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-01.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-01); [Gruppenindex](WIC.md#wic-01); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L7-L63), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-01"></a>

### [ ] WIC-01 – Native Codec-/Negativmatrix (**P1**, VORBEREITET)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** 08.12. native sieben WIC-Programme pro Architektur auf a1052718 PASS; TIFF-Orientierung RED→GREEN, JPEG-Matrix belegt. Frühere 13-Endungen-Matrix 51683c3 PASS in geprüfter Umgebung. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-01.md?plain=1#L27).
- **Offen / nächster fachlicher Schritt:** Alle beworbenen Codecs und Negativfälle auf finalem SHA x86/x64 in geeigneten Windows-Umgebungen, fehlenden JPEG-XR-/WMP-Codec separat ausweisen; native PASS ist keine Host-Parität. [Ergänzende Fachquelle](WIC-07.md#wic-07).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-01); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Alle **13 derzeit registrierten Endungen**
  `bmp,dib,png,jpg,jpeg,jpe,gif,tif,tiff,ico,jxr,wdp,hdp`
  über echten WIC-Decoder; richtige BGRA-Pixel, Unicode-/Langpfad;
  ungültige Frames/Null-/Leereingabe/kaputtes Bild; kein stale Output;
  unveränderte Quellbytes.
- **Abnahme:** MSVC x86/x64 PASS mit tatsächlichem Windows-Codec;
  jeder beworbene Codec verfügbar oder Produktentscheidung/Registrierung
  korrigiert. JPEG XR/WMP darf auf einem Rechner ohne Codec
  **nicht** stillschweigend als bestanden gelten.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2566–2592](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2566-L2592). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – `a1052718`.** TIFF-IFD-Orientierung mit Ein/Aus-Option und unabhängigen Sollpixeln RED/GREEN x86/x64. Sieben Nicht-GUI-WIC-Programme pro Architektur PASS, Fensterprogramme kompiliert.

**08.12.2026 – `9e4b36cd`.** Sieben native WIC-Programme pro Architektur x86/x64 PASS. Die JPEG-Fixtures prüfen Orientierungen 1–8, alte Abmessungen, einen unbekannten Wert, abgeschaltete Option und Stabilität der TIFF-Frames.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Native WIC-Codec-/Negativmatrix 13 Endungen, x86/x64 PASS; weitere Umgebungen offen. Siehe J-20261125-06. Keine pauschale Schließung.

**24./25.11.2026, sauberer Windows-Quell-HEAD `cc0b8abfc299e1d34ad0170d0412649da94940d4`: TDD-GREEN für nativen PictView-F3-Unicode-Langpfad.** `--test-plugin-pictview-unicode --debug` 24.11. 23:58:36, PASS 00:00:02.412, Log `manage-20261124-235836-543-66a6f2.log`; `--release` 23:58:54, PASS 00:00:02.371, Log `manage-20261124-235854-043-df6d0b.log`. Jeweils 399 UTF-16-Einheiten Dateipfad (CJK/Supplementary), 383er exakter aktiver Panelpfad, Clipboard-Restore, exakt gleicher WIC-Fenstertitel (DOS oder Extended), erwarteter residenter SPL, eigenes WIC-HWND geöffnet/geschlossen und unveränderte SHA-256-Bildbytes PASS. RED auf `6c043a6` (leerer Titel) ist damit für diesen Fall nach dem WM_NCCREATE-Fix nicht mehr reproduziert. Reguläre `--test-plugin-pictview --debug` ab 23:58:56 PASS 00:01:15.618, Log `manage-20261124-235856-862-763b43.log`; `--release` ab 25.11. 00:00:13 PASS 00:01:20.240, Log `manage-20261125-000013-938-dd66b0.log`. Pro Suite 8/8 native x64 und 8/8 native x86, 6/6 echte x64-F3-Hostfälle BMP/PNG/JPEG/GIF/TIFF/ICO; insgesamt 32 native Testausführungen und 14 Hostfälle über vier CLI-Läufe PASS. 13 beworbene Endungen inklusive JPEG XR, Unicode-/Langpfad-PNG, Decoder-Negativfälle, GDI, Transformationen, PNG-Export, DIB-Clipboard und nativer HWND-/Lock-Vertrag auf diesem Rechner nachgewiesen. Keine Produkt- oder Teständerung in dieser Dokumentationsfortschreibung. Standard-/Build-/PE-Gate-Protokoll auf `cc0b8ab` nicht übermittelt; letzter separat belegter `--build-delta --test` ist `6c043a6`, physischer Cross-Volume-Unterfall SKIP. Native x86-Tests sind kein Win32-Solution-/Hostbuild-Nachweis. WIC-01/02/07, UP-02/06 und QA-03 durch konkrete Teilnachweise fortgeschritten, keine pauschale Schließung: historische Funktionsparität, Thumbnails/Animation, weitere SDK-Grenzen, Find-/View-With/History, UNC/Maximalpfade, Host-Pixel-/Lock-Nachweis, Wiederholbarkeit und andere Systemcodec-/VM-Umgebungen offen. MGMT-03: registrierter Unicode-F3-Opt-in ausgeführt; neuer Volltest offen. **Nächster Schritt:** `manage.cmd --build-delta --test-all` auf aktuellem Stand; geplante Opt-in-SKIPs nicht als PASS zählen. Danach ZIP/7-Zip/Renamer-Funktionsbaselines und getrennte CLI-Suiten vor Migration vorbereiten. Release NO-GO.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Native WIC-Codec-Matrix 13 Endungen x86/x64 PASS; historische Parität nicht nachgewiesen.
- **24.11.2026, `ae0a043a`, `--test-all` 97/0/0 auf Sammlungsebene:** 13 registrierte Endungen und native WIC-Tests x86/x64 PASS. Log `manage-20261124-175557-853-fded7d.log`.
- **Fälle:** Alle **13 derzeit registrierten Endungen**
  `bmp,dib,png,jpg,jpeg,jpe,gif,tif,tiff,ico,jxr,wdp,hdp`
  über echten WIC-Decoder; richtige BGRA-Pixel, Unicode-/Langpfad;
  ungültige Frames/Null-/Leereingabe/kaputtes Bild; kein stale Output;
  unveränderte Quellbytes.
- **Abnahme:** MSVC x86/x64 PASS mit tatsächlichem Windows-Codec;
  jeder beworbene Codec verfügbar oder Produktentscheidung/Registrierung
  korrigiert. JPEG XR/WMP darf auf einem Rechner ohne Codec
  **nicht** stillschweigend als bestanden gelten.
- **Stand:** Mehrere Tests in `bugfix/v5.2` registriert;
  erweiterte Negativ-/Datenintegritätstests in **PR #14**;
  dessen Ausführung auf Merge-SHA offen.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-01](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L36-L63). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [21 historische Fundstelle(n), Originalzeilen 38–58](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L38-L58).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L62; kanonische ID-Anker im Gruppenindex. -->
