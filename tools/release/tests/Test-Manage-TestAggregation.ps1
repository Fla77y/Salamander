#requires -Version 7.4
# Independent self-test for the --test-all collector. No build or GUI needed.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot '..\Test-RunCollection.ps1')
$temporary = Join-Path ([IO.Path]::GetTempPath()) (
    'OpenSal-TestRun-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $temporary -Force | Out-Null
try {
    Initialize-TestRun -CollectFailures
    $script:continued = $false
    Invoke-TestCase -Name 'synthetic fail' -Action { throw 'expected synthetic failure' } -BlocksGui 6>$null
    Invoke-TestCase -Name 'synthetic pass' -Action { $script:continued = $true }
    Invoke-TestCase -Name 'synthetic gated GUI' -Action {
        throw 'GUI action should never run'
    } -RequiresGuiSafety 3>$null 6>$null

    if (-not $script:continued -or $script:TestOutcomes.Count -ne 3 -or
        $script:TestOutcomes[0].Status -ne 'FAIL' -or
        $script:TestOutcomes[1].Status -ne 'PASS' -or
        $script:TestOutcomes[2].Status -ne 'SKIP') {
        throw 'Independent work did not continue or a blocked GUI action ran.'
    }

    $log = Join-Path $temporary 'aggregate.log'
    $caught = $false
    try { Complete-TestRun -LogPath $log 6>$null }
    catch {
        if ($_.Exception.Message -notmatch '1 Fehler, 1 übersprungen') { throw }
        $caught = $true
    }
    $reportPath = Join-Path $temporary 'aggregate.results.json'
    if (-not $caught -or -not (Test-Path -LiteralPath $reportPath)) {
        throw 'A failed aggregate run must keep a JSON report and fail the caller.'
    }
    $report = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    if ($report.Passed -ne 1 -or $report.Failed -ne 1 -or
        $report.Skipped -ne 1 -or $report.Results.Count -ne 3 -or
        $report.Results[0].Detail -notmatch 'expected synthetic failure') {
        throw 'Aggregated counts, identities or diagnostics are incorrect.'
    }

    Initialize-TestRun -CollectFailures
    $cancellationPropagated = $false
    try {
        Invoke-TestCase -Name 'cancellation' -Action {
            throw [OperationCanceledException]::new('intentional cancellation')
        }
    }
    catch [OperationCanceledException] { $cancellationPropagated = $true }
    if (-not $cancellationPropagated -or $script:TestOutcomes.Count -ne 0) {
        throw 'Cancellation must never be swallowed or counted as an ordinary test failure.'
    }

    Initialize-TestRun
    $caught = $false
    try { Invoke-TestCase -Name 'fail-fast' -Action { throw 'expected fail-fast' } }
    catch {
        if ($_.Exception.Message -ne 'expected fail-fast') { throw }
        $caught = $true
    }
    if (-not $caught -or $script:TestOutcomes.Count -ne 0) {
        throw 'Ordinary --test must keep its original fail-fast semantics.'
    }

    Initialize-TestRun -CollectFailures
    Invoke-TestCase -Name 'clean' -Action { }
    $startCheckout = [pscustomobject]@{ Revision = '0123456789abcdef0123456789abcdef01234567'; TrackedClean = $true }
    $endCheckout = [pscustomobject]@{ Revision = '1123456789abcdef0123456789abcdef01234567'; TrackedClean = $false }
    $checkout = [pscustomobject]@{ Before = $startCheckout; After = $endCheckout }
    Complete-TestRun -LogPath (Join-Path $temporary 'clean.log') -SourceCheckout $checkout 6>$null
    $cleanReport = Get-Content -LiteralPath (Join-Path $temporary 'clean.results.json') -Raw | ConvertFrom-Json
    if ($cleanReport.SourceCheckout.Before.Revision -cne $startCheckout.Revision -or
        $cleanReport.SourceCheckout.After.Revision -cne $endCheckout.Revision -or
        $cleanReport.SourceCheckout.Before.TrackedClean -ne $true -or
        $cleanReport.SourceCheckout.After.TrackedClean -ne $false) {
        throw 'Machine-readable reports must identify the checkout before and after the tests.'
    }
    $clean = Get-Content -LiteralPath (Join-Path $temporary 'clean.results.json') -Raw |
        ConvertFrom-Json
    if ($clean.Failed -ne 0 -or $clean.Skipped -ne 0 -or $clean.Passed -ne 1) {
        throw 'Successful aggregate run produced an incorrect report.'
    }
    Write-Host 'PASS: independent failures, GUI gating, JSON report and fail-fast compatibility.'

    # Additive regression for the progress contract. The original aggregation,
    # cancellation and fail-fast checks above remain unchanged.
    Initialize-TestRun -CollectFailures
    $script:progressActionRuns = 0
    $dispatch = {
        Invoke-TestCase -Name 'first' -Action {
            [void]($script:progressActionRuns++)
            Skip-TestCase -Name 'runtime subcase' -Reason 'discovered at runtime' -Planned -WithoutProgress
        }
        Invoke-TestCase -Name 'failure' -BlocksGui -Action { throw 'synthetic progress failure' }
        Invoke-TestCase -Name 'gated' -RequiresGuiSafety -Action { throw 'gated action ran' }
        Invoke-TestCase -Name 'runtime refusal' -Action { $script:CurrentTestSkipReason = 'synthetic refusal' }
        Skip-TestCase -Name 'scope exclusion' -Reason 'planned exclusion' -Planned
    }
    Start-TestPlanning
    . $dispatch
    if ($script:TestPlan.Count -ne 5 -or $script:TestOutcomes.Count -ne 0 -or
        $script:progressActionRuns -ne 0 -or $script:GuiTestsBlocked) {
        throw 'Planning executed test actions or changed outcomes.'
    }
    $progress = @(
        & {
            Start-TestPlanExecution
            . $dispatch
            Assert-TestPlanCompleted
        } 3>$null 6>&1 | ForEach-Object { [string]$_ }
    )
    $headers = @($progress | Where-Object { $_ -match '^=== TEST [0-9]+ von ' })
    $expectedNames = @('first', 'failure', 'gated', 'runtime refusal', 'scope exclusion')
    if ($headers.Count -ne $expectedNames.Count -or $script:progressActionRuns -ne 1 -or
        $script:TestOutcomes.Count -ne 6) {
        throw 'Progress count does not match the fixed plan or existing aggregation.'
    }
    for ($i = 0; $i -lt $expectedNames.Count; $i++) {
        $prefix = '=== TEST {0:000} von 005 ' -f ($i + 1)
        if (-not $headers[$i].StartsWith($prefix, [StringComparison]::Ordinal) -or
            -not $headers[$i].EndsWith((' – ' + $expectedNames[$i] + ' ==='), [StringComparison]::Ordinal)) {
            throw "Invalid progress header: $($headers[$i])"
        }
    }
    if (($script:TestOutcomes.Status -join ',') -cne 'SKIP,PASS,FAIL,SKIP,SKIP,SKIP') {
        throw 'Progress reporting changed the status of a runtime or planned exclusion.'
    }

    Initialize-TestRun
    Start-TestPlanExecution -Names @('expected') 6>$null
    $mismatch = $false
    try { Invoke-TestCase -Name 'unexpected' -Action { throw 'unexpected action ran' } }
    catch {
        if ($_.Exception.Message -notlike 'Testplan und Ausführung weichen ab:*') { throw }
        $mismatch = $true
    }
    if (-not $mismatch) { throw 'An unexpected case was not rejected before execution.' }
    $incomplete = $false
    try { Assert-TestPlanCompleted }
    catch {
        if ($_.Exception.Message -notlike 'Testplan nicht vollständig abgearbeitet:*') { throw }
        $incomplete = $true
    }
    if (-not $incomplete) { throw 'Incomplete plan was silently accepted.' }
    Write-Host 'PASS: fixed test plan, live case numbering, gated and planned SKIPs, runtime subcases and drift detection.'

    # Exercise the actual manager dispatcher in planning mode, not a second
    # hand-maintained test count. No child process, GUI wait or build is allowed.
    $repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
    $buildRoot = Join-Path $repository '.Build'
    $managerPath = Join-Path $repository 'tools\Manage-Salamander.ps1'
    $tokens = $null
    $parseErrors = $null
    $managerAst = [System.Management.Automation.Language.Parser]::ParseFile(
        $managerPath, [ref]$tokens, [ref]$parseErrors)
    if (@($parseErrors).Count -gt 0) { throw 'Manager contains parse errors.' }
    foreach ($functionName in @('Expand-AutomatedTestActions', 'Get-AutomatedGuiModes',
        'Get-VariantDirectory', 'Run-Tests', 'Invoke-ManagedTestCases')) {
        $definition = @($managerAst.FindAll({
            param($node)
            $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and
                $node.Name -ceq $functionName
        }, $true))
        if ($definition.Count -ne 1) { throw "Missing or duplicate manager function: $functionName" }
        . ([scriptblock]::Create($definition[0].Extent.Text))
    }
    . (Join-Path $PSScriptRoot '..\Wait-SalamanderGuiAvailability.ps1')
    function Invoke-Native { throw 'Planning must not start a child process.' }
    function Wait-ForSalamanderGuiAvailability { throw 'Planning must not wait for GUI availability.' }
    $sourceHelper = @($managerAst.FindAll({
        param($node)
        $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Get-SourceCheckout'
    }, $true))
    if ($sourceHelper.Count -ne 1) { throw 'Expected exactly one manager checkout metadata reader.' }
    . ([scriptblock]::Create($sourceHelper[0].Extent.Text))
    if (Get-Command git -CommandType Application -ErrorAction SilentlyContinue) {
        $checkoutRoot = [IO.Directory]::CreateDirectory((Join-Path $temporary 'source-checkout')).FullName
        & git -C $checkoutRoot init --quiet --template=
        if ($LASTEXITCODE) { throw 'Cannot initialize source metadata test checkout.' }
        $tracked = Join-Path $checkoutRoot 'tracked.txt'
        [IO.File]::WriteAllText($tracked, 'baseline')
        & git -C $checkoutRoot add -- tracked.txt
        if ($LASTEXITCODE) { throw 'Cannot stage source metadata fixture.' }
        & git -C $checkoutRoot -c user.name='Source Metadata Test' -c user.email='test@example.invalid' commit --quiet --no-gpg-sign -m fixture
        if ($LASTEXITCODE) { throw 'Cannot commit source metadata fixture.' }

        $expected = (& git -C $checkoutRoot rev-parse HEAD).Trim()
        $cleanCheckout = Get-SourceCheckout -Path $checkoutRoot
        [IO.File]::AppendAllText($tracked, 'dirty')
        $dirtyCheckout = Get-SourceCheckout -Path $checkoutRoot
        $unrelatedDirectory = [IO.Directory]::CreateDirectory((Join-Path $checkoutRoot 'exported-source')).FullName
        $unknownCheckout = Get-SourceCheckout -Path $unrelatedDirectory
        if ($cleanCheckout.Revision -cne $expected -or $dirtyCheckout.Revision -cne $expected -or
            $cleanCheckout.TrackedClean -ne $true -or $dirtyCheckout.TrackedClean -ne $false -or
            $null -ne $unknownCheckout.Revision -or $null -ne $unknownCheckout.TrackedClean) {
            throw 'The manager must distinguish a clean, modified, and unavailable source checkout.'
        }
    }
    $managerSource = [IO.File]::ReadAllText($managerPath)
    $availableOptions = @([regex]::Matches(
        [regex]::Match($managerSource, '(?s)\$validOptions\s*=\s*@\((.*?)\)').Groups[1].Value,
        "'([^']+)'") | ForEach-Object { $_.Groups[1].Value })

    function Get-ManagerPlanForTest {
        param([string[]]$Options)
        $requestedSet = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        foreach ($option in $Options) { [void]$requestedSet.Add($option) }
        Expand-AutomatedTestActions -RequestedSet $requestedSet -AvailableOptions $availableOptions
        Initialize-TestRun -CollectFailures
        Start-TestPlanning
        Invoke-ManagedTestCases
        if ($script:TestOutcomes.Count -ne 0 -or $script:GuiTestsBlocked) {
            throw 'Manager planning must not execute any test or set GUI safety state.'
        }
        $plan = $script:TestPlan.ToArray()
        if ($plan.Count -eq 0 -or @($plan | Sort-Object -Unique).Count -ne $plan.Count) {
            throw 'Manager returned an empty or duplicate test plan.'
        }
        return $plan
    }

    $releasePlan = @(Get-ManagerPlanForTest -Options @('--test-all', '--release'))
    $debugPlan = @(Get-ManagerPlanForTest -Options @('--test-all', '--debug'))
    $fullPlan = @(Get-ManagerPlanForTest -Options @('--test-all'))
    $union = @($releasePlan + $debugPlan | Sort-Object -Unique)
    if ($fullPlan.Count -ne $union.Count -or
        @(Compare-Object -ReferenceObject $union -DifferenceObject $fullPlan).Count -ne 0 -or
        $releasePlan -cnotcontains 'Renamer plugin host Release TreeAds' -or
        $releasePlan -ccontains 'Renamer plugin host Debug TreeAds' -or
        $debugPlan -cnotcontains 'Renamer plugin host Debug TreeAds' -or
        $debugPlan -ccontains 'Renamer plugin host Release TreeAds' -or
        $fullPlan -ccontains 'Manual GUI acceptance' -or
        @($fullPlan | Where-Object { $_ -like '*(alias)' }).Count -ne 0) {
        throw 'Full manager plan must match both variant plans without non-test scope entries.'
    }
    # All previously excluded 38 independent GUI cases must be in the actual plan.
    $specialCases = @(
        'Cross-volume recursive F6 refusal {0} x64',
        'Cross-volume recursive F6 move {0} x64',
        'Cross-volume ADS {0} x64 EmptyStream',
        'Cross-volume ADS {0} x64 DataStream',
        'Cross-volume ADS {0} x64 NoStream',
        'Recycle restore {0} short file',
        'Recycle restore {0} RecycleFile',
        'Recycle restore {0} RecycleDirectory',
        'Legacy Find {0} RecycleRestore',
        'Plugin initialization {0}',
        'PictView F3 {0} Bmp',
        'PictView F3 {0} Png',
        'PictView F3 {0} Jpeg',
        'PictView F3 {0} Gif',
        'PictView F3 {0} Tiff',
        'PictView F3 {0} Ico',
        'PictView F3 {0} UnicodeLongPath',
        'Legacy Find {0} EncryptedFixture',
        'Legacy Find {0} NearLimit'
    )
    foreach ($case in $specialCases) {
        if ($releasePlan -cnotcontains ($case -f 'Release') -or
            $releasePlan -ccontains ($case -f 'Debug') -or
            $debugPlan -cnotcontains ($case -f 'Debug') -or
            $debugPlan -ccontains ($case -f 'Release')) {
            throw "Full suite is missing a previously verified special case: $case"
        }
    }
    $renamerPlan = @(Get-ManagerPlanForTest -Options @('--test-gui-renamer', '--debug', '--release'))
    $fullRenamer = @($fullPlan | Where-Object { $_ -like 'Renamer plugin host *' })
    if (($renamerPlan -join '|') -cne ($fullRenamer -join '|')) {
        throw 'Targeted Renamer plan must match the order and scope of its full-suite cases.'
    }
    $sevenZipPlan = @(Get-ManagerPlanForTest -Options @('--test-gui-7zip-host', '--debug', '--release'))
    $fullSevenZip = @($fullPlan | Where-Object { $_ -like '7-Zip plugin host *' })
    if (($sevenZipPlan -join '|') -cne ($fullSevenZip -join '|') -or
        $releasePlan -cnotcontains '7-Zip plugin host Release UnicodeDirectoryMerge' -or
        $debugPlan -cnotcontains '7-Zip plugin host Debug UnicodeDirectoryMerge') {
        throw '7-Zip merge regression must be registered in targeted and full plans for both variants.'
    }
    # The former mixed-privilege cases have a separate mandatory gate;
    # normal plans retain group and no-audit publication coverage.
    $standardPlan = @(Get-ManagerPlanForTest -Options @('--test'))
    $privilegedPlan = @(Get-ManagerPlanForTest -Options @('--test-privileged'))
    $combinedPlan = @(Get-ManagerPlanForTest -Options @('--test-all','--test-privileged'))
    $expectedPrivileged = @(
        'Native C++ prerequisites [privileged]',
        'Native C++: tools\tests\archive_mutation_owner_group.cpp [privileged]',
        'Native C++: tools\tests\archive_mutation_audit_sacl.cpp [privileged]'
    )
    if (($privilegedPlan -join '|') -cne ($expectedPrivileged -join '|') -or
        @($standardPlan | Where-Object { $_.EndsWith(' [privileged]', [StringComparison]::Ordinal) }).Count -ne 0 -or
        @($fullPlan | Where-Object { $_.EndsWith(' [privileged]', [StringComparison]::Ordinal) }).Count -ne 0 -or
        $standardPlan -cnotcontains 'Native C++: tools\tests\archive_mutation_owner_group.cpp' -or
        $standardPlan -cnotcontains 'Native C++: tools\tests\archive_mutation_audit_sacl.cpp' -or
        $combinedPlan.Count -ne ($fullPlan.Count + $privilegedPlan.Count) -or
        @(Compare-Object -ReferenceObject @($fullPlan + $privilegedPlan) -DifferenceObject $combinedPlan).Count -ne 0) {
        throw 'Standard and privileged manager test scope is incomplete or overlapping.'
    }
    $singlePlan = @(Get-ManagerPlanForTest -Options @('--test-pictview'))
    if ($singlePlan.Count -ne 1 -or $singlePlan[0] -cne 'PictView WIC headless') {
        throw 'Standalone PictView dispatch is missing from the progress plan.'
    }
    Write-Host "PASS: real manager test plans: all=$($fullPlan.Count), Release=$($releasePlan.Count), Debug=$($debugPlan.Count), Renamer=$($renamerPlan.Count), Privileged=$($privilegedPlan.Count)."
}
finally {
    Remove-Item -LiteralPath $temporary -Recurse -Force -ErrorAction SilentlyContinue
}
