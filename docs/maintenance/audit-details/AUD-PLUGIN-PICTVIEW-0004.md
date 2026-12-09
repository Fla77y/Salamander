# Auditdetail – AUD-PLUGIN-PICTVIEW-0004

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0004); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0004); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L172-L197), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0004"></a>

## AUD-PLUGIN-PICTVIEW-0004 – WIC-Viewer ignoriert gespeichertes JPEG-AutoRotate

> Vollständige ursprüngliche Karte: [Zeilen 1629–1638](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1629-L1638). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 18](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L18).

**08.12.2026 – TIFF-Nachtrag auf `a1052718`.** WIC lieferte auf `9fb44ed2` mit und ohne gespeicherte AutoRotate-Option das unveränderte TIFF-Raster (RED für die eingeschaltete Option). Der Viewer wertet jetzt je Frame auch den TIFF-IFD-Orientierungswert aus. Unabhängige Eckpixel, Ein/Aus-Verhalten, unveränderte TIFF-Frames ohne Tag, JPEG-Matrix und vier Builds PASS. Tatsächlicher Konfigurations-/Anzeigegegenlauf im Host ausstehend. [TIFF-Metadatenabfragen in WIC](https://learn.microsoft.com/en-us/windows/win32/wic/-wic-native-image-format-metadata-queries)

**P1 · CONFIRMED_RUNTIME · IMPLEMENTED_UNVERIFIED · STANDARD · A0/A7/A8/A10 · WIC-01/06.** Auf `65f222a0` existieren Dialog und Persistenz, aber im WIC-Ladepfad fehlt die Anwendung der JPEG-Orientierung. RED x86/x64 mit synthetischen JPEGs und unabhängigen Eckpixeln auf dieser Produktbasis. `9e4b36cd` übernimmt die Option pro Vieweröffnung und stellt den JPEG-Weg einschließlich historischer Dimensionsprüfung mit der vorhandenen Windows Imaging Component wieder her. x86/x64-Nativmatrix vollständig GREEN, vier Plugin-Builds PASS. Echte Konfigurationsänderung und Bildanzeige im Plugin-Host sowie TIFF-Orientierung und weitere Paritätspunkte bleiben offen. [JPEG-Orientierung in WIC](https://learn.microsoft.com/en-us/windows/win32/wic/-wic-photoprop-system-photo-orientation)

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L182; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-PICTVIEW-0004](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L184-L197). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [7 historische Fundstelle(n), Originalzeilen 186–192](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L186-L192).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L196; kanonische ID-Anker im Gruppenindex. -->
