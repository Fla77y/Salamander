# Auditdetail – AUD-PKG-0002

**13.12.2026 – Release-Hash-/Provenienzgegenlauf `35aa99fb` (Artefakt-SHA `218bec2ec`):** Vollständiger realer Provenienzrecord eingesehen: BuildVerified=True, Build-/Packaging-SHA identisch, 242 eindeutige Payload- und vier Artefakthashes; lokale Release-Manifestprüfung GREEN. Keine öffentliche Attestierung oder erneute direkte Prüfung aller Payload-/Debug-Dateien. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green). Keine pauschale Schließung.

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Realer Full-Buildrecord und SkipBuild mit 242 Hashes, vier Pakete und interne Artefaktprovenienz (`BuildVerified=True` laut Log) GREEN; JSON-/öffentliche Quellattestierung und finale CI offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-pkg-0002); [Gruppenindex](PKG.md#aud-pkg-0002); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L145-L187), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PKG.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-pkg-0002"></a>

## AUD-PKG-0002 – Wiederverwendete Buildoutputs sind keinem Quellstand zugeordnet

### Arbeitsstand und Restrisiko (09.12.2026)

- **13.12.** Delta-Gegenlauf ea75b869 einschließlich Win32-SFX GREEN, MSB4175 nicht reproduziert; kein Full-Buildrecord und keine reale Paketphase. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Reale Herkunfts-/Hashpublikation bleibt bis zum Rebuild/Setup-Gegenlauf offen.
- **Belegt / implementiert:** 6c296a74 realer Rebuild und SkipBuild-Paketgegenlauf (242 Hashes, beide Archive) PASS; 49fcba1f synthetische Herkunfts-/Artefaktbindung, 57924d7a gemeinsame Hashpublikation PASS. Reale Paketphase 91f2ca32/d5939526 wegen MSB4175 offen; 09.12. Delta x64 inklusive ZIP-SFX GREEN, kein Paketnachweis. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-PKG-0002.md?plain=1#L17).
- **Offen / nächster fachlicher Schritt:** Reale Herkunftsprüfung mit vollständigem aktuellem Paket, spätere Dateiveränderungen und öffentliche Quellattestierung; keine ältere Build-SHA als heutige Herkunft ausgeben. [Abnahmevertrag BUILD-02](../abnahme-details/BUILD-02.md#build-02).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-pkg-0002); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1649–1663](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1649-L1663). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – Paketblocker auf `d5939526` eingegrenzt.** Win32-Release-SFX scheitert mit x64-MSBuild auch seriell und ohne Signierung (MSB4175, Exit 1). Die reale Herkunftsprüfung bleibt damit lokal offen.

**08.12.2026 – `57924d7a`.** Das öffentliche Manifest übernimmt die Release-Zeilen aus dem für die interne Artefakt-Provenienz nachgeprüften Hashstand. Reale Artefakt-Provenienz, spätere Dateiveränderungen und öffentliche Quellattestierung bleiben gesondert offen.

**08.12.2026.** Synthetischer Windows-Gegenlauf der internen Artefaktbindung auf Teststand `49fcba1f` PASS, einschließlich Übereinstimmung der 242 Buildhashes, Ausschluss alter Setups, Abweisung geänderter Artefakte und Kennzeichnung unverifizierter Builds. Die Fachassertions liefen auf `91f2ca32` bereits durch, der Fixture-Cleanup scheiterte zweimal. Bereinigung korrigiert und mit den drei unveränderten Fixture-Blöcken verifiziert. Realer Gegenlauf auf `91f2ca32` bis einschließlich x64 Debug/Release, danach beim Win32-ZIP-SFX mit MSB4175 abgebrochen. Reale Artefaktbindung, öffentliches Pendant und Installer-/VM-Abnahme offen.

**P1 · CONFIRMED_STATIC · IMPLEMENTED_UNVERIFIED · ADVANCED · A3/A4/A5/A10 · BUILD-02, PKG-01.** Wiederverwendungsgate implementiert; synthetischer Gegenlauf und realer Rebuild mit Herkunftsrecord auf 6c296a74 PASS. Realer SkipBuild-Paketgegenlauf auf 6c296a74 PASS (242 Hashes, beide Archive). Interne Artefaktbindung ergänzt, Gegenlauf und öffentlicher Herkunftsnachweis offen. Historischer Quellstand `5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee`, konkretisiert die bereits bei AUD-PKG-0001 dokumentierte Nachweisgrenze.

- **Befund.** `-SkipBuild` protokolliert den Git-HEAD des Verpackungslaufs. Der Packager übernimmt vorhandene Debug-/Release-Ausgaben und erstellt daraus sowie aus aktuellen Quellressourcen das Paket. Die Herkunftsprüfung vergleicht Builddateien bytegenau mit den vorhandenen Binärdateien im Buildverzeichnis. Eine beim Build erfasste Quell-SHA wird beim Wiederverwenden nicht geprüft. `manage.cmd` setzt `-SkipBuild` bei Build und Setup im selben Aufruf. Der öffentliche CI-Workflow nutzt einen Rebuild in seinem eigenen temporären Buildroot. [Packager](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/tools/release/Update-Build-Test-Package.ps1#L109) · [Herkunftsabgleich](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/tools/release/Package-Helpers.ps1#L423) · [Manager](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/tools/Manage-Salamander.ps1#L709) · [CI-Rebuild](https://github.com/Fla77y/Salamander/blob/5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee/.github/workflows/pr-release-package.yml#L60)
- **Abnahme.** Einen wiederverwendeten Test-Buildroot mit deklarierter, abweichender Quell-SHA vor dem Paketieren erkennen. Ein vollständiger Build mit passender SHA muss als zulässige Wiederverwendung gelten. Binärstand und aktueller Verpackungsstand getrennt erfassen und den geprüften Herkunftsnachweis mit dem Artefakt verbinden. Der aktuelle Stage-/Manifestvertrag bleibt zusätzlich erforderlich.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L160; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PKG-0002](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L162-L187). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [19 historische Fundstelle(n), Originalzeilen 164–182](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L164-L182).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PKG.md?plain=1#L186; kanonische ID-Anker im Gruppenindex. -->
