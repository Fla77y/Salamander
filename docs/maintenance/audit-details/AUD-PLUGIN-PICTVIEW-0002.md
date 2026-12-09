# Auditdetail – AUD-PLUGIN-PICTVIEW-0002

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0002); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0002); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L121-L146), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0002"></a>

## AUD-PLUGIN-PICTVIEW-0002 – WIC-Thumbnails übergehen die gespeicherte Bildgrößengrenze und Vorschauoption

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** e21c5810: native Regression x86/x64 und Debug/Release-x64-Delta-Build PASS. Produktseitige Thumbnail-Optionen ergänzt, echter Config-/Panelnachweis offen. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-PLUGIN-PICTVIEW-0002.md?plain=1#L11).
- **Offen / nächster fachlicher Schritt:** Echte schnelle/zweite Hostpassage mit unterscheidbarer eingebetteter Vorschau und Vollbild sowie MaxThumbImgSize/IgnoreThumbnails in isoliertem Profil prüfen. [Abnahmevertrag WIC-03](../abnahme-details/WIC-03.md#wic-03).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0002); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1611–1619](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1611-L1619). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · STANDARD · A0/A7/A8/A10 · WIC-03, WIC-06.** Historischer Befund `b544e1417e89780852278bbe6f8421f542a67845`, am HEAD `65f43da367dd1b14634ee4850780a3dbbb637760` bestätigt; Vergleich mit `8380045b^`. Native Regression x86/x64 und Debug/Release-x64-Delta-Build auf `e21c5810ebcf2e7c8b5d93e527af10ebbb72b00c` PASS; echter Thumbnail-Host und Config-Abnahme offen.

- **Befund.** Der Advanced-Dialog bindet `IgnoreThumbnails` und `MaxThumbImgSize` weiterhin an seine sichtbaren Steuerelemente. Die Konfiguration speichert beide Optionen. Bei einer Änderung fordert das Plugin mit `CMD_INTERNAL_REREADTHUMBS` eine Aktualisierung der Vorschaubilder an. Der frühere Loader setzte die Option für eingebettete Thumbnails im schnellen Pass und prüfte die benutzerspezifische Megapixelgrenze. Der aktive Callback verwirft `fastThumbnail`, liest beide Einstellungen nicht und verwendet immer `DecodeFirstFrame`. Das Speicherlimit im allgemeinen Decoder ist unabhängig von der einstellbaren Thumbnailgrenze. [Dialog](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/pictview/dialogs.cpp#L616) · [Konfigurationsänderung](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/pictview/pictview.cpp#L944) · [Aktiver Loader](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/pictview/thumbs.cpp#L820) · [WIC-Umstellung](https://github.com/Fla77y/Salamander/commit/8380045b)
- **Abnahme.** Einen gewöhnlichen JPEG- oder TIFF-Satz mit unabhängiger eingebetteter Vorschau und unterscheidbarem Vollbild verwenden. Beide Einstellungen einzeln im isolierten Profil umstellen. Den schnellen und zweiten Hostpass sowie die Pixel und Größenentscheidung prüfen. WIC-Vorschaufunktion und Fallback müssen bei Codecs ohne eingebettete Vorschau den belegten Vertrag einhalten. Das bestehende WIC-Limit dient weiter dem allgemeinen Decoder.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L130; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-PICTVIEW-0002](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L132-L146). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [8 historische Fundstelle(n), Originalzeilen 134–141](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L134-L141).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L145; kanonische ID-Anker im Gruppenindex. -->
