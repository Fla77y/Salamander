# Abnahmedetail – BUILD-01

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 4 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/BUILD-01.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/BUILD-01.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#build-01); [Gruppenindex](BUILD.md#build-01); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L7-L74), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/BUILD.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="build-01"></a>

### [ ] BUILD-01 – Komplette Vierfach-Buildmatrix (**P0**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **13.12.** Delta Debug/Release x64 und 24 Win32-SFX-Projektaufrufe/elf Sprachpakete auf ea75b869 GREEN, MSB4175 nicht reproduziert. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Kein vollständiger Win32-Solution-/Clean-Build.
- **Belegt / implementiert:** 09.12. ecf8be78 Delta Debug/Release x64 GREEN, Exit 0 später bestätigt; RC2-Paketbuild historisch. Einzelne Win32-Projekte sind keine vollständige Solution. PR #14 wurde bereits integriert (siehe Meilenstein M1); frühere Nicht-Merge-Aussage im Vertragszitat ist überholt. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/BUILD-01.md?plain=1#L24).
- **Offen / nächster fachlicher Schritt:** Vollständiger Clean-/Vierfachbuild auf demselben finalen SHA mit allen Projekten, Warnungs-/Binärinventar und Logs; kein Delta als Clean-Nachweis. [Ergänzende Fachquelle](BUILD-02.md#build-02).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#build-01); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Full-Rebuild Debug/Release x64, 24 Win32-SFX-Projektaufrufe und 32 HTML-Help-Projekte GREEN; vollständige Clean-/Vierfachmatrix offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Clean-Checkout/Solution mit Win32/x64 × Debug/Release; alle
  zugehörigen Projekte/Plugins/Ressourcen/Help; Warnungen als Fehler,
  exakte Toolset-/SDK- und CRT-Abhängigkeiten protokollieren.
- **Abnahme:** Vier erfolgreiche Builds auf **demselben SHA** mit
  Binärinventar und Buildlogs, kein ausgelassenes Projekt. PR #14
  erweitert die CI-Matrix, ist aber nicht gemergt/auf Ziel-SHA verifiziert.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 1976–2017](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1976-L2017). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Keine pauschale Schließung. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026 – Paket-Teilnachweis GREEN:** `manage.cmd --setup` auf `1b803c7d87f1d786ee210f93213ecf41df62a02a` erfolgreich; siehe PKG-02 und Journal J-20261125-34. Keine Schließung dieser ID; verbleibende Abnahmebedingungen unverändert.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `eb41dcf`:** isolierter englischer Win32-SFX-Buildprobe GREEN, reguläre elfsprachige Build-/Paketintegration im Folgecommit vorbereitet, Windows-GREEN und Funktionsbaseline offen. Siehe J-20261125-09.

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Delta-Solution x64 Debug/Release und 32 HTML-Hilfen PASS; keine vollständige Win32-Solution-Matrix. Zip2Sfx in Standardmodi ohne Build.0, siehe PKG-02. Siehe J-20261125-07. Keine pauschale Schließung.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** WER-Core 4/4 und x64-Plugin-PE-Prüfungen 66/66 PASS; kein vollständiger Win32-Solution-Build. Siehe J-20261125-06. Keine pauschale Schließung.

**25.11.2026, `8b9a31b`:** Delta-Solution Debug/Release x64, WER-Core Debug/Release x86/x64 4/4 und 66/66 x64-Plugin-ABI-Prüfungen PASS; kein kompletter Win32-Solution-Build. Gesamtregression 108/2/35, siehe QA-03.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Realer Clean-Solution-Build Debug/Release x64, MSBuild 18.12.3, 34 HTML-Help-Projekte PASS. Win32-Solution-Matrix weiterhin offen (WER-Core-Builds separat).

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Isolierte WER-Core-Vierfachmatrix PASS; keine vollständige Vierfach-Solution-/Clean-/Setup-Matrix.

**24.11.2026, `bb4443e6`:** Delta-Build Debug/Release x64 und HTML-Hilfe sowie `--test` PASS. Log `manage-20261124-210014-312-253ed1.log`. Keine neue vollständige Vierfach-/Clean-/Setup-Matrix.

**24.11.2026, `6839ef3e`, 20:09 CET:** Delta-Build Debug/Release x64 mit MSBuild 18.12.3 und HTML-Hilfe sowie `--test` PASS; Log `manage-20261124-200912-345-3c50c8.log`. Keine neue vollständige Vierfach-/Clean-/Setup-Matrix.
- **24.11.2026, 15:28, SHA `8a6de88`:** isolierter Debug-x64-Build für Legacy-Find erfolgreich, inklusive `fileswn5.cpp`; C2039 des 15:12-Laufs damit nachweislich behoben. Nicht als kompletter Debug+Release-Delta-Test, Vierfach-Solution oder sauberer Setup-Lauf werten.
- **24.11.2026, 15:12, SHA `3820e636`:** Debug-x64-Delta-Kompilierung **FAIL C2039** in `fileswn5.cpp`, Release-Build und alle `--test`-Schritte des kombinierten Laufs nicht erreicht. Korrektur des falsch verwendeten `HANDLES`-Makros eingecheckt; neuer realer Build ausstehend.
- **Fälle:** Clean-Checkout/Solution mit Win32/x64 × Debug/Release; alle
  zugehörigen Projekte/Plugins/Ressourcen/Help; Warnungen als Fehler,
  exakte Toolset-/SDK- und CRT-Abhängigkeiten protokollieren.
- **Abnahme:** Vier erfolgreiche Builds auf **demselben SHA** mit
  Binärinventar und Buildlogs, kein ausgelassenes Projekt. PR #14
  erweitert die CI-Matrix, ist aber nicht gemergt/auf Ziel-SHA verifiziert.
- **Quellen:** `src/vcxproj/salamand.sln`,
  `.github/workflows/pr-msbuild.yml`.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste BUILD-01](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L51-L74). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [17 historische Fundstelle(n), Originalzeilen 53–69](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L53-L69).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L73; kanonische ID-Anker im Gruppenindex. -->
