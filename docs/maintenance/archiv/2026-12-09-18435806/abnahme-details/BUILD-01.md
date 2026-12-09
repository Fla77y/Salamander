# Abnahmedetail – BUILD-01

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#build-01); [Gruppenindex](BUILD.md#build-01); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L7-L74), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/BUILD.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="build-01"></a>

### [ ] BUILD-01 – Komplette Vierfach-Buildmatrix (**P0**, TEILBELEGT)

> Vollständige ursprüngliche ID-Sektion: [Zeilen 1976–2017](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1976-L2017). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Keine pauschale Schließung. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026 – Paket-Teilnachweis GREEN:** `manage.cmd --setup` auf `1b803c7d87f1d786ee210f93213ecf41df62a02a` erfolgreich; siehe PKG-02 und Journal J-20261125-34. Keine Schließung dieser ID; verbleibende Abnahmebedingungen unverändert.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `eb41dcf`:** isolierter englischer Win32-SFX-Buildprobe GREEN, reguläre elfsprachige Build-/Paketintegration im Folgecommit vorbereitet, Windows-GREEN und Funktionsbaseline offen. Siehe J-20261125-09.

- [Historischer Eintrag: 25.11.2026, lokaler Bestandsgegenlauf nach 1eb28c5 (kein separater HEAD-/Statusausdruck): git pull --ff-only origin bugfix/v5.2 meldet Already up to date; …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L19) — vollständigen Wortlaut bei Bezug lesen.

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Delta-Solution x64 Debug/Release und 32 HTML-Hilfen PASS; keine vollständige Win32-Solution-Matrix. Zip2Sfx in Standardmodi ohne Build.0, siehe PKG-02. Siehe J-20261125-07. Keine pauschale Schließung.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** WER-Core 4/4 und x64-Plugin-PE-Prüfungen 66/66 PASS; kein vollständiger Win32-Solution-Build. Siehe J-20261125-06. Keine pauschale Schließung.

**25.11.2026, `8b9a31b`:** Delta-Solution Debug/Release x64, WER-Core Debug/Release x86/x64 4/4 und 66/66 x64-Plugin-ABI-Prüfungen PASS; kein kompletter Win32-Solution-Build. Gesamtregression 108/2/35, siehe QA-03.

- [Historischer Eintrag: 24.11.2026, 23:30:53–23:33:48 CET, sauberer Windows-HEAD 3e083068fc0b660dc490f833f415400f89fea6c7: --build-delta --test PASS (00:01:35.632, Log manage-2026 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L27) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026, 22:55:14–22:57:35 CET, sauberer tracked Windows-HEAD b43a219150df78ec9845e910bd116bdf6dae5e77: manage.cmd --build-clean --test teilweise PASS, …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L29) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 24.11.2026 – ausdrücklicher Nutzerauftrag (A0-Ausnahme ausschließlich für DemoMenu/DemoPlug, A1/A2/A4, UP-01/02/03, WIC-07): stabilen Referenzbranch baseli …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L31) — vollständigen Wortlaut bei Bezug lesen.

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
