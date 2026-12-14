#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Loaded only by the ZIP host scenario of the existing GUI driver.
# All paths and the password belong to a fresh disposable test fixture.
function Invoke-ZipHostFixtureTool {
    param([string[]]$Arguments, [string]$Directory)
    $info = [Diagnostics.ProcessStartInfo]::new($ZipHostSevenZip)
    $info.WorkingDirectory = $Directory
    $info.UseShellExecute = $false
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    foreach ($arg in $Arguments) { $info.ArgumentList.Add($arg) }
    $child = [Diagnostics.Process]::Start($info)
    if ($null -eq $child) { throw 'Could not start fixture 7-Zip.' }
    try {
        $stdout = $child.StandardOutput.ReadToEndAsync()
        $stderr = $child.StandardError.ReadToEndAsync()
        if (-not $child.WaitForExit(30000)) { throw '7-Zip fixture timeout.' }
        if (-not $stdout.Wait(5000) -or -not $stderr.Wait(5000)) { throw '7-Zip output did not close.' }
        $text = $stdout.GetAwaiter().GetResult()
        $errorText = $stderr.GetAwaiter().GetResult()
        if ($text) { Write-Host $text.TrimEnd() }
        if ($errorText) { Write-Host $errorText.TrimEnd() }
        if ($child.ExitCode -ne 0) { throw "7-Zip fixture exited $($child.ExitCode)." }
        return $text
    }
    finally {
        try {
            if (-not $child.HasExited) {
                $child.Kill()
                if (-not $child.WaitForExit(5000)) { throw '7-Zip fixture process did not terminate.' }
            }
        }
        finally { $child.Dispose() }
    }
}

function Initialize-ZipHostFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) {
        throw 'ZIP host ASCII baseline requires a short ASCII temporary path.'
    }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\zip\zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built ZIP plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing 7-Zip fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $fixtureDir = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-input')).FullName
    $file = Join-Path $fixtureDir 'payload.txt'
    [IO.File]::WriteAllText($file, ('OpenSalamander ZIP host regression 0123456789' * 4096), [Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.zip'
    $password = 'SfxTest123'
    $encrypted = $ZipHostEncryption -eq 'ZipCrypto'
    $args7z = @('a','-tzip','-mm=Deflate','-bd','-y')
    if ($encrypted) { $args7z += @('-mem=ZipCrypto', "-p$password") }
    $args7z += @($archive,'payload.txt')
    $null = Invoke-ZipHostFixtureTool -Arguments $args7z -Directory $fixtureDir
    $listing = Invoke-ZipHostFixtureTool -Arguments @('l','-slt',$archive) -Directory $fixtureDir
    $method = if ($encrypted) { 'ZipCrypto Deflate' } else { 'Deflate' }
    $flag = if ($encrypted) { '+' } else { '-' }
    $lines = @($listing -split '\r?\n')
    if ($lines -cnotcontains "Method = $method" -or $lines -cnotcontains "Encrypted = $flag") {
        throw 'Unexpected ZIP host fixture method or encryption.'
    }
    $testArgs = @('t','-bd')
    if ($encrypted) { $testArgs += "-p$password" }
    $testArgs += $archive
    $null = Invoke-ZipHostFixtureTool -Arguments $testArgs -Directory $fixtureDir
    [pscustomobject]@{
        Archive = $archive
        ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        PayloadHash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        SourceFile = $file
        Plugin = [IO.Path]::GetFullPath($module)
        Password = $password
        Encrypted = $encrypted
    }
}

# Dialog resources are from src/lang/lang.rh, lang.rc and
# src/plugins/zip/lang/lang.rh, lang.rc. No localized caption is assumed.
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class ZipHostDialogs
{
    private delegate bool Callback(IntPtr window, IntPtr arg);
    [DllImport("user32.dll")] private static extern bool EnumWindows(Callback callback, IntPtr arg);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] private static extern bool IsWindowEnabled(IntPtr window);
    [DllImport("user32.dll")] private static extern IntPtr GetDlgItem(IntPtr window, int id);
    [DllImport("user32.dll")] private static extern IntPtr GetParent(IntPtr window);
    [DllImport("user32.dll")] private static extern IntPtr GetAncestor(IntPtr window, uint flags);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, EntryPoint="GetClassNameW")]
    private static extern int GetClassName(IntPtr window, StringBuilder name, int capacity);
    [DllImport("user32.dll", EntryPoint="GetWindowLongW")]
    private static extern int GetWindowLong(IntPtr window, int index);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, EntryPoint="SendMessageTimeoutW", SetLastError=true)]
    private static extern IntPtr ReadText(IntPtr window, uint msg, UIntPtr w, StringBuilder text,
        uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, EntryPoint="SendMessageTimeoutW", SetLastError=true)]
    private static extern IntPtr WriteText(IntPtr window, uint msg, UIntPtr w, string text,
        uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll", EntryPoint="PostMessageW", SetLastError=true)]
    private static extern bool PostMessage(IntPtr window, uint msg, IntPtr w, IntPtr l);
    private const uint Flags = 0x23;
    private static bool Owned(IntPtr hwnd, uint pid)
    {
        uint actual;
        return hwnd != IntPtr.Zero && GetWindowThreadProcessId(hwnd, out actual) != 0 && actual == pid;
    }
    private static bool IsClass(IntPtr hwnd, string expected)
    {
        var text = new StringBuilder(128);
        return GetClassName(hwnd, text, text.Capacity) > 0 &&
            String.Equals(text.ToString(), expected, StringComparison.OrdinalIgnoreCase);
    }
    private static IntPtr Control(IntPtr dialog, int id, uint pid, string cls)
    {
        var hwnd = GetDlgItem(dialog, id);
        return Owned(hwnd, pid) && GetParent(hwnd) == dialog && IsClass(hwnd, cls) ? hwnd : IntPtr.Zero;
    }
    private static string Text(IntPtr hwnd)
    {
        var text = new StringBuilder(4096);
        UIntPtr result;
        if (ReadText(hwnd, 0x000D, new UIntPtr(4096), text, Flags, 1000, out result) == IntPtr.Zero)
            throw new InvalidOperationException("ZIP host dialog text read timed out.");
        return text.ToString();
    }
    private static bool Dialog(IntPtr hwnd, IntPtr main, uint pid)
    {
        return Owned(main, pid) && IsClass(main, "SalamanderMainWindowVer25") &&
            Owned(hwnd, pid) && IsWindowVisible(hwnd) && IsWindowEnabled(hwnd) &&
            IsClass(hwnd, "#32770") && GetAncestor(hwnd, 3) == main; // GA_ROOTOWNER
    }
    private static bool Match(IntPtr dlg, IntPtr main, uint pid, bool password, string target,
        string expectedMember = "payload.txt")
    {
        if (!Dialog(dlg, main, pid) || Control(dlg, 1, pid, "Button") == IntPtr.Zero ||
            Control(dlg, 2, pid, "Button") == IntPtr.Zero) return false;
        if (password)
        {
            var edit = Control(dlg, 120, pid, "Edit");
            var file = Control(dlg, 121, pid, "Static");
            if (edit == IntPtr.Zero || file == IntPtr.Zero ||
                Control(dlg, 118, pid, "Button") == IntPtr.Zero ||
                Control(dlg, 119, pid, "Button") == IntPtr.Zero ||
                (GetWindowLong(edit, -16) & 0x20) == 0 || !IsWindowEnabled(edit)) return false;
            string member = Text(file);
            return member == expectedMember || member.EndsWith("\\" + expectedMember, StringComparison.Ordinal);
        }
        var combo = Control(dlg, 210, pid, "ComboBox");
        var subject = Control(dlg, 209, pid, "Static");
        if (combo == IntPtr.Zero || subject == IntPtr.Zero ||
            Control(dlg, 362, pid, "Button") == IntPtr.Zero) return false;
        return String.Equals(Text(combo).TrimEnd('\\'), target.TrimEnd('\\'), StringComparison.OrdinalIgnoreCase) &&
            Text(subject).Contains(expectedMember, StringComparison.Ordinal);
    }
    public static bool TryConfirm(IntPtr main, uint pid, bool password, string target, string fixturePassword)
    {
        return TryConfirm(main, pid, password, target, fixturePassword, "payload.txt");
    }
    public static bool TryConfirm(IntPtr main, uint pid, bool password, string target, string fixturePassword,
        string expectedMember)
    {
        if (String.IsNullOrEmpty(expectedMember)) throw new ArgumentException("Expected archive member is required.");
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            // Avoid propagating managed exceptions across a native callback.
            if (Dialog(hwnd, main, pid)) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("ZIP host window enumeration failed.");
        IntPtr found = IntPtr.Zero;
        foreach (IntPtr hwnd in candidates)
        {
            if (!Match(hwnd, main, pid, password, target, expectedMember)) continue;
            if (found != IntPtr.Zero) throw new InvalidOperationException("Ambiguous ZIP host dialog.");
            found = hwnd;
        }
        if (found == IntPtr.Zero) return false;
        if (!Match(found, main, pid, password, target, expectedMember))
            throw new InvalidOperationException("ZIP host dialog changed before confirmation.");
        if (password)
        {
            var edit = Control(found, 120, pid, "Edit");
            UIntPtr result;
            if (edit == IntPtr.Zero ||
                WriteText(edit, 0x000C, UIntPtr.Zero, fixturePassword, Flags, 2000, out result) == IntPtr.Zero ||
                result == UIntPtr.Zero) throw new InvalidOperationException("ZIP host password rejected.");
        }
        var ok = Control(found, 1, pid, "Button");
        if (!Match(found, main, pid, password, target, expectedMember) || ok == IntPtr.Zero ||
            !IsWindowEnabled(ok) || !PostMessage(found, 0x0111, new IntPtr(1), ok))
            throw new InvalidOperationException("ZIP host verified IDOK failed.");
        return true;
    }
    // Shared native host copy dialog: cancel only a uniquely identified
    // archive extraction with the exact fixture member and destination.
    public static bool TryCancelCopy(IntPtr main, uint pid, string target)
    {
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (Dialog(hwnd, main, pid)) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("Archive copy window enumeration failed.");
        IntPtr found = IntPtr.Zero;
        foreach (var hwnd in candidates)
        {
            if (!Match(hwnd, main, pid, false, target)) continue;
            if (found != IntPtr.Zero) throw new InvalidOperationException("Ambiguous archive copy dialog.");
            found = hwnd;
        }
        if (found == IntPtr.Zero) return false;
        var cancel = Control(found, 2, pid, "Button");
        if (!Match(found, main, pid, false, target) || cancel == IntPtr.Zero ||
            !IsWindowEnabled(cancel) || !IsWindowVisible(cancel) ||
            !PostMessage(found, 0x0111, new IntPtr(2), cancel))
            throw new InvalidOperationException("Verified archive copy cancel failed.");
        return true;
    }
    [DllImport("user32.dll")] private static extern bool EnumChildWindows(IntPtr window, Callback callback, IntPtr arg);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", SetLastError=true)]
    private static extern IntPtr SendNumber(IntPtr window, uint msg, UIntPtr w, IntPtr l,
        uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll")] private static extern short GetKeyState(int key);

    private static ulong Number(IntPtr hwnd, uint msg, uint value)
    {
        UIntPtr result;
        if (SendNumber(hwnd, msg, new UIntPtr(value), IntPtr.Zero, Flags, 2000, out result) == IntPtr.Zero)
            throw new InvalidOperationException("ZIP mutation control message timed out.");
        return result.ToUInt64();
    }
    private static void SetText(IntPtr hwnd, string value)
    {
        UIntPtr result;
        if (WriteText(hwnd, 0x000C, UIntPtr.Zero, value, Flags, 2000, out result) == IntPtr.Zero ||
            result == UIntPtr.Zero || Text(hwnd) != value)
            throw new InvalidOperationException("ZIP mutation destination rejected.");
    }
    private static string Caption(IntPtr dialog)
    {
        return Text(dialog);
    }
    private static bool HasPrompt(IntPtr dialog, uint pid, string first, string second)
    {
        var controls = new List<IntPtr>();
        EnumChildWindows(dialog, (hwnd, arg) => {
            if (Owned(hwnd, pid) && !IsClass(hwnd, "Button") && IsWindowVisible(hwnd)) controls.Add(hwnd);
            return true;
        }, IntPtr.Zero);
        foreach (var hwnd in controls)
        {
            string text = Text(hwnd);
            if (text.Contains(first, StringComparison.Ordinal) && text.Contains(second, StringComparison.Ordinal))
                return true;
        }
        return false;
    }
    // Cross-process GetWindowTextW reads the cached top-level caption without
    // sending WM_GETTEXT into a progress window or a closing modal dialog.
    [DllImport("user32.dll", CharSet=CharSet.Unicode, EntryPoint="GetWindowTextW")]
    private static extern int GetWindowText(IntPtr hwnd, StringBuilder text, int capacity);
    private static string ArchiveWindowCaption(IntPtr hwnd)
    {
        var title = new StringBuilder(512);
        GetWindowText(hwnd, title, title.Capacity);
        return title.ToString();
    }
    // IDD_OVERWRITE (src/lang/lang.rc): existing target first, incoming member second.
    // The progress dialog can own the overwrite dialog; the root owner must be the test host.
    private static bool ArchiveOverwriteMatch(IntPtr dlg, IntPtr main, uint pid, string target, string member)
    {
        if (!Dialog(dlg, main, pid) || ArchiveWindowCaption(dlg) != "Confirm File Overwrite") return false;
        var oldName = Control(dlg, 181, pid, "Static");
        var newName = Control(dlg, 183, pid, "Static");
        return oldName != IntPtr.Zero && newName != IntPtr.Zero &&
            String.Equals(Text(oldName), target, StringComparison.Ordinal) &&
            String.Equals(Text(newName), member, StringComparison.Ordinal) &&
            Control(dlg, 182, pid, "Static") != IntPtr.Zero &&
            Control(dlg, 184, pid, "Static") != IntPtr.Zero &&
            Control(dlg, 6, pid, "Button") != IntPtr.Zero &&
            Control(dlg, 185, pid, "Button") != IntPtr.Zero &&
            Control(dlg, 173, pid, "Button") != IntPtr.Zero &&
            Control(dlg, 174, pid, "Button") != IntPtr.Zero &&
            Control(dlg, 2, pid, "Button") != IntPtr.Zero;
    }
    public static bool TryArchiveOverwrite(IntPtr main, uint pid, string target, string member, string decision)
    {
        int id = decision == "Yes" ? 6 : decision == "Skip" ? 173 : decision == "Cancel" ? 2 : 0;
        if (id == 0) throw new ArgumentException("Unknown overwrite decision.");
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (Dialog(hwnd, main, pid)) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("Archive overwrite enumeration failed.");
        IntPtr found = IntPtr.Zero;
        foreach (var hwnd in candidates)
        {
            if (!ArchiveOverwriteMatch(hwnd, main, pid, target, member)) continue;
            if (found != IntPtr.Zero) throw new InvalidOperationException("Ambiguous archive overwrite dialog.");
            found = hwnd;
        }
        if (found == IntPtr.Zero) return false;
        var button = Control(found, id, pid, "Button");
        if (!ArchiveOverwriteMatch(found, main, pid, target, member) || button == IntPtr.Zero ||
            Text(button).Replace("&", "") != decision || !IsWindowEnabled(button) || !IsWindowVisible(button) ||
            !PostMessage(found, 0x0111, new IntPtr(id), button))
            throw new InvalidOperationException("Verified archive overwrite decision failed.");
        return true;
    }
    public static bool TryArchiveOverwriteBatchPolicy(IntPtr main, uint pid, string target, string member, string decision)
    {
        int id = decision == "All" ? 185 : decision == "Skip All" ? 174 : 0;
        if (id == 0) throw new ArgumentException("Unknown overwrite decision.");
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (Dialog(hwnd, main, pid)) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("Archive overwrite enumeration failed.");
        IntPtr found = IntPtr.Zero;
        foreach (var hwnd in candidates)
        {
            if (!ArchiveOverwriteMatch(hwnd, main, pid, target, member)) continue;
            if (found != IntPtr.Zero) throw new InvalidOperationException("Ambiguous archive overwrite dialog.");
            found = hwnd;
        }
        if (found == IntPtr.Zero) return false;
        var button = Control(found, id, pid, "Button");
        if (!ArchiveOverwriteMatch(found, main, pid, target, member) || button == IntPtr.Zero ||
            Text(button).Replace("&", "") != decision || !IsWindowEnabled(button) || !IsWindowVisible(button) ||
            !PostMessage(found, 0x0111, new IntPtr(id), button))
            throw new InvalidOperationException("Verified archive overwrite decision failed.");
        return true;
    }
    // IDD_ZIPUNPACKPROG: normal archive progress, not an error.
    // Only the exact owned single-total template may defer the poll.
    public static bool IsOnlyArchiveCopyProgress(IntPtr main, uint pid)
    {
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (hwnd != main && Owned(hwnd, pid) && IsWindowVisible(hwnd) &&
                GetAncestor(hwnd, 3) == main && IsClass(hwnd, "#32770"))
                candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("Archive progress enumeration failed.");
        if (candidates.Count != 1) return false;
        IntPtr dlg = candidates[0];
        if (!Dialog(dlg, main, pid) || ArchiveWindowCaption(dlg) != "Copy" ||
            Control(dlg, 1, pid, "Button") != IntPtr.Zero ||
            Control(dlg, 2, pid, "Button") == IntPtr.Zero ||
            Control(dlg, 499, pid, "Static") == IntPtr.Zero ||
            Control(dlg, 496, pid, "Static") == IntPtr.Zero) return false;
        for (int id = 491; id <= 495; ++id)
            if (Control(dlg, id, pid, "Static") == IntPtr.Zero) return false;
        return Dialog(dlg, main, pid);
    }
    public static string ArchiveCopyError(IntPtr main, uint pid)
    {
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (Owned(hwnd, pid) && IsWindowVisible(hwnd) && IsWindowEnabled(hwnd) &&
                GetAncestor(hwnd, 3) == main && hwnd != main) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("Archive error enumeration failed.");
        foreach (var hwnd in candidates)
        {
            string title = ArchiveWindowCaption(hwnd);
            if (!title.StartsWith("Copy Error", StringComparison.Ordinal)) continue;
            if (!Owned(hwnd, pid) || GetAncestor(hwnd, 3) != main ||
                !IsWindowVisible(hwnd) || !IsWindowEnabled(hwnd)) continue;
            var children = new List<IntPtr>();
            EnumChildWindows(hwnd, (child, arg) => {
                if (Owned(child, pid) && IsWindowVisible(child) && IsClass(child, "Static")) children.Add(child);
                return true;
            }, IntPtr.Zero);
            var lines = new List<string> { title };
            foreach (var child in children)
            {
                if (!Owned(child, pid) || GetAncestor(child, 3) != main) continue;
                try
                {
                    string value = Text(child);
                    if (!String.IsNullOrWhiteSpace(value)) lines.Add(value);
                }
                catch (InvalidOperationException ex)
                {
                    // The verified error itself still fails the test, even
                    // if one diagnostic label cannot be read.
                    lines.Add("Error detail unavailable: " + ex.Message);
                }
            }
            return String.Join(" | ", lines);
        }
        return null;
    }
    private static bool SamePath(string a, string b)
    {
        return String.Equals(a, b, StringComparison.OrdinalIgnoreCase);
    }
    public static void PostPack(IntPtr main, uint pid)
    {
        if (!Owned(main, pid) || !IsClass(main, "SalamanderMainWindowVer25") ||
            !IsWindowEnabled(main) || !IsWindowVisible(main) ||
            (GetKeyState(0x10) & 0x8000) != 0 || (GetKeyState(0x11) & 0x8000) != 0 ||
            (GetKeyState(0x12) & 0x8000) != 0 ||
            !PostMessage(main, 0x0111, new IntPtr(850), IntPtr.Zero))
            throw new InvalidOperationException("Refusing unverified CM_PACK.");
    }
    // Each phase has distinct resources and text. Never acknowledge an
    // unknown modal, an overwrite-whole-archive button, or a foreign PID.
    private static bool MutationMatch(IntPtr dlg, IntPtr main, uint pid, string phase, string archive, string member, string disk)
    {
        if (!Dialog(dlg, main, pid)) return false;
        if (phase == "Pack")
        {
            var subject = Control(dlg, 209, pid, "Static");
            return subject != IntPtr.Zero && Control(dlg, 210, pid, "ComboBox") != IntPtr.Zero &&
                Control(dlg, 511, pid, "ComboBox") != IntPtr.Zero &&
                Control(dlg, 512, pid, "Button") != IntPtr.Zero &&
                Text(subject).Contains(member, StringComparison.Ordinal);
        }
        if (phase == "Options" || phase == "OptionsCancel" || phase == "OptionsObserve")
        {
            var name = Control(dlg, 101, pid, "Static");
            return name != IntPtr.Zero && SamePath(Text(name), archive) &&
                Control(dlg, 102, pid, "Button") != IntPtr.Zero &&
                Control(dlg, 104, pid, "Button") != IntPtr.Zero &&
                Control(dlg, 106, pid, "Button") != IntPtr.Zero &&
                Control(dlg, 110, pid, "Button") != IntPtr.Zero;
        }
        if (phase == "Add")
        {
            var yes = Control(dlg, 6, pid, "Button");
            var no = Control(dlg, 7, pid, "Button");
            return yes != IntPtr.Zero && no != IntPtr.Zero &&
                Text(yes).Replace("&", "") == "Add" && Text(no).Replace("&", "") == "Overwrite" &&
                HasPrompt(dlg, pid, System.IO.Path.GetFileName(archive), "into existing archive");
        }
        if (phase == "Replace")
        {
            var oldName = Control(dlg, 181, pid, "Static");
            var newName = Control(dlg, 183, pid, "Static");
            return oldName != IntPtr.Zero && newName != IntPtr.Zero &&
                SamePath(Text(oldName), archive + "\\" + member) && SamePath(Text(newName), disk) &&
                Control(dlg, 185, pid, "Button") != IntPtr.Zero &&
                Control(dlg, 173, pid, "Button") != IntPtr.Zero;
        }
        if (phase == "CreateCollision")
        {
            // Debug SalMessageBox decorates the same resource caption.
            string title = ArchiveWindowCaption(dlg);
            return (title == "Pack" || title == "[#] Pack [#]") &&
                Control(dlg, 1, pid, "Button") != IntPtr.Zero && HasPrompt(dlg, pid, "(183)", "");
        }
        if (phase == "Delete")
            return Caption(dlg) == "Confirm Delete" && Control(dlg, 7, pid, "Button") != IntPtr.Zero &&
                HasPrompt(dlg, pid, member, "from archive?");
        throw new InvalidOperationException("Unknown ZIP mutation dialog phase.");
    }
    public static bool TryMutation(IntPtr main, uint pid, string phase, string archive, string member, string disk)
    {
        var candidates = new List<IntPtr>();
        if (!EnumWindows((hwnd, arg) => {
            if (Dialog(hwnd, main, pid)) candidates.Add(hwnd);
            return true;
        }, IntPtr.Zero)) throw new InvalidOperationException("ZIP mutation enumeration failed.");
        IntPtr found = IntPtr.Zero;
        foreach (var hwnd in candidates)
        {
            if (!MutationMatch(hwnd, main, pid, phase, archive, member, disk)) continue;
            if (found != IntPtr.Zero) throw new InvalidOperationException("Ambiguous ZIP mutation dialog.");
            found = hwnd;
        }
        if (found == IntPtr.Zero) return false;
        if (!MutationMatch(found, main, pid, phase, archive, member, disk))
            throw new InvalidOperationException("ZIP mutation dialog changed.");
        int id = 1;
        if (phase == "Pack")
        {
            var packer = Control(found, 511, pid, "ComboBox");
            UIntPtr selected;
            if (Text(packer) != "ZIP (Plugin)")
            {
                if (WriteText(packer, 0x0158, new UIntPtr(uint.MaxValue), "ZIP (Plugin)", Flags, 2000, out selected) == IntPtr.Zero ||
                    selected.ToUInt64() > 10000)
                    throw new InvalidOperationException("ZIP (Plugin) packer not available.");
                Number(packer, 0x014E, (uint)selected.ToUInt64()); // CB_SETCURSEL
                UIntPtr notification;
                if (SendNumber(found, 0x0111, new UIntPtr(511u | (1u << 16)), packer, Flags, 2000, out notification) == IntPtr.Zero)
                    throw new InvalidOperationException("ZIP packer selection notification failed.");
            }
            if (Text(packer) != "ZIP (Plugin)") throw new InvalidOperationException("Wrong selected packer.");
            var move = Control(found, 512, pid, "Button");
            Number(move, 0x00F1, 0); // BM_SETCHECK: never delete source files
            if (Number(move, 0x00F0, 0) != 0) throw new InvalidOperationException("Pack move option is checked.");
            SetText(Control(found, 210, pid, "ComboBox"), archive);
        }
        else if (phase == "Options" || phase == "OptionsCancel" || phase == "OptionsObserve")
        {
            // OnOK reads these exact checkbox states. Do not save preferences.
            foreach (int check in new[] {102,104,106,110})
            {
                var control = Control(found, check, pid, "Button");
                if (Number(control, 0x00F0, 0) != 0)
                    throw new InvalidOperationException("Unexpected ZIP extended option; refusing to change archive type.");
            }
            if (phase == "OptionsObserve") return true;
            if (phase == "OptionsCancel") id = 2; // IDCANCEL on the verified options dialog.
        }
        else if (phase != "CreateCollision") id = 6; // Add/Yes only; never Overwrite whole archive or All.
        var button = Control(found, id, pid, "Button");
        if (!MutationMatch(found, main, pid, phase, archive, member, disk) ||
            button == IntPtr.Zero || !IsWindowEnabled(button) || !IsWindowVisible(button) ||
            !PostMessage(found, 0x0111, new IntPtr(id), button))
            throw new InvalidOperationException("ZIP mutation verified confirmation failed.");
        return true;
    }

}
'@

function Test-ZipHostExtraction {
    param([Parameter(Mandatory)]$Fixture)
    # The existing driver has already navigated the active right panel to
    # source. Verify both panels and exact focused row before opening ZIP.
    Assert-True ((Read-PanelPath) -ceq $source) 'ZIP source panel path'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'ZIP destination panel path'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'ZIP source panel active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'fixture.zip') 'Exact ZIP fixture selected'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact ZIP source archive identity'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited opening ZIP fixture.' }
        $dialog = Get-TestDialog
        if ($dialog) { throw "ZIP open displayed a dialog: $dialog" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } 'ZIP archive panel path'
    $process.Refresh()
    $modules = @($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    })
    Assert-True ($modules.Count -eq 1) 'Exact built ZIP plugin loaded in host PID'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'payload.txt') 'Exact archive member selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive panel identity before copy'
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) 'Fresh empty ZIP extraction destination'
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited before ZIP extraction confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '')
    } 'verified archive copy dialog with exact fixture member and target'
    if ($Fixture.Encrypted) {
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited before ZIP password dialog.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $true, $destination, $Fixture.Password)
        } 'verified ZIP plugin password dialog'
        Write-Host 'PASS: ZIP plugin fixture password submitted automatically'
    }
    $target = Join-Path $destination 'payload.txt'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited during ZIP extraction.' }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
        if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
        try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash }
        catch [System.IO.IOException] { return $false }
    } 'ZIP plugin extraction with exact SHA-256' -TimeoutSecondsOverride 60
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 1) 'Only intended ZIP member extracted'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'ZIP source archive unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.SourceFile -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Independent original ZIP payload unchanged'
    Write-Host "PASS: real ZIP plugin Deflate extraction ($ZipHostEncryption) with SHA-256 integrity."
}


# Separate real-host scenarios. The original short ASCII cases stay unchanged.
function Initialize-ZipHostWideFixture {
    param([switch]$Tree)
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw 'ZIP host fixture root must be short ASCII.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\zip\zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built ZIP plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-wide-input')).FullName
    $reference = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-wide-reference')).FullName
    $leaf = 'payload-' + [char]0x6771 + [char]0x4EAC + [char]::ConvertFromUtf32(0x1F600) + '-e' + [char]0x0301 + '.txt'
    $file = Join-Path $seed $leaf
    [IO.File]::WriteAllText($file, ('OpenSalamander Unicode ZIP host 0123456789' * 4096), [Text.Encoding]::ASCII)
    # Force the W panel even on systems using UTF-8 as ACP, without making
    # the selected member or its copy dialog unnecessarily long.
    $control = 'keep-' + ([string][char]0x6771 * 95) + [char]::ConvertFromUtf32(0x1F600) + '.txt'
    $controlFile = Join-Path $seed $control
    [IO.File]::WriteAllText($controlFile, 'unselected control', [Text.Encoding]::ASCII)
    $controlHash = (Get-FileHash -LiteralPath $controlFile -Algorithm SHA256).Hash
    $archive = Join-Path $source 'fixture.zip'
    $encrypted = $ZipHostEncryption -eq 'UnicodeAes'
    $password = 'SfxTest123'
    $options = @('a','-tzip','-mm=Deflate','-mcu=on','-bd','-y')
    if ($encrypted) { $options += @('-mem=AES256', "-p$password") }
    $directoryName = 'nested-e' + [char]0x0301
    if ($Tree) {
        # ZIP specification uses '/' and an explicit directory marker.
        # The long control name forces W dispatch even under UTF-8 ACP.
        $zip = [IO.Compression.ZipFile]::Open($archive, [IO.Compression.ZipArchiveMode]::Create)
        try {
            [void]$zip.CreateEntry($directoryName + '/')
            foreach ($name in @($control,$leaf)) {
                $entry = $zip.CreateEntry($directoryName + '/' + $name)
                $stream = $entry.Open()
                try {
                    $bytes = [IO.File]::ReadAllBytes((Join-Path $seed $name))
                    $stream.Write($bytes, 0, $bytes.Length)
                }
                finally { $stream.Dispose() }
            }
        }
        finally { $zip.Dispose() }
        $zip = [IO.Compression.ZipFile]::OpenRead($archive)
        try {
            $actualPaths = @($zip.Entries | ForEach-Object FullName)
            $expectedPaths = @(($directoryName + '/'), ($directoryName + '/' + $control), ($directoryName + '/' + $leaf))
            Assert-True (($actualPaths -join [char]0) -ceq ($expectedPaths -join [char]0)) 'ZIP fixture stored exact forward slash paths'
        }
        finally { $zip.Dispose() }
        $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    }
    else {
        $null = Invoke-ZipHostFixtureTool -Arguments ($options + @($archive,$control,$leaf)) -Directory $seed
    }
    $options = @('x','-bd','-y',"-o$reference")
    if ($encrypted) { $options += "-p$password" }
    $null = Invoke-ZipHostFixtureTool -Arguments ($options + @($archive)) -Directory $seed
    if ($Tree) {
        $top = @([IO.Directory]::EnumerateFileSystemEntries($reference) | ForEach-Object { [IO.Path]::GetFileName($_) })
        Assert-True ($top.Count -eq 1 -and $top[0] -ceq $directoryName) 'Independent ZIP reference exact directory name'
        $reference = Join-Path $reference $directoryName
    }
    $expected = @($control,$leaf)
    $actual = @([IO.Directory]::EnumerateFileSystemEntries($reference) | ForEach-Object { [IO.Path]::GetFileName($_) })
    Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Independent ZIP reference exact names'
    $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference $leaf) -Algorithm SHA256).Hash -ceq $hash) 'Independent ZIP reference exact selected bytes'
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference $control) -Algorithm SHA256).Hash -ceq $controlHash) 'Independent ZIP reference exact control bytes'
    [pscustomobject]@{
        Archive = $archive; ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Plugin = [IO.Path]::GetFullPath($module); Leaf = $leaf; PayloadHash = $hash
        SourceFile = $file; Encrypted = $encrypted; Password = $password
        Control = $control; ControlFile = $controlFile; ControlHash = $controlHash
        DirectoryName = $directoryName
    }
}

function Test-ZipHostWideExtraction {
    param([Parameter(Mandatory)]$Fixture, [switch]$Tree)
    Assert-True ((Read-PanelPath) -ceq $source) 'Unicode ZIP source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'Unicode ZIP destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'Unicode ZIP active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact ZIP fixture selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening Unicode ZIP.' }
        if (Get-TestDialog) { throw "Unicode ZIP open displayed a dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } 'Unicode ZIP archive panel open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact ZIP SPL loaded in real host'
    if ($Tree) {
        Send-Keys '{END}'
        Assert-True ((Read-FocusedFilename) -ceq $Fixture.DirectoryName) 'Exact Unicode ZIP directory selected'
        Send-Keys '{ENTER}'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited entering Unicode ZIP directory.' }
            if (Get-TestDialog) { throw "Unicode ZIP directory displayed a dialog: $(Get-TestDialog)" }
            (Read-PanelPath).TrimEnd([char]92) -ceq ($Fixture.Archive + '\' + $Fixture.DirectoryName)
        } 'Exact Unicode ZIP directory navigation'
    }
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact Unicode ZIP member selected'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Control) 'Exact unselected long Unicode ZIP member'
    Send-Keys '{DOWN}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact Unicode ZIP member reselected'
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) 'Fresh ZIP extraction destination'
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before Unicode ZIP copy.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Leaf)
    } 'Verified Unicode ZIP copy dialog'
    if ($Fixture.Encrypted) {
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before Unicode ZIP password.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $true, $destination, $Fixture.Password, $Fixture.Leaf)
        } 'Verified Unicode ZIP password dialog'
    }
    $target = Join-Path $destination $Fixture.Leaf
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited during Unicode ZIP extraction.' }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
        if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
        try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash }
        catch [System.IO.IOException] { return $false }
    } 'Exact Unicode ZIP output SHA-256' -TimeoutSecondsOverride 60
    $actual = @(Get-ChildItem -LiteralPath $destination -Force | ForEach-Object Name)
    Assert-True ($actual.Count -eq 1 -and $actual[0] -ceq $Fixture.Leaf) 'Only exact selected Unicode member published'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'ZIP archive unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.SourceFile -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Independent source unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.ControlFile -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Independent unselected control unchanged'
    Write-Host "PASS: real ZIP Unicode panel and F5 extraction ($ZipHostEncryption), exact UTF-16 identity and SHA-256."
}
