# Auditdetail – AUD-PLUGIN-PICTVIEW-0003

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0003); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0003); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L147-L171), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0003"></a>

## AUD-PLUGIN-PICTVIEW-0003 – Thumbnail-Abbruch wird erst nach vollständiger WIC-Dekodierung geprüft

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** Kooperativer Abbruch zwischen WIC-Aufrufen und Pixelstreifen implementiert; native x86/x64-Abbruchregression und x64-Delta-Build auf 06e868a… PASS laut Karte. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-PLUGIN-PICTVIEW-0003.md?plain=1#L11).
- **Offen / nächster fachlicher Schritt:** Echten Thumbnail-Host mit Pfadwechsel und Cancel während Dekodierung prüfen; nicht behaupten, jeder blockierende WIC-Aufruf sei unterbrechbar. [Abnahmevertrag WIC-03](../abnahme-details/WIC-03.md#wic-03).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0003); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1620–1628](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1620-L1628). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · ADVANCED · A0/A7/A10 · WIC-03, QA-03.** Historischer Befund `b544e1417e89780852278bbe6f8421f542a67845`, am HEAD `e21c5810ebcf2e7c8b5d93e527af10ebbb72b00c` bestätigt; Umsetzung mit kooperativem Abbruch zwischen WIC-Aufrufen und Pixelstreifen siehe jüngsten Dokumentkopf. Native Abbruchregression x86/x64 und Debug/Release-x64-Delta-Build auf `06e868a3087b338488abb3a3bd0081e98b6094cf` PASS; echter Thumbnail-Host/Panelwechsel offen.

- **Befund.** Der SDK-Vertrag beschreibt den während `LoadThumbnail` blockierten Panelwechsel und verlangt Abbruchabfragen auch vor der Pufferverarbeitung. Der aktuelle Loader prüft vor `DecodeFirstFrame`, danach und zwischen den an den Host übergebenen Zeilenblöcken. `DecodeFirstFrame` öffnet den Decoder und materialisiert den vollständigen BGRA-Frame in einem `CopyPixels`-Aufruf. Die 16-Zeilen-Schleife beginnt nach dieser Arbeit. Das feste 256-MiB-Ausgabelimit des Decoders begrenzt die Framebytes. Die Reaktionszeit auf Abbruch ist für die Decoderphase offen. [SDK-Vertrag](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/shared/spl_thum.h#L45) · [Thumbnail-Callback](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/pictview/thumbs.cpp#L841) · [Vollbilddecode](https://github.com/Fla77y/Salamander/blob/b544e1417e89780852278bbe6f8421f542a67845/src/plugins/pictview/WicImageDecoder.cpp#L60)
- **Abnahme.** Den bestehenden Host-Callback mit einem kontrollierbaren Thumbnail-Maker und kleinem, gewöhnlichem Bild testen. Abbruch während der Decoderarbeit deterministisch beobachten und zwischen Decoderzeit und Hostübergabe unterscheiden. Einen Gegenlauf im echten Panel mit Pfadwechsel und unveränderten Quelldateien ergänzen. Der native Codecvertrag prüft Endungen und Pixel. Ein Messnachweis für die Panelreaktionszeit fehlt.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L156; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-PICTVIEW-0003](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L158-L171). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [7 historische Fundstelle(n), Originalzeilen 160–166](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L160-L166).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L170; kanonische ID-Anker im Gruppenindex. -->
