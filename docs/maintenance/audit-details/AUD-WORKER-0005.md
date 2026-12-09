# Auditdetail – AUD-WORKER-0005

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0005); [Gruppenindex](WORKER.md#aud-worker-0005); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L383-L427), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/WORKER.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-worker-0005"></a>

## AUD-WORKER-0005 – Unicode-F6-Worker schützt belegte Ziele erst vollständig nach der ersten Zielöffnung

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 65f222a0 x86/x64 Worker-I/O mit Hardlink-/Zielidentitätsschutz GREEN; 600f71a1 unveränderter DACL-Test GREEN, f833e1d3 kleine GUI-Security/Kollisionen GREEN; 6/18 Release-Filter belegt. [Maßgeblicher Beleg](../Entwicklungsjournal.md#nachweis-2026-12-09-a12-directory-streams).
- **Offen / nächster fachlicher Schritt:** Zielidentitäts-/SelfCopy-/Late-Collision-Fälle der zwölf verbleibenden Release-Tests, F6-GUI auf echten Volumes und Metadaten-/ACL-/Owner-Recovery-Grenzen prüfen; ausschließlich WRITE_DAC gewährende ACLs gesondert. [Abnahmevertrag UP-04](../abnahme-details/UP-04.md#up-04).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0005); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> 09.12.2026: DirectoryStreams Release isoliert GREEN, 6/18 Filterfälle belegt; Status/Abnahmekriterien unverändert. [Journalnachweis](../Entwicklungsjournal.md#nachweis-2026-12-09-directory-streams-green).

> Vollständige ursprüngliche Karte: [Zeilen 1590–1610](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1590-L1610). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**09.12.2026 – CopyAttributes/CopySecurity GUI GREEN:** 4/4 auf `f833e1d3` (Produktstand `600f71a1`), Debug/Release x64, kleine Einzel-/Mehrfachdateikopien, ACL- und Kollisionsschutz bestätigt. Weitere Worker-/Filter-/Clipboard- und vollständige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Delta-Build GREEN:** Debug/Release x64 auf `ecf8be78`, Produktstand `600f71a1`, Standardregression zuvor 99/99. Reale Host-/Worker-GUI und übrige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Worker-I/O-DACL GREEN:** Standardregression 99/99 auf `600f71a1`, Fall 095 mit unveränderten Assertions bestanden. Delta-Build, Host-/Worker-GUI und übrige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Worker-I/O-DACL RED:** Standardtest Fall 095 auf `4d9bc3d8`, Exit 3. Produktkandidat ergänzt READ_CONTROL für DACL-Operationen am geprüften Handle, Tests und Identitätsschutz unverändert. Isolierter Windows-Gegenlauf ausstehend; siehe Dokumentkopf. OPEN.

**08.12.2026 – `65f222a0`.** Der registrierte Worker-I/O-Gegenlauf bestand auf x86 und x64 erneut, einschließlich Hardlink-Schutz, Zielidentität und Ablehnung von Metadaten-/ADS-Mutationen an einem ersetzten Ziel. Die aktive F6-GUI und Zweivolumen-Abnahme wurden in diesem Gegenlauf nicht ausgeführt.

**P0 · CONFIRMED_RUNTIME · IMPLEMENTED_UNVERIFIED · STANDARD · A0/A1/A2/A8/A10 · UP-04, QA-01.**

> Historischer identischer Nachweis: [Originaljournal, Zeile 2254](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2254).

- **Befund.** Geprüfter Quellstand 58a96ad6. Der erste schreibende Open verwendet bei nachzuverfolgender Zielidentität CREATE_NEW. Die gemeinsame Vorprüfung für Attribute, Sicherheitsoperationen und Löschung verweigerte eine solche Mutation vor Erfassung der Zielidentität bisher nur bei rekursiven Verschiebungen. Der Einzeldateiworker verwendet dieselben Vorprüfungen in seinen Kollisions- und Fehlerpfaden.
- **Verifikation.** Die bisher geschützte Schreiböffnung wies die belegte Fixture ab. Im nativen RED ließ der Metadatenpfad trotzdem die Änderung am bereits vorhandenen Testziel zu. Der Gegenlauf prüft zusätzlich die verweigerte Löschung, den erhaltenen Inhalt und unveränderte Attribute. Debug und Release x64 des Hauptprogramms bauten erfolgreich. Der Test ist im bestehenden Nativtreiber registriert. Die GUI-Prüfung mit einem während der Operation hinzugekommenen Ziel bleibt offen.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L406; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-WORKER-0005](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L408-L427). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [17 historische Fundstelle(n), Originalzeilen 410–426](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L410-L426).
