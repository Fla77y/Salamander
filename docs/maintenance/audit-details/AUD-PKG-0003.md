# Auditdetail – AUD-PKG-0003

**13.12.2026 – Release-Hash-/Provenienzgegenlauf `35aa99fb` (Artefakt-SHA `218bec2ec`):** Realer Provenienzrecord enthält exakt vier erwartete Artefakte bei SkipInstaller=False; lokale Release-Manifestprüfung GREEN. Realer SkipInstaller-/Altdatei-/Abbruchnachweis bleibt offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green). Keine pauschale Schließung.

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Realer Lauf mit beiden Installern und beiden Archiven GREEN; Abschlussliste exakt vier erwartete Dateien. JSON/Manifest nicht separat eingesehen; realer SkipInstaller-/Altdatei-/Abbruchnachweis weiterhin offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-pkg-0003); [Gruppenindex](PKG.md#aud-pkg-0003); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L188-L224), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-pkg-0003"></a>

## AUD-PKG-0003 – Internes Paketmanifest zählt ältere Setup-Dateien mit

### Arbeitsstand und Restrisiko (09.12.2026)

- **13.12.** Delta-Gegenlauf ea75b869 einschließlich Win32-SFX GREEN, MSB4175 nicht reproduziert; kein Full-Buildrecord und keine reale Paketphase. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Reale Herkunfts-/Hashpublikation bleibt bis zum Rebuild/Setup-Gegenlauf offen.
- **Belegt / implementiert:** 57924d7a: inkonsistente zweite Prüfsummenabfrage RED→GREEN; gemeinsame geprüfte Hashliste in inertem Inventar mit/ohne Installer PASS; Alt-Setup-Auswahl korrigiert. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-PKG-0003.md?plain=1#L11).
- **Offen / nächster fachlicher Schritt:** Reale Paket-/SkipInstaller-Ausgabe mit altem Setup und Abbruchfall prüfen, exakte tatsächlich erzeugte Dateiliste; fremde Altdateien nicht löschen. [Abnahmevertrag PKG-01](../abnahme-details/PKG-01.md#pkg-01).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-pkg-0003); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1664–1676](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1664-L1676). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – `57924d7a`.** Deterministische Simulation abweichender Bytes bei einem zweiten Prüfsummen-Lesezugriff belegt auf `98ebe60c` widersprüchliche Manifestwerte (RED, Exit 1). Gemeinsame Hashliste und echte Publikationslogik im inerten Testinventar jeweils mit und ohne Installer GREEN. Reale Paketabnahme weiter durch den zuletzt beim ZIP-SFX-Build dokumentierten MSB4175 blockiert.

**08.12.2026.** Synthetisches Ausgabeinventar auf Teststand `49fcba1f` einschließlich liegengebliebener Setups, fehlender Ausgaben, unveränderter Altartefakte und vollständiger Fixture-Bereinigung PASS. Neuer realer Lauf auf `91f2ca32` vor Staging durch MSB4175 blockiert, Installer-/VM-Abnahme ausstehend.

**P1 · CONFIRMED_RUNTIME · IMPLEMENTED_UNVERIFIED · STANDARD · A4/A5/A8/A10 · PKG-01, PKG-02.** Historischer Quellstand `5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee`; Befund am HEAD `06e868a3087b338488abb3a3bd0081e98b6094cf` bestätigt. Umsetzung und Regression siehe Dokumentkopf vom vorherigen Schritt. PowerShell-Hilfstests auf 42b07f65 und 6c296a74 PASS; realer SkipInstaller-Paketlauf auf 6c296a74 mit exakt zwei Archiven in Abschlussliste PASS, Manifestinhalt nicht separat gelesen; Installer-/VM-Abnahme offen.

- **Befund.** `-SkipInstaller` überspringt das Erzeugen und die auf diesen Zweig beschränkte Behandlung vorhandener Setups. Anschließend wählt der Packager alle passenden Archive und Setup-Dateien im wiederverwendeten Ausgabeordner für das interne Manifest und die Abschlussliste aus. Ausgeführt wurde die aus dem PowerShell-AST geladene produktive Auswahl mit einem eigenen inerten Archiv und einer älteren inerten Setup-Datei. Sie listete beide. Das öffentliche Manifest nutzt eine explizite, von `-SkipInstaller` abhängige Liste. Der öffentliche CI-Schritt isoliert zusätzlich das freigegebene Dateiset. [Installerzweig](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/tools/release/Update-Build-Test-Package.ps1#L193) · [Interne und öffentliche Inventare](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/tools/release/Update-Build-Test-Package.ps1#L209) · [CI-Dateiset](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/.github/workflows/pr-release-package.yml#L86)
- **Abnahme.** Synthetisches Ausgabeinventar vor dem Lauf mit einem alten Setup belegen und den erwarteten internen Umfang bei `-SkipInstaller` prüfen. Manifest und Abschlussliste aus den tatsächlich im aktuellen Lauf erzeugten und geprüften Dateien bilden. Ein abgebrochener Lauf braucht einen klar vom erfolgreichen Lauf unterscheidbaren Ausgabestand. Fremde Altdateien im Ausgabeordner dürfen dabei nicht automatisch gelöscht werden.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L201; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PKG-0003](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L203-L224). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [19 historische Fundstelle(n), Originalzeilen 205–223](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L205-L223).
