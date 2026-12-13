# Abnahmedetail – PKG-01

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 4 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/PKG-01.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/PKG-01.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-01); [Gruppenindex](PKG.md#pkg-01); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L7-L101), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="pkg-01"></a>

### [ ] PKG-01 – Vollständiges und byteidentisches Plugin-Paket (**P0**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **13.12.** SFX-Payload (Win32-Converter, elf Version-5-Sprachpakete) und identische UnRAR-DLL samt Lizenz in beiden x64-Buildvarianten auf ea75b869 GREEN. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Delta ohne Paket-Buildrecord, noch kein neues Archiv/Setup.
- **Belegt / implementiert:** 08.12. reale Portable-Pakete auf 6c296a74 mit je 33 SPLs/40 Sidecars PASS; 57924d7a synthetischer Provenienz-/Hash-Nachweis. Frühere Aussage »Paketphase nie erreicht« gilt nicht für spätere Teilnachweise. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/PKG-01.md?plain=1#L30).
- **Offen / nächster fachlicher Schritt:** Reale finale Paket-/Installer-/VM-Abnahme mit unabhängiger Positivliste, Modulhashes und Herkunft; 09.12. Delta-Build kein Paketnachweis. [Ergänzende Fachquelle](PKG-02.md#pkg-02).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-01); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Je Variante 33 SPLs, 40 Sidecars, fünf Pflichtmodule und SFX-/UnRAR-Payload GREEN; beide 7z-Tests und Installer-Kompilierungen GREEN; installierter Inhalt und Funktionsparität offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

**13.12.2026 – Release-Hash-/Provenienzgegenlauf `35aa99fb` (Artefakt-SHA `218bec2ec`):** Vier Artefaktnamen im Provenienzrecord bestätigt; beide Release-Dateien gegen lokales Manifest GREEN. Installierter Inhalt und Funktionsparität offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green). Keine pauschale Schließung.

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Geändertes, fehlendes, zusätzliches oder an falscher Stelle
  befindliches Plugin; SHA-256 aller Module; ABI/Export-Prüfung.
- **Abnahme:** Stagingliste = Buildliste, SHA-256 je Modul gleich,
  alle Pflichtplugins enthalten; negative Regressionen erzwingen FAIL.
  Die Staging-/Plugin-Inventarprüfungen aus PR #14 und #16
  wurden in `bugfix/v5.2` integriert. Der kombinierte Windows-Lauf
  scheiterte noch vor der Paketphase an einem synthetischen
  Verzeichnis-Fixture; echte Paketabnahme steht aus.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2226–2281](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2226-L2281). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Artefaktinventar und identische intern/öffentlich publizierte Release-Prüfsummen auf `57924d7a` für beide Paketmodi synthetisch PASS.** Kein neuer binärer Release-Nachweis.

**08.12.2026 – Drei synthetische Paket-Fixtures auf `49fcba1f` einschließlich 33 SPL und Bereinigung PASS.** Der Paketlauf auf `91f2ca32` erreichte die Archive und Setups wegen MSB4175 im ZIP-SFX-Build nicht.

**08.12.2026 – Beide realen Portable-Pakete auf 6c296a74 mit je 33 SPL und 40 Sidecars PASS; Installer-/VM-Gate offen.**

**08.12.2026 – Hilfstest inklusive 33 SPL und Herkunftsrecord PASS auf 6c296a74; realer Build PASS, Paketgegenlauf mit SkipBuild steht aus.**

**05.12.2026 – AUD-PKG-0002/0003.** Der vorhandene Abgleich von Buildbytes und Paket bleibt belegt, die Build-SHA-Zuordnung für Wiederverwendung fehlt. Ein isolierter Lauf der internen Paketauswahl nahm zusätzlich ein älteres Setup in das aktuelle Inventar auf.

**02.12.2026 – lokale äußere SHA256-Referenzwerte** für Release-Setup und 7z erfasst (J-20261202-05); Abgleich der VM-Dateien und vollständige Abnahme noch offen.

**02.12.2026 – Clean-VM-Teilnachweis (Nutzerbericht):** 6/7 Prüfpunkte PASS, Unicode-/Langpfadoperationen nicht bestätigt; Artefakthashes und formale vollständige Abnahme fehlen. Siehe J-20261202-04; keine Schließung.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Realer Stagingnachweis; finale unabhängige Installer-/Artefaktabnahme bleibt offen. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026 – Clean-VM-Funktionsabnahme PASS laut Nutzer:** korrigierter Paketstand im unmittelbar vorangegangenen Prüfschritt erfolgreich; siehe PKG-03/04 und J-20261125-35. Kein unabhängiger finaler Artefaktnachweis und keine pauschale Schließung.

**25.11.2026 – Paket-Teilnachweis GREEN:** `manage.cmd --setup` auf `1b803c7d87f1d786ee210f93213ecf41df62a02a` erfolgreich; siehe PKG-02 und Journal J-20261125-34. Keine Schließung dieser ID; verbleibende Abnahmebedingungen unverändert.

**Korrekturkandidat, Basis `51c938b4`:** automatische Bereitstellung aus offiziellem RARLAB-Quellarchiv `unrarsrc-7.2.7.tar.gz`, SHA-256 `01d903a7dcf413cb2925696d7796e48e38d471f79bfe7ef3ad2aebf6c12dbefd` (übereinstimmende [FreeBSD ports](https://cgit.freebsd.org/ports/tree/archivers/unrar/distinfo) und [Buildroot-Patch](https://lists.busybox.net/pipermail/buildroot/2026-July/806112.html)), Original-Lizenz `license.txt` SHA-256 `6ecc1687808b7d66b24f874755abfed7464d9751ed0001cd4e8e5d9bf397ff8a` laut Buildroot. Der offizielle Binärdownload war aus der Bearbeitungsumgebung nicht abrufbar; kein ungeprüftes Binary und kein Download-SFX wird ausgeführt. Versioniertes Quellarchiv wird per HTTPS bezogen (MacPorts-Transportfallback nur mit identischem Digest), bei jedem Aufruf verifiziert, frisch extrahiert und mit dem mitgelieferten `UnRARDll.vcxproj`, VS2026/v143, Windows SDK 10.0, Release x64 separat gebaut; identische DLL und unveränderte Lizenz in beide Hostvarianten. `Assert-UnrarRuntime` prüft AMD64 PE32+, DLL-Flag, Lizenzhash und Stage-Herkunftsidentität. Manager-Build und Setup-Build integriert, `-SkipBuild` fordert vorhandene korrekte Runtime; alte Build-Ausgaben allein belegen nicht ihre Provenienz. Beide Paketvarianten verlangen DLL, Lizenz, SPL und SLG vor Manifest; Release-Sollmenge jetzt 280 Dateien inkl. Hashmanifest (279 nichtgeneriert), neue exakte Negativfälle für fehlende DLL/Lizenz. Echter Opt-in-Test All fordert sämtliche laut Sollvertrag ausgelieferten SPLs (derzeit 33), die exakte UnRAR-DLL im Childprozess und den tatsächlichen englischen Erfolgstext `All plugins seem to work correctly.` aus `IDS_PLUGINTESTALLOK`, statt frühzeitig bei vier geladenen Modulen zu passieren. Bisherige Zielmodule, PID/HWND, Quellintegrität und PictView-Voraussetzung bleiben erhalten. Statischer Quellcheck, kein Windows-/MSBuild-/PowerShell-Lauf im Bearbeitungscontainer. Der komplette systematische Review dynamischer Imports bleibt offen: GitHub-Code-Suche lieferte keine verwendbaren Treffer, eine vollständige lokale `git grep`-Liste ist einzuholen (inkl. LoadLibrary/LoadLibraryEx/LdrLoadDll/GetProcAddress, Delay-Load und Prozessstarts). Die aktuelle stabile 7.2.7-Quelle ist nicht als frei von Sicherheitslücken belegt; RARLAB nennt in 7.30 beta 2 zusätzlich eine Korrektur übermäßiger Rekursion in unrar.dll; Aktualisierungs-/Lizenz- und GPL-Kompatibilitätsfreigabe bleiben erforderlich. Nächster Schritt `pwsh -NoProfile -File tools/release/tests/Test-Package-Helpers.ps1`, dann `manage.cmd --setup`, `manage.cmd --test-plugin-load --debug/--release`, `manage.cmd --test-all`, anschließend Clean-VM-Erststart und RAR4/5-Lesen/Entpacken separat. Keine Freigabe aus rein statischer Prüfung ableiten.

**25.11.2026 – echte Plugin-Manager-Initialisierung GREEN auf `1d278190`:** `--test-plugin-load --debug/--release` 4,986/4,726 s PASS; BMP-F3 und Plug-in Manager Test All für 7zip/checksum/filecomp/renamer, Unicode-Fixture unverändert, STA beendet. Logs `manage-20261125-140352-348-ee6b7b.log`, `manage-20261125-140357-779-f52bd8.log`. Keine vollständige Funktionsabnahme aller Plugins.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `eb41dcf`:** isolierter englischer Win32-SFX-Buildprobe GREEN, reguläre elfsprachige Build-/Paketintegration im Folgecommit vorbereitet, Windows-GREEN und Funktionsbaseline offen. Siehe J-20261125-09.

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Je Modus 33/33 SPLs und 38/38 Sidecars SHA-256-identisch, 5 Pflichtmodule, keine nicht deklarierten SPLs. Paketinhalt technisch belegt, SFX-Ressourcen-/Funktionslücke siehe PKG-02. Siehe J-20261125-07. Keine pauschale Schließung.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Synthetische Inventar-/Payload-Validatoren PASS; aktueller realer 33-Plugin-Paketnachweis noch offen, nächster Build/Setup-Gegenlauf. Siehe J-20261125-06. Keine pauschale Schließung.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Reale Staging-SHA-256-Prüfung 35/35 SPLs und 40/40 Runtime-Sidecars je Variante, fünf Pflichtmodule, keine nicht deklarierten SPLs PASS. Beide 7z-Integritätstests und Inno-Kompilierungen PASS. Unabhängiger finaler Archiv-/Installer-Inhaltsabgleich noch offen.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Synthetische Staging-/SHA256-Verträge und ABI PASS; reale Pakete noch zu erzeugen und prüfen.
- **Lücke:** Pflichtdateien werden geprüft, aber noch nicht alle gebauten
  `.spl` auf exakten Inhalt und vollständige Stagingliste im grünen Stand.
- **Fälle:** Geändertes, fehlendes, zusätzliches oder an falscher Stelle
  befindliches Plugin; SHA-256 aller Module; ABI/Export-Prüfung.
- **Abnahme:** Stagingliste = Buildliste, SHA-256 je Modul gleich,
  alle Pflichtplugins enthalten; negative Regressionen erzwingen FAIL.
  Die Staging-/Plugin-Inventarprüfungen aus PR #14 und #16
  wurden in `bugfix/v5.2` integriert. Der kombinierte Windows-Lauf
  scheiterte noch vor der Paketphase an einem synthetischen
  Verzeichnis-Fixture; echte Paketabnahme steht aus.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste PKG-01](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L65-L101). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [30 historische Fundstelle(n), Originalzeilen 67–96](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L67-L96).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L100; kanonische ID-Anker im Gruppenindex. -->
