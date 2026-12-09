# Abnahmedetail – PKG-05

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 0 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/PKG-05.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/PKG-05.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-05); [Gruppenindex](PKG.md#pkg-05); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L388-L408), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="pkg-05"></a>

### [ ] PKG-05 – Authenticode, rechtliche Freigabe, Public Artifact (**P0**, BLOCKIERT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** 24.11. Build/Test/Setup 28c18a48 PASS; Inno Setup 6.7.4 meldete Non-commercial use only. Das ist keine Rechts-/Signingfreigabe. Öffentlicher Manifestvertrag bleibt separat. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/PKG-05.md?plain=1#L26).
- **Offen / nächster fachlicher Schritt:** Verbindliche Signing-/Redistributionsentscheidung einschließlich Inno-/Drittanbieterlizenzen und exaktes finales öffentliches Release-Artefakt; keine Veröffentlichung vor GO. [Ergänzende Fachquelle](../../../tools/release/Release-5.2-Gates.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-05); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Signatur der finalen EXE/DLL/SPL/Setup **oder** ausdrücklich
  akzeptierte Veröffentlichung ohne Signatur; Lizenz- und Herkunftsprüfung;
  öffentliches ZIP enthält ausschließlich Release-7z, Release-Setup
  und `SHA256SUMS-Release.txt`.
- **Abnahme:** Dokumentierte Signing-/Redistribution-Entscheidung,
  validierte Signaturen bzw. offengelegter Unsigned-Status,
  sauberes finales Release-Manifest. Produkt-/Rechtsentscheidung
  kann kein automatisierter Test ersetzen.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2427–2438](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2427-L2438). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Inno Setup 6.7.4 meldet Non-commercial use only; keine Lizenz-/Signatur-/Redistributionsfreigabe abgeleitet, keine Veröffentlichung.
- **Fälle:** Signatur der finalen EXE/DLL/SPL/Setup **oder** ausdrücklich
  akzeptierte Veröffentlichung ohne Signatur; Lizenz- und Herkunftsprüfung;
  öffentliches ZIP enthält ausschließlich Release-7z, Release-Setup
  und `SHA256SUMS-Release.txt`.
- **Abnahme:** Dokumentierte Signing-/Redistribution-Entscheidung,
  validierte Signaturen bzw. offengelegter Unsigned-Status,
  sauberes finales Release-Manifest. Produkt-/Rechtsentscheidung
  kann kein automatisierter Test ersetzen.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste PKG-05](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L402-L408). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [4 historische Fundstelle(n), Originalzeilen 404–407](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L404-L407).
