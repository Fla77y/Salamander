# Long path and Unicode filename migration (Windows)

> Historischer Quell-/Entwicklungsstand, nicht als heutiger Produktstatus verwenden. [Byteidentisches Original](maintenance/archiv/2026-12-09-18435806/docs/long-path-migration.md) · [fester Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md). Die Originalabschnitte einschließlich fachlicher Verträge, vollständiger Belege und früherer Testbefehle bleiben als Quellen erhalten. Vor heutiger Umsetzung die betroffenen aktuellen Karten und HEAD prüfen.

Aktuell: [Übergabe](maintenance/Arbeitsstand-und-Uebergabe.md), [Abnahmeplan](maintenance/Testluecken-und-Abnahmeplan-5.2.md), [Auditindex](maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md).

Dauerhafte Leitlinien: exakte UTF-16-Identität, fail-closed bei nicht unterstützten Pfaden, Original-UI/ABI erhalten. Vollständige Migrations- und Abnahmeverträge in den verlinkten Abschnitten sowie UP-01…07, FIND und QA; keine pauschale Unicode-/Plugin-Freigabe.

## Current status (16 November 2026)

[Originalabschnitt, Zeilen 3–33](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L3-L33).

## Test-first Unicode migration foundations (13 November 2026)

[Originalabschnitt, Zeilen 34–64](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L34-L64).

### Regression and acceptance gates

[Originalabschnitt, Zeilen 65–85](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L65-L85).

### Next production migration

[Originalabschnitt, Zeilen 86–96](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L86-L96).

## Read-only Unicode disk-panel GUI slice (13 November 2026)

[Originalabschnitt, Zeilen 97–134](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L97-L134).

## Fail-closed legacy disk action gate (13 November 2026)

[Originalabschnitt, Zeilen 135–171](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L135-L171).

## Exact round-trip disk identity gate (13 November 2026)

[Originalabschnitt, Zeilen 172–220](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L172-L220).

## Interactive GUI foreground reliability (13 November 2026)

[Originalabschnitt, Zeilen 221–249](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L221-L249).

## Genuine Unicode F2 rename — first writable GUI slice

[Originalabschnitt, Zeilen 250–306](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L250-L306).

## Unicode F5/F6 disk transfer — constrained second writable slice

[Originalabschnitt, Zeilen 307–340](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L307-L340).

## UTF-16 single-file F8 — Windows Shell Recycle Bin integration

[Originalabschnitt, Zeilen 341–381](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L341-L381).

## Primary W enumeration and per-row identity (14 November 2026)

[Originalabschnitt, Zeilen 382–415](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L382-L415).

## Bounded Unicode multi-file copy/move and directory F2

[Originalabschnitt, Zeilen 416–451](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L416-L451).

## Phase 1: Baseline and bounded operations

[Originalabschnitt, Zeilen 452–462](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L452-L462).

## Phase 1b: Explicit Unicode Win32 I/O foundation

[Originalabschnitt, Zeilen 463–487](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L463-L487).

## Phase 2: Owned Unicode and long-path representation

[Originalabschnitt, Zeilen 488–511](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L488-L511).

## Phase 3: Incremental core operation migration

[Originalabschnitt, Zeilen 512–523](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L512-L523).

## Phase 4: Shell and plug-in compatibility

[Originalabschnitt, Zeilen 524–566](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L524-L566).

## Phase 5: Opt-in and release acceptance

[Originalabschnitt, Zeilen 567–579](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L567-L579).

### Manual regression procedure

[Originalabschnitt, Zeilen 580–605](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L580-L605).

## Real GUI regression gate

[Originalabschnitt, Zeilen 606–636](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L606-L636).

## Confirmed local GUI regression (13 November 2026)

[Originalabschnitt, Zeilen 637–687](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L637-L687).

## 16 November 2026: search and plug-in safety follow-up

[Originalabschnitt, Zeilen 688–736](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L688-L736).

## F2: native UTF-16 Find mode for physical disk panels (16 November 2026)

[Originalabschnitt, Zeilen 737–784](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L737-L784).

## Automated desktop GUI regression for native Unicode Find (16 November 2026)

[Originalabschnitt, Zeilen 785–823](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L785-L823).

## Follow-up GUI safety integration gates (16 November 2026)

[Originalabschnitt, Zeilen 824–877](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/long-path-migration.md?plain=1#L824-L877).
