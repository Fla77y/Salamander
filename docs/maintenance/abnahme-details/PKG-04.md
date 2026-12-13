# Abnahmedetail – PKG-04

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 1 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/PKG-04.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/PKG-04.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-04); [Gruppenindex](PKG.md#pkg-04); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L295-L387), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="pkg-04"></a>

### [ ] PKG-04 – Saubere VM: Installer, Deinstallation, Upgrade (**P0**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** RC2 Nutzer-Teilbericht, keine formale Upgrade-/Rollback-Abnahme. 03.12. eigener Installationsdateisatz/Hashes PASS, Profilimport-Diagnose blockiert GUI; neue Shortcut-/Registrierungs-/Deinstallationsregressionen 08.12. vorbereitet. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/PKG-04.md?plain=1#L24).
- **Offen / nächster fachlicher Schritt:** VM-Versuche laut Nutzerentscheidung 03.12. zurückgestellt. Danach sauberer Standardbenutzer/Snapshot, Installation, Deinstallation, Upgrade/Rollback, eigene Daten erhalten; keine Registry-Bereinigung oder automatische Altprofilbestätigung. [Ergänzende Fachquelle](../../../tools/release/Release-5.2-Gates.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-04); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

**13.12.2026 – Release-Hash-/Provenienzgegenlauf `35aa99fb` (Artefakt-SHA `218bec2ec`):** Reale Release-Setup-Datei gegen lokales SHA-256-Manifest GREEN; Installer-Smoke auf diesem Artefakt mit unabhängig extrahierter portabler Referenz noch offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green). Keine pauschale Schließung.

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Separater frischer Snapshot; interaktive Installation,
  Verknüpfungen, Start/F1/F3/Plugins, vollständige Deinstallation;
  separater 5.0→5.2-Upgrade-/Rollback-Snapshot.
- **Abnahme:** Programmdateien/Shortcuts bereinigt; Benutzerdaten und
  fremde Installationen unberührt; alter Registry-Stand erhalten;
  Protokoll, Screenshots, OS-Build, Datum, SHA, Hashes.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2389–2426](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2389-L2426). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Automatischer Startmenü-Link-Gegenlauf (AUD-PKG-0001; IMPLEMENTED_UNVERIFIED).** Der Release-Workflow aktiviert `-VerifyStartMenuShortcut`. Die neue Probe prüft im eigenen Testkonto Ziel und Arbeitsverzeichnis des Links, eine leere Argumentliste und das Entfernen des Links. Das Paket-Gate verlangt diese Abdeckung im Workflow und die Übereinstimmung mit der Installerquelle. Windows-, CI- und Clean-VM-Nachweise ausstehend.

**08.12.2026 – Lebenszyklus der Inno-Registrierung (AUD-PKG-0001; IMPLEMENTED_UNVERIFIED).** Der Release-Installer-Smoke prüft vorab, dass im Testkonto keine Release-Registrierung existiert. Nach Setup muss der registrierte Installationspfad exakt dem Testordner entsprechen. Nach der Deinstallation werden Registrierungs- und Dateiinventar gemeinsam geprüft. Die vorhandene Paketregression verknüpft den Smoke mit Release-AppId und per-user Modus der Installerquelle. Windows-Gegenläufe ausstehend.

**08.12.2026 – Automatisiertes Restinventar bei der Deinstallation (AUD-PKG-0001; IMPLEMENTED_UNVERIFIED).** Der Release-Workflow ruft weiterhin den Installer-Smoke auf. Nach der Deinstallation verlangt er ein leeres Anwendungsinventar neben einer nach dem Setup erzeugten Testdatei mit unverändertem SHA-256. Synthetische Positiv-/Negativfälle im registrierten Paket-Gate prüfen verbliebene SPL- und Inno-Dateien unabhängig von der Host-EXE sowie den Schutz der Testdatei. Reale Installer-, Shortcut-, Upgrade- und Clean-VM-Prüfung ausstehend.

**02.12.2026 – RC2:** Nutzer bestätigt abschließend „Alles in Ordnung“; separate VM-Hash-/OS-/Upgrade-Nachweise fehlen; siehe J-20261202-06, keine Schließung.

**02.12.2026 – lokale äußere SHA256-Referenzwerte** für Release-Setup und 7z erfasst (J-20261202-05); Abgleich der VM-Dateien und vollständige Abnahme noch offen.

**02.12.2026 – Clean-VM-Teilnachweis (Nutzerbericht):** 6/7 Prüfpunkte PASS, Unicode-/Langpfadoperationen nicht bestätigt; Artefakthashes und formale vollständige Abnahme fehlen. Siehe J-20261202-04; keine Schließung.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Keine pauschale Schließung. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026 – Clean-VM-Funktionsabnahme PASS laut Nutzer:** korrigierter Paketstand im unmittelbar vorangegangenen Prüfschritt erfolgreich; siehe PKG-03/04 und J-20261125-35. Kein unabhängiger finaler Artefaktnachweis und keine pauschale Schließung.

**25.11.2026 – Paket-Teilnachweis GREEN:** `manage.cmd --setup` auf `1b803c7d87f1d786ee210f93213ecf41df62a02a` erfolgreich; siehe PKG-02 und Journal J-20261125-34. Keine Schließung dieser ID; verbleibende Abnahmebedingungen unverändert.

Neue DLL-Paketierung und Erststartkorrektur siehe PKG-02. Clean-VM-Test mit korrigiertem Paket, RAR-Funktions- und Upgrade-/Rollback-Abnahme offen.

**25.11.2026:** Installer auf `1d278190` erfolgreich erzeugt, neue unabhängige Prüfung der installierten Dateimenge implementiert (siehe PKG-02). Installation/Upgrade/Deinstallation in sauberer VM weiterhin offen.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Debug-/Release-Installer erfolgreich kompiliert; reale Installation/Upgrade/Uninstall nicht ausgeführt. Siehe J-20261125-07. Keine pauschale Schließung.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Release-Setup erfolgreich kompiliert, 7.342.543 Bytes; weder Installation noch Deinstallation/Upgrade in diesem Lauf ausgeführt.
- **Fälle:** Separater frischer Snapshot; interaktive Installation,
  Verknüpfungen, Start/F1/F3/Plugins, vollständige Deinstallation;
  separater 5.0→5.2-Upgrade-/Rollback-Snapshot.
- **Abnahme:** Programmdateien/Shortcuts bereinigt; Benutzerdaten und
  fremde Installationen unberührt; alter Registry-Stand erhalten;
  Protokoll, Screenshots, OS-Build, Datum, SHA, Hashes.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste PKG-04](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L335-L387). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [46 historische Fundstelle(n), Originalzeilen 337–382](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L337-L382).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L386; kanonische ID-Anker im Gruppenindex. -->
