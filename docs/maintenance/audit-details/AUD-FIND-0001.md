# Auditdetail – AUD-FIND-0001

> A12/3: 2 historische Verweiszeilen und 0 wortgleiche Mehrfachnachweise zusammengefasst. Vollständige ursprüngliche Reihenfolge und Linkziele: [Originalkarte](../archiv/2026-12-09-18435806/audit-details/AUD-FIND-0001.md) · [fester Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/audit-details/AUD-FIND-0001.md). Aktuelle Verträge, Restrisiken und eigenständige Nachweise bleiben verbindlich; Archiv gezielt bei Bezug lesen. Keine Statusänderung.

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0001); [Gruppenindex](FIND.md#aud-find-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L7-L47), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-find-0001"></a>

## AUD-FIND-0001 · Explizite Suchwurzel verliert ein abschließendes Leerzeichen

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 325d1692: explizite Langpfadwurzel wortgetreu zum Validator; native RED→GREEN x86/x64, vier Hostbuilds und Originaldialog Debug/Release je Exit 0 einschließlich null Nachbartreffern, gültiger zweiter Wurzel und ExtendedLongRoot. Index VERIFIED; ältere READY-Tabelle beschreibt die frühere Diagnose. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1607).
- **Offen / nächster fachlicher Schritt:** Ursprüngliche RED/GREEN-Belege vor Änderung an Parser/Resolver lesen; exakte terminale Leerzeichen, explizite Langpfade und übrige Legacy-Verträge erhalten. Keine Neuimplementierung allein wegen historischer Befundbeschreibung. [Abnahmevertrag FIND-04](../abnahme-details/FIND-04.md#find-04).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 448–474](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L448-L474). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

| Merkmal | Wert |
|---|---|
| Vertrag | Suchwurzel, A0/A1/A2/A6, FIND-04 |
| Einordnung | P1, falsche Verzeichnisauswahl, `CONFIRMED_RUNTIME` auf Parser-/Resolver-Ebene, `READY` |
| Umsetzung | `STANDARD`, geschätzt 0,5–1 Entwicklungstag, etwa 4 Dateien als Kontext, keine Abhängigkeit |

**Befund und Ursache.** Der Dialog maskiert Semikolons im ursprünglichen Pfad über `EscapeLegacyFindRoot`. Sowohl die Validierung als auch `BuildSerchForData` verwenden `ParseLegacyFindRoots`. Darin entfernt `appendRoot` am Ende jedes Tokens alle Zeichen bis einschließlich U+0020, auch bei einer expliziten Windows-Langpfadschreibweise. Der anschließende Resolver soll solche Pfade wortgetreu auswerten. Der Komponentenvalidator würde ein terminales Leerzeichen zurückweisen. Nach dem Abschneiden akzeptiert er die kürzere Identität. Suchergebnisse können daher aus einem anderen Verzeichnis stammen. Eine tatsächlich ausgeführte Dateiaktion auf diesen Ergebnissen wurde nicht beobachtet. [Parser und Resolver](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/common/legacy_find_query.h#L18) · [Dialog und Auftragserstellung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/finddlg1.cpp#L1903) · [Komponentenvertrag](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/common/utf16_disk_path.h#L78)

**Realer Nachweis.** Auf `20aeee71d2f2ecec4d7b427532d6f9ff7c93ccd6` hat ein eigenständiges temporäres x64-Testprogramm mit dem Produktheader dieselbe explizite Wurzel einmal direkt und einmal nach `EscapeLegacyFindRoot` → `ParseLegacyFindRoots` an `TryResolveLegacyFindDirectory` übergeben. Länge und Zeichenfolge waren im zweiten Fall verändert. Direkt ergab sich `FALSE / ERROR_INVALID_NAME (123)`, über den Parser `TRUE / ERROR_SUCCESS (0)`. Exitcode des Gegenversuchs 1 (RED). Beide Ergebnisse lassen sich rein im Speicher ermitteln. Die bestehende `tools/tests/legacy_find_utf16_identity.cpp` wurde separat mit VS 2026, x86 und x64, jeweils mit `/std:c++17 /EHsc /utf-8 /W4 /WX` und aktiven Assertions kompiliert und ausgeführt. Beide Läufe lieferten Exitcode 0. Am 25.11. wurde dieselbe bestehende Testquelle auf `8c136b618abe727e92243bd215941afb40bbdbb2` in getrennten temporären Arbeitsverzeichnissen erneut für x64 und x86 mit denselben Optionen gebaut und ausgeführt. Beide Exits waren 0. Der zusätzliche RED-Gegenversuch zum terminalen Leerzeichen gehört zum älteren Lauf. Die reguläre Regression enthält ihn noch nicht.

**Änderung und Test in dieser Reihenfolge.**

1. In `tools/tests/legacy_find_utf16_identity.cpp` einen permanenten Test `ParseRoots_WhenExplicitRootEndsInSpace_PreservesForValidation` ergänzen (neues Symbol). Als Eingabe eine explizite DOS-Wurzel mit einer abschließenden Leerstelle bilden, maskieren, parsen. Genau ein Token mit identischen UTF-16-Einheiten erwarten. Der nachgeschaltete Resolver muss leeren Output und Fehler 123 liefern. Dasselbe mit explizitem UNC, einem zweiten Token und einem verdoppelten Semikolon prüfen. Den bestehenden positiven Test zur Trimmung gewöhnlicher DOS-Suchfelder beibehalten. Ergänzend Kontrollzeichen am Ende expliziter Tokens prüfen.
2. In `src/common/legacy_find_query.h:22–39` den expliziten Präfix am tatsächlichen Tokenanfang nach dem historischen führenden Eingabeabstand erkennen. Bei expliziter Schreibweise terminale Leer-/Steuerzeichen als Teil des Tokens bewahren. Für diese Schreibweise keine syntaktisch mehrdeutigen Eingaben auf eine andere Identität verkürzen. Das Verhalten für normale Wurzellisten und die Verarbeitung von Semikolons unverändert testen.
3. Den bestehenden Validator `TryResolveLegacyFindDirectory` als letzte Instanz verwenden. Der Fehlerpfad von `SearchDirectory` (1744–1747) muss vor Enumeration greifen. Keine Ausweitung unterstützter Win32-Komponentennamen in der gemeinsamen `Utf16DiskPath`-Klasse. Im isolierten GUI-Test als Nachbarverzeichnis ausschließlich einen gewöhnlichen Ordner mit einer eindeutigen Markierungsdatei anlegen. Suche mit expliziter abweichender Wurzel darf diese Datei nicht liefern und muss den Wurzelfehler protokollieren.
4. Für die native Gegenprobe im jeweiligen VS-Developer-Prompt in eigenem temporärem Arbeitsverzeichnis `cl /nologo /std:c++17 /W4 /WX /EHsc /utf-8 <Repo>\tools\tests\legacy_find_utf16_identity.cpp`, danach `legacy_find_utf16_identity.exe` ausführen. Vom Repository aus folgen `.\manage.cmd --test`, `.\manage.cmd --test-gui-legacy-find --debug`, entsprechend `--release`. Der native Test ist bereits registriert, die beiden GUI-Varianten gehören zum vollständigen Lauf. Neue GUI-Szenarien im bestehenden Dispatcher und in dessen Szenarioliste nachweisen.

**Abnahme und Grenze.** Eindeutiges RED/GREEN für den Parser, normale Wurzel-, UNC- und Separatorfälle grün, im GUI-Fehlerfall null Nachbartreffer. Dialoglayout, Shell-Aktionen und Plugin-ABI bleiben außerhalb dieses Patches. Bei einer Regression nur den zugehörigen Parserpatch revidieren und den RED-Fall erhalten.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L34; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-FIND-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L36-L47). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [5 historische Fundstelle(n), Originalzeilen 38–42](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L38-L42).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L46; kanonische ID-Anker im Gruppenindex. -->
