# Abnahmedetail – PKG-03

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 3 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/PKG-03.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/PKG-03.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-03); [Gruppenindex](PKG.md#pkg-03); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L233-L294), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="pkg-03"></a>

### [ ] PKG-03 – Saubere Windows-11-VM: portable Variante (**P0**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** RC2 e93553b7 Nutzer-Teilbericht und abschließende allgemeine Bestätigung; separate VM-Hashes/OS-/vollständige Logs fehlen. Reale Portable-Pakete 6c296a74 belegt; neuer Wurzel-Reparse-Test nicht verifiziert. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/PKG-03.md?plain=1#L26).
- **Offen / nächster fachlicher Schritt:** Nutzerentscheidung 03.12.: weitere VM-Versuche bis Produktkorrekturen/Automatisierung zurückstellen. Frischen Snapshot ohne Entwicklerwerkzeuge mit finalem 7z und exakten Hashes danach vollständig prüfen. [Ergänzende Fachquelle](../../../tools/release/Release-5.2-Gates.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#pkg-03); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Frischer Snapshot ohne VS, Windows SDK oder separat
  installiertes VC++-Redist; heruntergeladenes finales 7z prüfen,
  entpacken/starten, F1-Hilfe, Plugins, F3 für BMP/PNG/JPEG/TIFF,
  Unicode/Langpfade, normal schließen, Event Viewer/DLL-Fehler prüfen.
- **Abnahme:** Vollständiger protokollierter PASS auf **exakten finalen
  Artefakthashes**. Eine CI-Runner-VM mit Entwicklerwerkzeugen zählt nicht.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2353–2388](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2353-L2388). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Portables Paketmanifest (AUD-PKG-0001; IMPLEMENTED_UNVERIFIED).** Auch im Aufruf ohne den zusätzlichen Release-Positivlistenmodus prüft der Validator die direkte Extraktionswurzel vor der Inventarisierung und dem Manifestlesen. Der automatisierte Negativfall verwendet das identische gültige Paket über einen Verzeichnisverweis und verlangt die konkrete Wurzelablehnung. Reale Portable-Abnahme ausstehend.

**02.12.2026 – RC2:** Nutzer bestätigt abschließend „Alles in Ordnung“; separate VM-Hash-/OS-/Upgrade-Nachweise fehlen; siehe J-20261202-06, keine Schließung.

**02.12.2026 – lokale äußere SHA256-Referenzwerte** für Release-Setup und 7z erfasst (J-20261202-05); Abgleich der VM-Dateien und vollständige Abnahme noch offen.

**02.12.2026 – Clean-VM-Teilnachweis (Nutzerbericht):** 6/7 Prüfpunkte PASS, Unicode-/Langpfadoperationen nicht bestätigt; Artefakthashes und formale vollständige Abnahme fehlen. Siehe J-20261202-04; keine Schließung.

**02.12.2026 – Setup GREEN auf `e93553b7`:** 33 SPLs/40 Sidecars je Variante, Release 279 Payload-Hashes und vier Pakete PASS. Keine pauschale Schließung. Siehe J-20261202-03; vollständige Abnahmebedingungen bleiben bestehen.

**25.11.2026 – Paket-Teilnachweis GREEN:** `manage.cmd --setup` auf `1b803c7d87f1d786ee210f93213ecf41df62a02a` erfolgreich; siehe PKG-02 und Journal J-20261125-34. Keine Schließung dieser ID; verbleibende Abnahmebedingungen unverändert.

Neue DLL-Paketierung und Erststartkorrektur siehe PKG-02. Clean-VM-Test mit korrigiertem Paket, RAR-Funktions- und Upgrade-/Rollback-Abnahme offen.

**25.11.2026:** Portable Paket erzeugt und Archivintegrität auf `1d278190` PASS; neue Positivliste implementiert (siehe PKG-02), Clean-VM-Prüfung bleibt offen.

**25.11.2026, `ca11354`:** Build/Test/Setup GREEN; 24 Win32-SFX-Builds, elf Pakete je Modus, 33 SPLs und 39 Sidecars je Modus, exakte SFX-Allowlist und SHA-256, vier Distributionsartefakte PASS. Funktions-/VM-Abnahme und kompletter Win32-Solution-Build offen; siehe J-20261125-10. Keine pauschale Schließung.

**25.11.2026, `5fb5196`, Build/Test/Setup PASS:** Aktuelles Release-Archiv mit 281 Dateien inkl. Manifest erzeugt und Integrität PASS; saubere VM und ZIP-SFX-Laufzeitvollständigkeit weiterhin offen. Siehe J-20261125-07. Keine pauschale Schließung.

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Lokales Release-7z erzeugt und Integrität PASS; noch nicht auf sauberer VM gestartet. Exakte Hashes und PortableManifest-Prüfung vor VM-Smoke erforderlich.
- **Fälle:** Frischer Snapshot ohne VS, Windows SDK oder separat
  installiertes VC++-Redist; heruntergeladenes finales 7z prüfen,
  entpacken/starten, F1-Hilfe, Plugins, F3 für BMP/PNG/JPEG/TIFF,
  Unicode/Langpfade, normal schließen, Event Viewer/DLL-Fehler prüfen.
- **Abnahme:** Vollständiger protokollierter PASS auf **exakten finalen
  Artefakthashes**. Eine CI-Runner-VM mit Entwicklerwerkzeugen zählt nicht.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste PKG-03](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L271-L294). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [17 historische Fundstelle(n), Originalzeilen 273–289](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L273-L289).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/PKG.md?plain=1#L293; kanonische ID-Anker im Gruppenindex. -->
