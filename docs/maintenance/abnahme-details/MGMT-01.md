# Abnahmedetail – MGMT-01

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 2 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/MGMT-01.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/MGMT-01.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#mgmt-01); [Gruppenindex](MGMT.md#mgmt-01); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L7-L48), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/MGMT.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="mgmt-01"></a>

### [ ] MGMT-01 – Gesamter Update-/Build-/Test-/Setup-Ablauf (**P1**, OFFEN)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **13.12.** Regulärer Delta-Build ea75b869 GREEN, 43.026 s, einschließlich SFX, UnRAR und HTML-Hilfe. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Nächster Teilnachweis `manage.cmd --build --setup`; kein vollständiger Update-/Test-/Setup-Gesamtlauf.
- **Belegt / implementiert:** RC2 Setup e93553b7 GREEN; kombinierter Clean-Build/Test/Setup auf 28c18a48 PASS. Kein vollständiger autorisierter Update-Gesamtlauf belegt. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/MGMT-01.md?plain=1#L32).
- **Offen / nächster fachlicher Schritt:** Gesamtablauf mit expliziter Update-Autorisierung, Fehlercodes, Reihenfolge und Wiederholung; finale Paket-/Clean-Build-Nachweise nach Produktabnahme.
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#mgmt-01); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Kombinierter `--build --setup` GREEN, geprüfter SkipBuild statt Doppelrebuild; autorisierter Update-/Test-/Setup-Gesamtablauf und Clean-Nachweis offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Autorisiert auf sauberem Test-Checkout
  `manage.cmd --update --build --test-all --setup`; zusätzlich
  `--build-clean`, Delta/Normal-Build und deren wiederholte Aufrufe.
- **Abnahme:** Eindeutiger Commit vor/nach Update, korrekte Reihenfolge,
  alle Outputs und Fehlercodes, keine nicht autorisierten Änderungen.
  `--update` nur nach ausdrücklicher Zustimmung.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2043–2070](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2043-L2070). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Keine pauschale Schließung. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `eb41dcf`:** isolierter englischer Win32-SFX-Buildprobe GREEN, reguläre elfsprachige Build-/Paketintegration im Folgecommit vorbereitet, Windows-GREEN und Funktionsbaseline offen. Siehe J-20261125-09.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Vollregression 110/0/35 PASS; aktueller Build-/Setup-Paketgegenlauf noch offen. Siehe J-20261125-06. Keine pauschale Schließung.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Kombinierter Clean-Build/Test/Setup real PASS, vier lokale Pakete, 00:05:18.722. Autorisierter kombinierter Update-Ablauf offen.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Laufzeitausgabe im erfolgreichen Volltest nachgewiesen; Clean-Build/Setup und kombinierter Update-Ablauf offen.

**24.11.2026, Nutzerauftrag (A4 / MGMT-01, MGMT-02):** Gesamtlaufzeit eines `manage.cmd`-Aufrufs am Ende ausgeben. In `tools/Manage-Salamander.ps1` startet eine monotone `System.Diagnostics.Stopwatch` am Skripteinstieg; der bestehende `finally`-Block gibt vor `Stop-Transcript` die Laufzeit als `Gesamtlaufzeit: HH:mm:ss.fff` (Gesamtstunden auch über 24 h) aus, auch bei regulär abgefangenen Fehlern und Hilfe. Die Zeit umfasst alle angeforderten Schritte einschließlich Wartezeiten, nicht den nachgelagerten Transcript-Abschluss/Clipboard-Export oder den Prozessstart des CMD-Wrappers. Exitcodes, bestehende Protokollierung und Clipboard-Verhalten unverändert. Keine Testdateien geändert (A8), kein neuer Windows-Lauf belegt. Nächster Schritt: `manage.cmd --help` (Exit 0), `manage.cmd --invalid-option` (Exit 1), jeweils Laufzeit im Terminal/Log prüfen; anschließend der noch ausstehende `manage.cmd --test-all`. Release NO-GO unverändert.
- **24.11.2026:** Zwei x64-Delta-Builds nach Wechsel zu `.Build/` PASS (ca. 122 s / 8 s). Vollständiger autorisierter `--update --build --test-all --setup`-Lauf fehlt weiter.

- **Fälle:** Autorisiert auf sauberem Test-Checkout
  `manage.cmd --update --build --test-all --setup`; zusätzlich
  `--build-clean`, Delta/Normal-Build und deren wiederholte Aufrufe.
- **Abnahme:** Eindeutiger Commit vor/nach Update, korrekte Reihenfolge,
  alle Outputs und Fehlercodes, keine nicht autorisierten Änderungen.
  `--update` nur nach ausdrücklicher Zustimmung.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste MGMT-01](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L37-L48). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [5 historische Fundstelle(n), Originalzeilen 39–43](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L39-L43).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L47; kanonische ID-Anker im Gruppenindex. -->
