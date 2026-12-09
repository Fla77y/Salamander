# Abnahmedetail – WIC-07

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-07); [Gruppenindex](WIC.md#wic-07); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L399-L478), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-07"></a>

### [ ] WIC-07 – ANSI-Plugingrenze und Systemcodecs (**P0**, BLOCKIERT)

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2705–2751](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2705-L2751). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1627](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1623](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).

Technische Maßnahmen: [AUD-TEST-PICTVIEW-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-pictview-0001), [AUD-PLUGIN-PICTVIEW-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0001).

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Beide x64-Builds enthalten alle drei erwarteten PictView-PE-Exporte; weitere SDK-Grenzen offen. Siehe J-20261125-07. Keine pauschale Schließung.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Native Unicode-SDK und WIC-Pfadtests PASS, separate F3-Langpfad-Baseline cc0b8ab gültig; weitere SDK-Grenzen und Codecs offen. Siehe J-20261125-06. Keine pauschale Schließung.

**25.11.2026, `8b9a31b`:** Beide PictView-PE-Gates, native Unicode-SDK-Regression, PictView headless/interaktive WIC-Fenstertests und 66/66 x64-Plugin-ABI-Prüfungen PASS. F3-Host-Opt-ins in `--test-all` SKIP, separate GREEN-Baseline `cc0b8ab` unverändert. Gesamtregression 108/2/35; keine vollständige Plugin-Abnahme.

**24./25.11.2026, sauberer Windows-Quell-HEAD `cc0b8abfc299e1d34ad0170d0412649da94940d4`: TDD-GREEN für nativen PictView-F3-Unicode-Langpfad.** `--test-plugin-pictview-unicode --debug` 24.11. 23:58:36, PASS 00:00:02.412, Log `manage-20261124-235836-543-66a6f2.log`; `--release` 23:58:54, PASS 00:00:02.371, Log `manage-20261124-235854-043-df6d0b.log`. Jeweils 399 UTF-16-Einheiten Dateipfad (CJK/Supplementary), 383er exakter aktiver Panelpfad, Clipboard-Restore, exakt gleicher WIC-Fenstertitel (DOS oder Extended), erwarteter residenter SPL, eigenes WIC-HWND geöffnet/geschlossen und unveränderte SHA-256-Bildbytes PASS. RED auf `6c043a6` (leerer Titel) ist damit für diesen Fall nach dem WM_NCCREATE-Fix nicht mehr reproduziert. Reguläre `--test-plugin-pictview --debug` ab 23:58:56 PASS 00:01:15.618, Log `manage-20261124-235856-862-763b43.log`; `--release` ab 25.11. 00:00:13 PASS 00:01:20.240, Log `manage-20261125-000013-938-dd66b0.log`. Pro Suite 8/8 native x64 und 8/8 native x86, 6/6 echte x64-F3-Hostfälle BMP/PNG/JPEG/GIF/TIFF/ICO; insgesamt 32 native Testausführungen und 14 Hostfälle über vier CLI-Läufe PASS. 13 beworbene Endungen inklusive JPEG XR, Unicode-/Langpfad-PNG, Decoder-Negativfälle, GDI, Transformationen, PNG-Export, DIB-Clipboard und nativer HWND-/Lock-Vertrag auf diesem Rechner nachgewiesen. Keine Produkt- oder Teständerung in dieser Dokumentationsfortschreibung. Standard-/Build-/PE-Gate-Protokoll auf `cc0b8ab` nicht übermittelt; letzter separat belegter `--build-delta --test` ist `6c043a6`, physischer Cross-Volume-Unterfall SKIP. Native x86-Tests sind kein Win32-Solution-/Hostbuild-Nachweis. WIC-01/02/07, UP-02/06 und QA-03 durch konkrete Teilnachweise fortgeschritten, keine pauschale Schließung: historische Funktionsparität, Thumbnails/Animation, weitere SDK-Grenzen, Find-/View-With/History, UNC/Maximalpfade, Host-Pixel-/Lock-Nachweis, Wiederholbarkeit und andere Systemcodec-/VM-Umgebungen offen. MGMT-03: registrierter Unicode-F3-Opt-in ausgeführt; neuer Volltest offen. **Nächster Schritt:** `manage.cmd --build-delta --test-all` auf aktuellem Stand; geplante Opt-in-SKIPs nicht als PASS zählen. Danach ZIP/7-Zip/Renamer-Funktionsbaselines und getrennte CLI-Suiten vor Migration vorbereiten. Release NO-GO.

- [Historischer Eintrag: 24.11.2026, sauberer Windows-HEAD 6c043a6b54f01a395b9bf243861edfe1ad88a2a5: 23:53:03–23:55:12 CET --build-delta --test PASS (00:02:09.159, Log manage-20261 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L417) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:50:38–23:51:25 CET, sauberer Windows-HEAD 029345e37f4d7df13c5e9ebf326b92c20de5d3d6: --build-clean --test FAIL, Exit 1, 00:00:47.217, Log man …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L419) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:48:41–23:48:43 CET, sauberer Windows-HEAD 4ce5f56e49f388962044181fbf57c18318692d00: --test-plugin-pictview-unicode --debug FAIL, Exit 1, 00: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L421) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:46:18–23:46:20 CET, sauberer Windows-HEAD d0d8399b9fb14d9d69a341e44deeb05f49e0e4ec: --test-plugin-pictview-unicode --debug FAIL, Exit 1, 00: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L423) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:41:44–23:41:46 CET, sauberer Windows-HEAD 9cbe573188524ea36f93c1233bbc9ec7d9a71b15: --test-plugin-pictview-unicode --debug FAIL, Exit 1, 00: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L425) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:38:17–23:38:44 CET, sauberer Windows-HEAD a294370d67a527fc691d55d95146a1bd5858f0b6: --test-plugin-pictview-unicode --debug FAIL, Exit 1, 00: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L427) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:30:53–23:33:48 CET, sauberer Windows-HEAD 3e083068fc0b660dc490f833f415400f89fea6c7: --build-delta --test PASS (00:01:35.632, Log manage-2026 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L429) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:23:23–23:24:37 CET, sauberer Windows-HEAD 66187c7e6b9ed4bb03c53de933bfda003695b995: manage.cmd --test-plugin-pictview --release PASS, Laufze …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L431) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:09:19–23:10:24 CET, sauberer Windows-HEAD da48e6e594ee1749de91ecd95464c9e4b7b7ea64: manage.cmd --test-plugin-pictview --debug Exit 1, 00:01: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L433) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026 – SDK-W-Grundlage, erster Viewer-Schnitt (A1/A2/A4, UP-02, WIC-07, MGMT-03): separates src/plugins/shared/spl_unicode.h mit optionalem, explizit …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L435) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026 – ausdrücklicher Nutzerauftrag (A0-Ausnahme ausschließlich für DemoMenu/DemoPlug, A1/A2/A4, UP-01/02/03, WIC-07): stabilen Referenzbranch baseli …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L437) — vollständigen Wortlaut bei Bezug lesen.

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
