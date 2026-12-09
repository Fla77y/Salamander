# Auditdetail – AUD-WORKER-0004

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0004); [Gruppenindex](WORKER.md#aud-worker-0004); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L330-L382), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/WORKER.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-worker-0004"></a>

## AUD-WORKER-0004 – Synchrones Cross-Volume-F6 hat eine abweichende Quellfreigabe

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 432877fe: synchroner Unicode-F6/Clipboard nutzt gemeinsamen verifizierten Abschluss, x64/Win32 native stale-Größen-/Zweivolumenprobe mit leeren/befüllten ADS PASS; 68274c40 integrierte Standardregression 82/82 GREEN. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2212).
- **Offen / nächster fachlicher Schritt:** FAT/exFAT, SMB, direkter aktueller GUI-Gegenlauf mit kleinen Dateien und Clipboard, insbesondere streamloses Ziel; positive NTFS-Probe nicht als allgemeine Freigabe. [Abnahmevertrag UP-04](../abnahme-details/UP-04.md#up-04).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0004); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1562–1589](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1562-L1589). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2312](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2312).

**P0 · CONFIRMED_RUNTIME · IMPLEMENTED_UNVERIFIED · ADVANCED · A1/A2/A8/A10 · UP-04, QA-01.** Geprüfter Quellstand `2f20520d66184ec6f5361d03833ba8364a0228c1`.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2212](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2212).

**06.12.2026 – Merge-Reparatur AUD-WORKER-0003/0004/0005 (UP-04, QA-01, MGMT-03).** Konfliktmarker des Merge-HEAD `9e6579df6c896a00423afba5c2fb7b6bc258eeaa` in vier C++-Dateien und fünf Dokumenten fachlich aufgelöst. F6 behält das lesbare publizierte Zielhandle bis zum gemeinsamen Verifikations-/Quellfreigabeabschluss; F5-Optionen und Zielschutz bleiben erhalten. Beide ADS-Regressionsprüfungen in `long_path_io` samt Assertions beibehalten, doppelte Volume-Abfrage konsolidiert. Keine Änderung der Runner oder Registry im Reparaturschritt. Frühere Windows-Nachweise sind nicht auf den neuen Merge-Stand übertragbar. Kein eigener Windows-/MSVC-Lauf; keine Gap-ID geschlossen; Release NO-GO. Nächster Schritt: konfliktmarkerfreie Quellen prüfen, `manage.cmd --test` (82 Gruppen), bei GREEN `manage.cmd --build-delta --test-all` (522 Planplätze); offene ACL-/Owner-/Label-/SACL-, Maximalpfad-, F5-Filter-/ACL-/EFS- und F6-FAT/exFAT-/SMB-/GUI-Nachweise bleiben bestehen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2236](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2236).



> Historischer identischer Nachweis: [Originaljournal, Zeile 2220](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2220).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2224](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2224).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2228](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2228).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2232](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2232).

- **Befund.** Kleine W-F6-Zweivolumentransfers verwenden für Einzeldateien und Batches den gemeinsamen Clipboard-Kopierpfad. `MoveUnicodeClipboardFileByCopy` hält die veröffentlichte Kopie offen und verifiziert unmittelbar vor der Quelllöschung die Quellidentität. Der Pfad ruft weder die handlebasierte Prüfung streamloser Ziele noch den Vergleich von Haupt- und Nebenströmen im Hintergrund-F6-Abschluss auf. [Einzel-F6](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L919) · [Batch-F6](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L615) · [Synchroner Abschluss](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/common/win32_unicode_clipboard_files.h#L150) · [Worker-Abschluss](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/common/win32_unicode_file_ops.h#L570)
- **Auswirkung.** Ob der Kopierer die vollständigen Daten auf dem konkreten Zielsystem ablegt, ist für die synchrone Quellfreigabe eine Voraussetzung. Das vorhandene positive Ergebnis auf zwei NTFS-Volumes belegt die getesteten Dateien. Es gibt keinen zugeordneten Negativnachweis für eine kleine Datei mit leerem oder befülltem ADS auf einem streamlosen Ziel. Ein Laufzeitnachweis für Datenverlust steht aus. Der jüngste Fix für den Hintergrundworker schließt diese Aufrufstelle nicht ein.
- **Abnahme.** Auf bereits autorisierten Testvolumes kleine Dateien mit leerem, befülltem und ohne benannten Stream über F6 und Clipboard prüfen. Bei nicht unterstützter Quellmetadaten-Übernahme muss die Quelle erhalten bleiben. Auf zwei ADS-fähigen Volumes den tatsächlichen Streambestand neben den Hauptbytes prüfen. Vor einer Umsetzung den gemeinsamen verifizierten Abschluss für beide Aufrufstellen bewerten und dabei dem synchronen Pfad seine bestehenden Größen-, Fehler- und No-overwrite-Verträge erhalten.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L358; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-WORKER-0004](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L360-L382). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [16 historische Fundstelle(n), Originalzeilen 362–377](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L362-L377).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L381; kanonische ID-Anker im Gruppenindex. -->
