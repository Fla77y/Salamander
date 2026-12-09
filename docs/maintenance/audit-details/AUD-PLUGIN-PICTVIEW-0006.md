# Auditdetail – AUD-PLUGIN-PICTVIEW-0006

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0006); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0006); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L217-L240), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0006"></a>

## AUD-PLUGIN-PICTVIEW-0006 – GIF-Teilbilder, Disposal und Verzögerungen berücksichtigen

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 2464109f GIF-Canvas/Disposal 2/3/Delay; 1d093d25 sequenzielle Canvas und threadgebundener Timer, transaktionale Veröffentlichung/Close. Additive unabhängige GIF-Pixel/Timingfälle; Windows-Abnahme des Auftrags nicht belegt. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2528).
- **Offen / nächster fachlicher Schritt:** Native und echte Fensteranimation, Stop/Navigation/Transformation, Fehler-/Close-Pfade prüfen; konfigurierter Hintergrund, Netscape-Looplimit, Pixelaspekt, Weiterlaufen nach manueller Aktion nicht als vollständig erhalten nachgewiesen. [Abnahmevertrag WIC-04](../abnahme-details/WIC-04.md#wic-04).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0006); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1685–1695](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1685-L1695). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2528](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2528).


**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · ADVANCED · A0/A7/A8/A10 · WIC-01/03/04/06.**

> Historischer identischer Nachweis: [Originaljournal, Zeile 2524](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2524).

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L228; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-PICTVIEW-0006](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L230-L240). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [4 historische Fundstelle(n), Originalzeilen 232–235](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L232-L235).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L239; kanonische ID-Anker im Gruppenindex. -->
