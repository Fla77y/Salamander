# Auditdetail – AUD-PLUGIN-PICTVIEW-0005

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0005); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0005); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L198-L216), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0005"></a>

## AUD-PLUGIN-PICTVIEW-0005 – Eingebettete ICC-Profile im WIC-Decoder berücksichtigen

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 710ca659: ICC-Frame-Kontexte (max. 16), Standard-sRGB/IWICColorTransform vor EXIF, 32bppBGRA/Größenlimit; additive transparente ICC-PNG-Sollpixelprobe. Kein Windows-RED/GREEN zum Produktauftrag belegt. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2520).
- **Offen / nächster fachlicher Schritt:** Native ICC-Vollbild-/Thumbnail-Pixel/Alpha-Regression, Hostprüfung. Monitorprofil, weitere Quellprofile, farbverwaltete eingebettete Vorschauen und Export-Profil-/Metadatenerhalt offen; nicht als vollständiges Farbmanagement darstellen. [Abnahmevertrag WIC-06](../abnahme-details/WIC-06.md#wic-06).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0005); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1677–1684](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1677-L1684). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · ADVANCED · A0/A7/A8/A10 · WIC-01/03/06.**

> Historischer identischer Nachweis: [Originaljournal, Zeile 2520](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2520).

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L206; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-PICTVIEW-0005](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L208-L216). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [2 historische Fundstelle(n), Originalzeilen 210–211](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L210-L211).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L215; kanonische ID-Anker im Gruppenindex. -->
