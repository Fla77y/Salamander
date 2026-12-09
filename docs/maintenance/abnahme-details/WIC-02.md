# Abnahmedetail – WIC-02

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#wic-02); [Gruppenindex](WIC.md#wic-02); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L64-L151), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/WIC.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="wic-02"></a>

### [ ] WIC-02 – Echter F3-Host über mehrere Bildformate (**P0**, TEILBELEGT)

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2593–2630](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2593-L2630). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Unicode-F3 mit wiederhergestelltem Originaltitel (AUD-TEST-PICTVIEW-0001, FIND-04, WIC-02/07).** Der Paneltest `--test-plugin-pictview-unicode` und der isolierte Find-Fall `ViewPictView` prüfen das exakte UTF-16-Pfadfeld, die bekannten Rastermaße, das test-eigene Fenster und unveränderte Quellbytes. Formatter-Gegenproben lehnen Blattname, Kurzalias, geänderte Schreibweise, abgeschnittenen Namen sowie falsche Rastermaße ab. ShowPathInTitle ist Voraussetzung für den bestehenden Vollpfadnachweis. Die vorhandenen Registrierungen bleiben maßgeblich; Windows-Gegenläufe ausstehend.

> Historischer identischer Nachweis: [Originaljournal, Zeile 18](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L18).

**05.12.2026 – AUD-GUI-0001.** Synthetischer Windows-Gegenlauf zur Fehlerdiagnose des globalen Plugin-Tests auf `c53b4dbb313d9aec28fb7d4ac827e75d63929cf6` RED → GREEN. Die WIC-Fehlermeldung enthält den Originaldialog, fehlende Module und den belegten WIC-Vorlauf. Legacy- und Fremdplugin-Diagnosen bleiben geprüft. Kein neuer realer F3/Plugin-Load-Lauf, WIC-02 weiterhin TEILBELEGT.

- [Historischer Eintrag: 25.11.2026 – PictView Opt-in GREEN auf 1d278190: --test-pictview-window 16/16 native x86/x64 PASS, 13 WIC-Endungen, Fenster-/Lock-, Transformations-, Schre …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L74) — vollständigen Wortlaut bei Bezug lesen.

**25.11.2026 – echte Plugin-Manager-Initialisierung GREEN auf `1d278190`:** `--test-plugin-load --debug/--release` 4,986/4,726 s PASS; BMP-F3 und Plug-in Manager Test All für 7zip/checksum/filecomp/renamer, Unicode-Fixture unverändert, STA beendet. Logs `manage-20261125-140352-348-ee6b7b.log`, `manage-20261125-140357-779-f52bd8.log`. Keine vollständige Funktionsabnahme aller Plugins.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Native HWND-/Lock-Tests PASS; explizite F3-Host-Opt-ins im Volltest SKIP, produktgleiche separate 14/14 Hostbaseline auf cc0b8ab gültig. Siehe J-20261125-06. Keine pauschale Schließung.

**24./25.11.2026, sauberer Windows-Quell-HEAD `cc0b8abfc299e1d34ad0170d0412649da94940d4`: TDD-GREEN für nativen PictView-F3-Unicode-Langpfad.** `--test-plugin-pictview-unicode --debug` 24.11. 23:58:36, PASS 00:00:02.412, Log `manage-20261124-235836-543-66a6f2.log`; `--release` 23:58:54, PASS 00:00:02.371, Log `manage-20261124-235854-043-df6d0b.log`. Jeweils 399 UTF-16-Einheiten Dateipfad (CJK/Supplementary), 383er exakter aktiver Panelpfad, Clipboard-Restore, exakt gleicher WIC-Fenstertitel (DOS oder Extended), erwarteter residenter SPL, eigenes WIC-HWND geöffnet/geschlossen und unveränderte SHA-256-Bildbytes PASS. RED auf `6c043a6` (leerer Titel) ist damit für diesen Fall nach dem WM_NCCREATE-Fix nicht mehr reproduziert. Reguläre `--test-plugin-pictview --debug` ab 23:58:56 PASS 00:01:15.618, Log `manage-20261124-235856-862-763b43.log`; `--release` ab 25.11. 00:00:13 PASS 00:01:20.240, Log `manage-20261125-000013-938-dd66b0.log`. Pro Suite 8/8 native x64 und 8/8 native x86, 6/6 echte x64-F3-Hostfälle BMP/PNG/JPEG/GIF/TIFF/ICO; insgesamt 32 native Testausführungen und 14 Hostfälle über vier CLI-Läufe PASS. 13 beworbene Endungen inklusive JPEG XR, Unicode-/Langpfad-PNG, Decoder-Negativfälle, GDI, Transformationen, PNG-Export, DIB-Clipboard und nativer HWND-/Lock-Vertrag auf diesem Rechner nachgewiesen. Keine Produkt- oder Teständerung in dieser Dokumentationsfortschreibung. Standard-/Build-/PE-Gate-Protokoll auf `cc0b8ab` nicht übermittelt; letzter separat belegter `--build-delta --test` ist `6c043a6`, physischer Cross-Volume-Unterfall SKIP. Native x86-Tests sind kein Win32-Solution-/Hostbuild-Nachweis. WIC-01/02/07, UP-02/06 und QA-03 durch konkrete Teilnachweise fortgeschritten, keine pauschale Schließung: historische Funktionsparität, Thumbnails/Animation, weitere SDK-Grenzen, Find-/View-With/History, UNC/Maximalpfade, Host-Pixel-/Lock-Nachweis, Wiederholbarkeit und andere Systemcodec-/VM-Umgebungen offen. MGMT-03: registrierter Unicode-F3-Opt-in ausgeführt; neuer Volltest offen. **Nächster Schritt:** `manage.cmd --build-delta --test-all` auf aktuellem Stand; geplante Opt-in-SKIPs nicht als PASS zählen. Danach ZIP/7-Zip/Renamer-Funktionsbaselines und getrennte CLI-Suiten vor Migration vorbereiten. Release NO-GO.

- [Historischer Eintrag: 24.11.2026, 23:38:17–23:38:44 CET, sauberer Windows-HEAD a294370d67a527fc691d55d95146a1bd5858f0b6: --test-plugin-pictview-unicode --debug FAIL, Exit 1, 00: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L82) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:30:53–23:33:48 CET, sauberer Windows-HEAD 3e083068fc0b660dc490f833f415400f89fea6c7: --build-delta --test PASS (00:01:35.632, Log manage-2026 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L84) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:23:23–23:24:37 CET, sauberer Windows-HEAD 66187c7e6b9ed4bb03c53de933bfda003695b995: manage.cmd --test-plugin-pictview --release PASS, Laufze …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L86) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 23:09:19–23:10:24 CET, sauberer Windows-HEAD da48e6e594ee1749de91ecd95464c9e4b7b7ea64: manage.cmd --test-plugin-pictview --debug Exit 1, 00:01: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L88) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026 – SDK-W-Grundlage, erster Viewer-Schnitt (A1/A2/A4, UP-02, WIC-07, MGMT-03): separates src/plugins/shared/spl_unicode.h mit optionalem, explizit …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L90) — vollständigen Wortlaut bei Bezug lesen.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Native HWND-Tests x86/x64 PASS, F3-Host-Opt-ins zwölf SKIPs im aktuellen Lauf.
- **24.11.2026, `ed878eb8`:** BMP-F3-Vorprüfung vor Plugin-Load erneut PASS; weitergehende Abnahme offen.
> Historischer identischer Nachweis: [Originaljournal, Zeile 578](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L578).
- **24.11.2026, `ae0a043a`, `--test-all` 97/0/0 auf Sammlungsebene:** Native Fensterregressionen PASS, echter F3-Host separat: `manage.cmd --test-pictview-host --release`. Log `manage-20261124-175557-853-fded7d.log`.
- **Fälle:** BMP, PNG, JPEG, GIF, TIFF, ICO über echten PictView-
  Host, nicht allein `DecodeFrame`; Abmessungen, Anzeige,
  HWND-/SPL-/PID-Identität, Close/Lock und unveränderte Dateien.
- **Abnahme:** Alle Formate auf frisch gebautem Release-x64 mit
  `manage.cmd --test-pictview-host --release` erfolgreich;
  kein Modalfehler, keine fremden GUI-Prozesse beeinflusst.
  Opt-in, **nicht Bestandteil von `--test-all`**.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste WIC-02](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L104-L151). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [41 historische Fundstelle(n), Originalzeilen 106–146](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L106-L146).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/WIC.md?plain=1#L150; kanonische ID-Anker im Gruppenindex. -->
