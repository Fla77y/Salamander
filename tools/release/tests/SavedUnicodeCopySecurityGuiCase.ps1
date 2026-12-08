# Invoked only by the isolated real-host SavedUnicodeCopySecurity scenario.
function Test-SavedUnicodeCopySecurityGui {
    param([string]$Root, [string]$Source, [string]$Destination, [string]$MoveDirectory)

    $sections = [Security.AccessControl.AccessControlSections]::Access -bor
        [Security.AccessControl.AccessControlSections]::Owner -bor
        [Security.AccessControl.AccessControlSections]::Group
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    try { $userSid = $identity.User } finally { $identity.Dispose() }
    $authenticated = [Security.Principal.SecurityIdentifier]::new('S-1-5-11')
    $allow = [Security.AccessControl.AccessControlType]::Allow

    function Get-TestSecurity([string]$Path) {
        [IO.FileSystemAclExtensions]::GetAccessControl([IO.FileInfo]::new($Path), $sections)
    }
    function Get-TestSecuritySignature([string]$Path) {
        $acl = Get-TestSecurity $Path
        $rules = @($acl.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier]) |
            ForEach-Object {
                '{0}|{1}|{2}|{3}|{4}|{5}' -f $_.IdentityReference.Value, [int]$_.FileSystemRights,
                    [int]$_.AccessControlType, [int]$_.InheritanceFlags, [int]$_.PropagationFlags, $_.IsInherited
            } | Sort-Object)
        @($acl.GetOwner([Security.Principal.SecurityIdentifier]).Value,
          $acl.GetGroup([Security.Principal.SecurityIdentifier]).Value,
          [string]$acl.AreAccessRulesProtected, ($rules -join ';')) -join ':'
    }
    function Set-TestProtectedSecurity([string]$Path, [Security.AccessControl.FileSystemRights]$Rights) {
        $acl = [Security.AccessControl.FileSecurity]::new()
        $acl.SetAccessRuleProtection($true, $false)
        $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new(
            $userSid, [Security.AccessControl.FileSystemRights]::FullControl, $allow))
        $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($authenticated, $Rights, $allow))
        [IO.FileSystemAclExtensions]::SetAccessControl([IO.FileInfo]::new($Path), $acl)
        Assert-True ((Get-TestSecurity $Path).AreAccessRulesProtected) 'Fixture DACL is protected'
        $actual = @((Get-TestSecurity $Path).GetAccessRules($true, $false, [Security.Principal.SecurityIdentifier]) |
            Where-Object { $_.IdentityReference.Value -eq $authenticated.Value -and
                ($_.FileSystemRights -band $Rights) -eq $Rights -and $_.AccessControlType -eq $allow })
        Assert-True ($actual.Count -eq 1) 'Fixture contains intended explicit ACL'
    }

    $expected = @{}
    $sourceBytes = @{}
    $writeTime = [DateTime]::new(2020, 1, 2, 3, 4, 6, [DateTimeKind]::Utc)
    foreach ($name in @($utfName, $secondName)) {
        $file = Join-Path $Source $name
        $sourceBytes[$name] = [IO.File]::ReadAllBytes($file)
        $rights = if ($name -ceq $utfName) { [Security.AccessControl.FileSystemRights]::Read } else {
            [Security.AccessControl.FileSystemRights]::ReadAndExecute
        }
        Set-TestProtectedSecurity $file $rights
        [IO.File]::SetLastWriteTimeUtc($file, $writeTime)
        $expected[$name] = Get-TestSecuritySignature $file
        Assert-True ([IO.FileInfo]::new($file).Length -lt 1MB) 'Copy Security fixture uses a small regular file'
    }
    Assert-True ($expected[$utfName] -cne $expected[$secondName]) 'Source security fixtures are distinguishable'
    $ownerPid = [uint32]$process.Id
    $scenarios = @(
        @{ Destination = $Destination; Names = @($utfName); Prompt = 'Copy the Unicode file' }
        @{ Destination = $MoveDirectory; Names = @($utfName, $secondName); Prompt = 'Copy 2 selected Unicode/ASCII disk files' }
    )
    foreach ($case in $scenarios) {
        Send-Keys '{TAB}'
        Go-ToPath $case.Destination
        Send-Keys '{TAB}'
        Assert-True ((Read-PanelPath) -ceq $Source) 'Copy Security source panel verified'
        if ($case.Names.Count -eq 1) {
            Focus-DirectoryRow -Name $utfName
            Assert-True ((Read-FocusedFullname) -ceq (Join-Path $Source $utfName)) 'Copy Security source identity verified'
        } else {
            Select-TwoRegularFiles -ExpectedNames $case.Names
        }
        Send-Keys '{F5}'
        Wait-Until { (Get-TestDialog) -match $case.Prompt } 'saved Copy Security F5 confirmation'
        Send-Keys '{ENTER}'
        foreach ($name in $case.Names) {
            $copied = Join-Path $case.Destination $name
            Wait-Until {
                [IO.File]::Exists($copied) -and [IO.File]::GetLastWriteTimeUtc($copied) -eq $writeTime
            } "Copy Security F5 copied $name"
        }
        Wait-Until {
            [SalamanderGuiNative]::FindOwnedDialogControl($ownerPid, 158, $null) -eq [IntPtr]::Zero
        } 'Copy Security worker finished'
        foreach ($name in $case.Names) {
            $copied = Join-Path $case.Destination $name
            $original = Join-Path $Source $name
            Assert-True ((Get-TestSecuritySignature $copied) -ceq $expected[$name]) 'Copy Security preserves owner, group, protected DACL and ACEs'
            Assert-True ((Get-TestSecuritySignature $original) -ceq $expected[$name]) 'Copy Security leaves source ACL unchanged'
            Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
                [IO.File]::ReadAllBytes($copied), [byte[]]$sourceBytes[$name])) 'Copy Security preserves target bytes'
            Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
                [IO.File]::ReadAllBytes($original), [byte[]]$sourceBytes[$name])) 'Copy Security preserves source bytes'
        }
        Assert-True (@([IO.Directory]::GetFileSystemEntries($case.Destination)).Count -eq $case.Names.Count) 'Copy Security exact destination inventory'
    }

    $collisionDirectory = Join-Path $Root 'copy-security-collision'
    [void][IO.Directory]::CreateDirectory($collisionDirectory)
    Send-Keys '{TAB}'
    Go-ToPath $collisionDirectory
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $Source) 'Copy Security collision source panel verified'
    Focus-DirectoryRow -Name $utfName
    Assert-True ((Read-FocusedFullname) -ceq (Join-Path $Source $utfName)) 'Copy Security collision source identity verified'
    Send-Keys '{F5}'
    Wait-Until { (Get-TestDialog) -match 'Copy the Unicode file' } 'Copy Security late collision confirmation'
    $collisionTarget = Join-Path $collisionDirectory $utfName
    $collisionBytes = [Text.Encoding]::UTF8.GetBytes('Existing target with independent security')
    [IO.File]::WriteAllBytes($collisionTarget, $collisionBytes)
    Set-TestProtectedSecurity $collisionTarget ([Security.AccessControl.FileSystemRights]::Write)
    $collisionSecurity = Get-TestSecuritySignature $collisionTarget
    Assert-True ($collisionSecurity -cne $expected[$utfName]) 'Existing target ACL differs from source'
    Send-Keys '{ENTER}'
    $errorDialog = @{ Window = [IntPtr]::Zero }
    Wait-Until {
        $replaceDialog = [SalamanderGuiNative]::FindOwnedDialogControl($ownerPid, 181, $collisionTarget)
        Assert-True ($replaceDialog -eq [IntPtr]::Zero) 'Copy Security forbids overwriting a small-copy target'
        $errorDialog.Window = [SalamanderGuiNative]::FindOwnedDialogControl($ownerPid, 171, $collisionTarget)
        $errorDialog.Window -ne [IntPtr]::Zero
    } 'Copy Security worker reports the late target collision'
    [SalamanderGuiNative]::PostOwnedCopyDialogButton($errorDialog.Window, $ownerPid, 2)
    Wait-Until {
        [SalamanderGuiNative]::FindOwnedDialogControl($ownerPid, 158, $null) -eq [IntPtr]::Zero
    } 'Copy Security worker closes after cancelling collision'
    Assert-True ((Get-TestSecuritySignature $collisionTarget) -ceq $collisionSecurity) 'Collision preserves existing target security'
    Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
        [IO.File]::ReadAllBytes($collisionTarget), $collisionBytes)) 'Collision preserves existing target bytes'
    Assert-True ((Get-TestSecuritySignature (Join-Path $Source $utfName)) -ceq $expected[$utfName]) 'Collision preserves source security'
    Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
        [IO.File]::ReadAllBytes((Join-Path $Source $utfName)), [byte[]]$sourceBytes[$utfName])) 'Collision preserves source bytes'
    Assert-True (@([IO.Directory]::GetFileSystemEntries($collisionDirectory)).Count -eq 1) 'Collision creates no extra entries'
}
