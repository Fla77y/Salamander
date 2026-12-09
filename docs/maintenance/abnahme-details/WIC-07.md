# Abnahmedetail – WIC-07

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 13 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/WIC-07.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/WIC-07.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-07); [Gruppenindex](WIC.md#wic-07); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L399-L478), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-07"></a>

### [ ] WIC-07 – ANSI-Plugingrenze und Systemcodecs (**P0**, BLOCKIERT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** Native Unicode-SDK/WIC und separate F3-Langpfadbaseline cc0b8ab historisch GREEN, drei erwartete PE-Exporte auf 5fb5196; andere SDK-/Locale-/Codec-Grenzen offen. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/WIC-07.md?plain=1#L29).
- **Offen / nächster fachlicher Schritt:** Echten UTF-16-Hostpfad einschließlich Find, UNC, verschiedene ACP und Systemcodecs belegen; fail-closed ist keine vollständige A1/A2-Abnahme. [Ergänzende Fachquelle](../audit-details/AUD-SDK-0001.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-07); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** WIC-Host mit nicht-ACP-Bildpfad, 260+/UNC,
  unterschiedliche Windows-Codepages, Codec installiert/
  nicht installiert, Registry-Viewerassoziationen.
- **Abnahme:** Positiver UTF-16-End-to-End-Pfad oder
  nachgewiesene kompatible SDK-Erweiterung; sichere
  Ablehnung ist Datenintegrität, aber **keine** vollständige
  A1/A2-Unterstützung. System-Codec-Abhängigkeit dokumentiert.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2705–2751](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2705-L2751). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

Technische Maßnahmen: [AUD-TEST-PICTVIEW-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-pictview-0001), [AUD-PLUGIN-PICTVIEW-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0001).

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Beide x64-Builds enthalten alle drei erwarteten PictView-PE-Exporte; weitere SDK-Grenzen offen. Siehe J-20261125-07. Keine pauschale Schließung.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Native Unicode-SDK und WIC-Pfadtests PASS, separate F3-Langpfad-Baseline cc0b8ab gültig; weitere SDK-Grenzen und Codecs offen. Siehe J-20261125-06. Keine pauschale Schließung.

**25.11.2026, `8b9a31b`:** Beide PictView-PE-Gates, native Unicode-SDK-Regression, PictView headless/interaktive WIC-Fenstertests und 66/66 x64-Plugin-ABI-Prüfungen PASS. F3-Host-Opt-ins in `--test-all` SKIP, separate GREEN-Baseline `cc0b8ab` unverändert. Gesamtregression 108/2/35; keine vollständige Plugin-Abnahme.

**24./25.11.2026, sauberer Windows-Quell-HEAD `cc0b8abfc299e1d34ad0170d0412649da94940d4`: TDD-GREEN für nativen PictView-F3-Unicode-Langpfad.** `--test-plugin-pictview-unicode --debug` 24.11. 23:58:36, PASS 00:00:02.412, Log `manage-20261124-235836-543-66a6f2.log`; `--release` 23:58:54, PASS 00:00:02.371, Log `manage-20261124-235854-043-df6d0b.log`. Jeweils 399 UTF-16-Einheiten Dateipfad (CJK/Supplementary), 383er exakter aktiver Panelpfad, Clipboard-Restore, exakt gleicher WIC-Fenstertitel (DOS oder Extended), erwarteter residenter SPL, eigenes WIC-HWND geöffnet/geschlossen und unveränderte SHA-256-Bildbytes PASS. RED auf `6c043a6` (leerer Titel) ist damit für diesen Fall nach dem WM_NCCREATE-Fix nicht mehr reproduziert. Reguläre `--test-plugin-pictview --debug` ab 23:58:56 PASS 00:01:15.618, Log `manage-20261124-235856-862-763b43.log`; `--release` ab 25.11. 00:00:13 PASS 00:01:20.240, Log `manage-20261125-000013-938-dd66b0.log`. Pro Suite 8/8 native x64 und 8/8 native x86, 6/6 echte x64-F3-Hostfälle BMP/PNG/JPEG/GIF/TIFF/ICO; insgesamt 32 native Testausführungen und 14 Hostfälle über vier CLI-Läufe PASS. 13 beworbene Endungen inklusive JPEG XR, Unicode-/Langpfad-PNG, Decoder-Negativfälle, GDI, Transformationen, PNG-Export, DIB-Clipboard und nativer HWND-/Lock-Vertrag auf diesem Rechner nachgewiesen. Keine Produkt- oder Teständerung in dieser Dokumentationsfortschreibung. Standard-/Build-/PE-Gate-Protokoll auf `cc0b8ab` nicht übermittelt; letzter separat belegter `--build-delta --test` ist `6c043a6`, physischer Cross-Volume-Unterfall SKIP. Native x86-Tests sind kein Win32-Solution-/Hostbuild-Nachweis. WIC-01/02/07, UP-02/06 und QA-03 durch konkrete Teilnachweise fortgeschritten, keine pauschale Schließung: historische Funktionsparität, Thumbnails/Animation, weitere SDK-Grenzen, Find-/View-With/History, UNC/Maximalpfade, Host-Pixel-/Lock-Nachweis, Wiederholbarkeit und andere Systemcodec-/VM-Umgebungen offen. MGMT-03: registrierter Unicode-F3-Opt-in ausgeführt; neuer Volltest offen. **Nächster Schritt:** `manage.cmd --build-delta --test-all` auf aktuellem Stand; geplante Opt-in-SKIPs nicht als PASS zählen. Danach ZIP/7-Zip/Renamer-Funktionsbaselines und getrennte CLI-Suiten vor Migration vorbereiten. Release NO-GO.

**24.11.2026 – Plugin-Migrationsaufwandsanalyse (A1/A2, UP-01/02/03, WIC-07, QA-01):** auf Quell-HEAD `320b26f376ef07fce71fc265f7f263471c675ed6` vollständiges Plugin-Bauminventar plus gezielte Quellstichproben pro Modul und SDK-Grenzen ausgewertet. [Migrationspriorität aller Plugins](../Plugin-Migrationsprioritaet-5.2.md): 35 gebaute Module gerankt, WinSCP separat (source-only), relative Aufwandsskala, Risiken, Codeumfang, Migrationsschwerpunkte und Testfälle. FTP/ZIP/Automation/7zip/renamer/undelete mit größtem geschätztem Restaufwand; UnRAR/RAPI/WinSCP mit gesonderten Abhängigkeitsrisiken. Gemeinsame kompatible W-SDK-/SafeFile-Identitätsvorleistung und risikoarme Pilotmodule empfohlen. Keine vollständige Call-Graph-/Codeprüfung, keine Zeitmessung, keine Produkt-/Teständerung oder neue Windows-Ausführung, keine Abnahme-ID geschlossen. Aktueller operativer nächster Schritt bleibt Paket-/Manifest-/VM-Validierung.
- **Fälle:** WIC-Host mit nicht-ACP-Bildpfad, 260+/UNC,
  unterschiedliche Windows-Codepages, Codec installiert/
  nicht installiert, Registry-Viewerassoziationen.
- **Abnahme:** Positiver UTF-16-End-to-End-Pfad oder
  nachgewiesene kompatible SDK-Erweiterung; sichere
  Ablehnung ist Datenintegrität, aber **keine** vollständige
  A1/A2-Unterstützung. System-Codec-Abhängigkeit dokumentiert.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-07](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L448-L478). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [28 historische Fundstelle(n), Originalzeilen 450–477](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L450-L477).
