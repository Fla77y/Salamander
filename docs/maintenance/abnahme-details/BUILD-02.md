# Abnahmedetail – BUILD-02

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 0 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/BUILD-02.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/BUILD-02.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#build-02); [Gruppenindex](BUILD.md#build-02); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L75-L121), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/BUILD.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="build-02"></a>

### [ ] BUILD-02 – CI-Gates und reproduzierbare Artefakte (**P1**, OFFEN)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **13.12.** Delta ea75b869 einschließlich Win32-SFX GREEN, MSB4175 nicht reproduziert; erwartungsgemäß kein wiederverwendbarer Paket-Buildrecord. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green) Nächster realer Herkunfts-/Paketgegenlauf `manage.cmd --build --setup`.
- **Belegt / implementiert:** 08.12. Provenienz-/Hash-Fixtures auf 57924d7a PASS; reale Paketpipeline auf 91f2ca32 und erneute ZIP-SFX-Probe d5939526 wegen MSB4175 abgebrochen, kein Push-Workflow auf 735db920 dokumentiert. 09.12. Delta-Build x64 inklusive ZIP-SFX wieder GREEN, kein vollständiger Paketgegenlauf. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/BUILD-02.md?plain=1#L23).
- **Offen / nächster fachlicher Schritt:** Finale CI-Matrix und tatsächliche Paket-/Setup-Ausführung auf identischem SHA mit Herkunftsnachweis und Run-IDs; älteren Buildfehler nicht ohne erneute konkrete Reproduktion als aktuellen Defekt behandeln. [Ergänzende Fachquelle](../audit-details/AUD-PKG-0002.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#build-02); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

**13.12.2026 – Full-Rebuild/Setup `218bec2ec`:** Realer Full-Buildrecord, SkipBuild mit 242 Hashes, vier Artefakte und interne Provenienz GREEN; tatsächlicher JSON-/öffentlicher Hashabgleich und finale CI offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green). Keine pauschale Schließung.

**13.12.2026 – Release-Hash-/Provenienzgegenlauf `35aa99fb` (Artefakt-SHA `218bec2ec`):** Lokaler Release-Prüfsummenabgleich auf den realen Artefakten GREEN; vollständige Provenienz-JSON mit gleicher Build-/Packaging-SHA, 242 eindeutigen Payload- und vier Artefakthashes eingesehen. Öffentliche Attestierung, finale CI und spätere Veränderungsprüfung offen. [Nachweis](../Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green). Keine pauschale Schließung.

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Alle verpflichtenden PR-Workflows auf endgültigem Commit,
  native Tests x86/x64, Release-Paketerzeugung, Artefakt-Hashvergleich,
  Hilfedateien, Abhängigkeiten/CRT und fehlende Toolchain.
- **Abnahme:** Vollständige Actions-Run-IDs/Logs zum identischen SHA;
  kein grüner Check von älterem Commit als Release-Freigabe ausgeben.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2018–2040](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2018-L2040). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – ZIP-SFX Win32 auf `d5939526`.** Separater x64-MSBuild-Lauf mit einem Knoten und deaktivierter Parallelisierung scheitert erneut mit MSB4175 beim Laden der MASM-Task. Kein neuer Paketgegenlauf. GitHub lieferte für `735db920` keine Push-Workflow-Läufe.

**08.12.2026 – AUD-PKG-0002/0003 auf `57924d7a`.** Öffentliche Prüfsummen werden aus derselben Liste übernommen, die der Provenienzhelfer gegen die Paketbytes prüft. Synthetische RED/GREEN-Probe und produktive Manifestpublikation mit inerten Paketen in beiden Modi PASS auf dem Korrekturstand. Reale Artefakt-Herkunft und öffentlicher Quellnachweis ausstehend.

**08.12.2026 – AUD-PKG-0002/0003.** Drei synthetische Paket-Fixtures auf Teststand `49fcba1f` mit Herkunftsrecord, 242 Buildhashes, Negativfällen und vollständiger Bereinigung PASS. Reale Paketpipeline auf `91f2ca32` nach Debug-/Release-x64-Rebuild beim ZIP-SFX Win32 mit MSB4175 abgebrochen, auch mit 64-Bit-MSBuild. Reale Artefakt-Provenienz und öffentliche Herkunftsbindung ausstehend.

**08.12.2026 – Realer SkipBuild auf 6c296a74 mit 242 Hashes PASS. Interne Artefakt-Provenienzbindung ergänzt; Windows-Gegenlauf und öffentliche Bindung offen.**

**08.12.2026 – Synthetische SHA-/Hash-Wiederverwendung und realer Rebuild auf 6c296a74 PASS, Herkunftsrecord erstellt; tatsächliche Wiederverwendung und Artefakt-Provenienzbindung offen.**

**05.12.2026 – AUD-PKG-0002.** Quellabgleich auf `5cc9dadfa93d5ecd1f09941ec8f414c94cc48dee`: Der Verpackungs-HEAD kann bei `-SkipBuild` nicht als Herkunftsnachweis der verwendeten Binärdateien dienen. Nachweis durch einen ausdrücklich zugeordneten Buildstand offen.

**05.12.2026 – AUD-CI-0001.** Beide öffentlichen Testeinstiege sind ab `fe97e3d179375c7888c3c062dac7d2a290258081` in Push- und PR-Pfadfiltern erfasst, Registry- und Workflow-Verträge lokal GREEN. GitHub meldet keinen Push-Lauf für den Branch; BUILD-02 bleibt offen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1597](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1597).
- **Fälle:** Alle verpflichtenden PR-Workflows auf endgültigem Commit,
  native Tests x86/x64, Release-Paketerzeugung, Artefakt-Hashvergleich,
  Hilfedateien, Abhängigkeiten/CRT und fehlende Toolchain.
- **Abnahme:** Vollständige Actions-Run-IDs/Logs zum identischen SHA;
  kein grüner Check von älterem Commit als Release-Freigabe ausgeben.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste BUILD-02](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L100-L121). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [19 historische Fundstelle(n), Originalzeilen 102–120](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/BUILD.md?plain=1#L102-L120).
