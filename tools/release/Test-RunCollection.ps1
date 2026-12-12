#requires -Version 7.4
# Collect independent test failures without changing fail-fast behavior of --test.
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'Gui-WaitTiming.ps1')
. (Join-Path $PSScriptRoot 'Gui-FocusDiagnostics.ps1')

function Initialize-TestRun {
    param([switch]$CollectFailures, [string]$GuiTimingRoot, [switch]$ObserveGuiFocus)
    $script:ObserveGuiFocus = [bool]$ObserveGuiFocus
    $script:GuiTimingRoot = $GuiTimingRoot
    $script:CollectTestFailures = [bool]$CollectFailures
    $script:TestOutcomes = [System.Collections.Generic.List[object]]::new()
    $script:TestScopeEntries = [System.Collections.Generic.List[object]]::new()
    $script:GuiTestsBlocked = $false
    $script:CurrentTestSkipReason = $null
    $script:TestPlan = [System.Collections.Generic.List[string]]::new()
    $script:PlanningTestRun = $false
    $script:TestPlanActive = $false
    $script:TestCaseIndex = 0
}

# The manager traverses the same dispatcher twice. The first pass records
# ordered case identities only, never executing a test or waiting for the GUI.
function Start-TestPlanning {
    $script:TestPlan.Clear()
    $script:PlanningTestRun = $true
    $script:TestPlanActive = $false
    $script:TestCaseIndex = 0
}

function Start-TestPlanExecution {
    param([AllowEmptyCollection()][string[]]$Names)
    # Nested runners may already have a fully enumerated scenario list.
    if ($PSBoundParameters.ContainsKey('Names')) {
        $script:TestPlan.Clear()
        foreach ($caseName in $Names) { $script:TestPlan.Add($caseName) }
    }
    $script:PlanningTestRun = $false
    $script:TestPlanActive = $true
    $script:TestCaseIndex = 0
    Write-Host "=== TESTPLAN: $($script:TestPlan.Count) geplante Testfälle ==="
}

function Enter-TestCase {
    param([Parameter(Mandatory)][string]$Name)
    if ($script:PlanningTestRun) {
        $script:TestPlan.Add($Name)
        return $false
    }
    if ($script:TestPlanActive) {
        $total = $script:TestPlan.Count
        if ($script:TestCaseIndex -ge $total -or
            $script:TestPlan[$script:TestCaseIndex] -cne $Name) {
            throw "Testplan und Ausführung weichen ab: '$Name' an Position $($script:TestCaseIndex + 1)."
        }
        $script:TestCaseIndex++
        Write-Host ('=== TEST {0:000} von {1:000} ({2:0.0} %) – {3} ===' -f
            $script:TestCaseIndex, $total, (100.0 * $script:TestCaseIndex / $total), $Name)
    }
    return $true
}

function Assert-TestPlanCompleted {
    if ($script:TestPlanActive -and $script:TestCaseIndex -ne $script:TestPlan.Count) {
        throw "Testplan nicht vollständig abgearbeitet: $($script:TestCaseIndex) von $($script:TestPlan.Count)."
    }
}

function Add-TestOutcome {
    param(
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][ValidateSet('PASS', 'FAIL', 'SKIP')][string]$Status,
        [string]$Detail = '',
        [long]$DurationMs = 0,
        [switch]$Planned
    )
    [void]$script:TestOutcomes.Add([pscustomobject]@{
        Name = $Name
        Status = $Status
        Detail = $Detail
        DurationMs = $DurationMs
        PlannedExclusion = [bool]$Planned
    })
}

function Skip-TestCase {
    param([Parameter(Mandatory)][string]$Name,
          [Parameter(Mandatory)][string]$Reason,
          [switch]$Planned,
          [switch]$WithoutProgress)
    # A test already announced by Invoke-TestCase, or a runtime-discovered
    # native subcase, must not consume another position in the fixed plan.
    if (-not $WithoutProgress -and -not (Enter-TestCase -Name $Name)) { return }
    if (-not $script:CollectTestFailures) {
        throw "Test '$Name' cannot run: $Reason"
    }
    Add-TestOutcome -Name $Name -Status SKIP -Detail $Reason -Planned:$Planned
    Write-Warning "SKIP: $Name – $Reason"
}

# Separate acceptance gates and grouped CLI aliases are not test cases.
function Add-TestScopeEntry {
    param([Parameter(Mandatory)][string]$Name,
          [Parameter(Mandatory)][string]$Reason,
          [Parameter(Mandatory)][ValidateSet('Gate','Alias')][string]$Kind)
    [void]$script:TestScopeEntries.Add([pscustomobject]@{
        Name = $Name
        Kind = $Kind
        Detail = $Reason
    })
}

function Invoke-TestCase {
    param(
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][scriptblock]$Action,
        [scriptblock]$Prerequisite,
        [switch]$BlocksGui,
        [switch]$RequiresGuiSafety
    )
    if (-not (Enter-TestCase -Name $Name)) { return }
    # GUI tests can perform file operations. Do not continue them if their
    # isolation/driver contracts fail, even when other tests keep running.
    if ($script:CollectTestFailures -and $RequiresGuiSafety -and $script:GuiTestsBlocked) {
        Skip-TestCase -Name $Name -Reason 'GUI safety prerequisites failed' -WithoutProgress
        return
    }

    if ($script:ObserveGuiFocus) {
        Write-GuiFocusDiagnostic -Runner manager -Case $Name -Phase before
    }
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $timingPassed = $false
    $script:CurrentTestSkipReason = $null
    try {
        # Evaluate prerequisite probes only during execution. Missing required
        # fixtures are SKIPs, never PASS, and never start the child.
        if ($Prerequisite) {
            $script:CurrentTestSkipReason = & $Prerequisite
        }
        if ($script:CurrentTestSkipReason) {
            if (-not $script:CollectTestFailures) {
                throw "Test '$Name' cannot run: $script:CurrentTestSkipReason"
            }
        }
        else { & $Action }
        $timingPassed = -not $script:CurrentTestSkipReason
        if ($script:CollectTestFailures) {
            if ($script:CurrentTestSkipReason) {
                Skip-TestCase -Name $Name -Reason $script:CurrentTestSkipReason -WithoutProgress
            }
            else {
                Add-TestOutcome -Name $Name -Status PASS -DurationMs $watch.ElapsedMilliseconds
            }
        }
    }
    catch {
        # Ctrl+C and explicit cancellation are not ordinary test failures.
        # Never continue potentially destructive GUI tests after cancellation.
        if ($_.Exception -is [System.Management.Automation.PipelineStoppedException] -or
            $_.Exception -is [OperationCanceledException]) { throw }
        if (-not $script:CollectTestFailures) { throw }
        $detail = $_.Exception.Message
        Add-TestOutcome -Name $Name -Status FAIL -Detail $detail -DurationMs $watch.ElapsedMilliseconds
        if ($BlocksGui) { $script:GuiTestsBlocked = $true }
        Write-Host "FAIL: $Name – $detail" -ForegroundColor Red
    }
    finally {
        $watch.Stop()
        if ($script:ObserveGuiFocus) {
            Write-GuiFocusDiagnostic -Runner manager -Case $Name -Phase after
        }
        if ($RequiresGuiSafety -and $script:GuiTimingRoot) {
            try {
                $dir = Get-GuiTimingDirectory -Root $script:GuiTimingRoot -Identity ('manager-v1|' + $Name)
                $null = Write-GuiTimingRecord -Directory $dir -Record @{
                    SchemaVersion=1; Scenario=$Name; Passed=[bool]$timingPassed
                    DurationMs=$watch.ElapsedMilliseconds
                }
                $max = Get-GuiTimingMaximumMs -Directory $dir -Metric DurationMs
                Write-Host "GUI case timing: $Name; $($watch.ElapsedMilliseconds) ms; longest successful total plus 100%=$([Math]::Ceiling($max / 500.0)) s"
            }
            catch { Write-Warning "GUI case timing unavailable: $($_.Exception.Message)" }
        }
        $script:CurrentTestSkipReason = $null
    }
}

function Complete-TestRun {
    param([Parameter(Mandatory)][string]$LogPath, [object]$SourceCheckout)
    if (-not $script:CollectTestFailures) { return }

    $results = @($script:TestOutcomes.ToArray())
    $passed = @($results | Where-Object Status -eq PASS).Count
    $failed = @($results | Where-Object Status -eq FAIL).Count
    $skipped = @($results | Where-Object Status -eq SKIP).Count
    $planned = @($results | Where-Object { $_.Status -eq 'SKIP' -and $_.PlannedExclusion }).Count
    $requiredSkipped = $skipped - $planned
    $scopeEntries = @($script:TestScopeEntries.ToArray())
    $gateCount = @($scopeEntries | Where-Object Kind -eq Gate).Count
    $aliasCount = @($scopeEntries | Where-Object Kind -eq Alias).Count
    $summaryPath = [IO.Path]::ChangeExtension($LogPath, '.results.json')
    $summary = [pscustomobject]@{
        LogPath = $LogPath
        SourceCheckout = $SourceCheckout
        Passed = $passed
        Failed = $failed
        Skipped = $skipped
        PlannedExclusions = $planned
        RequiredSkipped = $requiredSkipped
        SeparateGates = $gateCount
        Aliases = $aliasCount
        ScopeEntries = $scopeEntries
        Results = $results
    }
    $summary | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $summaryPath -Encoding utf8

    Write-Host '=== TEST-ALL ERGEBNISSE ==='
    foreach ($result in $results) {
        Write-Host ("{0,-4} {1} ({2} ms)" -f $result.Status, $result.Name, $result.DurationMs)
        if ($result.Status -ne 'PASS') {
            Write-Host "     $($result.Detail)"
        }
    }
    Write-Host "PASS: $passed | FAIL: $failed | SKIP: $skipped"
    if ($scopeEntries.Count -gt 0) {
        Write-Host "Separate Abnahme-Gates: $gateCount | Aufrufaliase (keine Tests): $aliasCount"
        foreach ($entry in $scopeEntries) {
            Write-Host ("{0}: {1} – {2}" -f $entry.Kind, $entry.Name, $entry.Detail)
        }
    }
    Write-Host "Maschinenlesbarer Bericht: $summaryPath"

    if ($gateCount -gt 0) {
        Write-Warning "$gateCount separate Abnahme-Gates; keine vollständige Release-Abnahme."
    }
    if ($planned -gt 0) {
        Write-Warning "$planned geplante Scope-Ausschlüsse; keine vollständige Release-Abnahme."
    }
    if ($failed -gt 0 -or $requiredSkipped -gt 0) {
        throw "Testabnahme fehlgeschlagen: $failed Fehler, $requiredSkipped übersprungen. Siehe $summaryPath"
    }
}
